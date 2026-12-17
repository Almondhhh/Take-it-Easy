#include "core/ScoreManager.h"
#include "core/BaselineLevels.h"
#include "gameplay/GameController.h"
#include "presentation/audio/AudioManager.h"
#include <cmath>
#include <iostream>
#include <stdexcept>

using game::core::ScoreManager;

void require(bool condition, const char* message)
{
    if (!condition) throw std::runtime_error(message);
}

void testStarBoundaries()
{
    using namespace game::core;
    using namespace restaurant::presentation;
    struct Boundary { int points, stars, gap; bool reached; Sound sound; };
    const Boundary first[]{
        {0,0,1,false,Sound::Lose}, {1,1,249,false,Sound::Win}, {249,1,1,false,Sound::Win},
        {250,2,250,false,Sound::Win}, {499,2,1,false,Sound::Win}, {500,3,0,true,Sound::WinThreeStars},
        {501,3,0,true,Sound::WinThreeStars}, {640,3,0,true,Sound::WinThreeStars}
    };
    const Boundary second[]{
        {0,0,1,false,Sound::Lose}, {1,1,399,false,Sound::Win}, {399,1,1,false,Sound::Win},
        {400,2,400,false,Sound::Win}, {799,2,1,false,Sound::Win}, {800,3,0,true,Sound::WinThreeStars},
        {801,3,0,true,Sound::WinThreeStars}
    };
    const StationDefinition egg{104,StationType::IngredientShelf,IngredientType::Egg};
    const auto run = [&egg](const LevelId& level,const auto& cases) {
        auto rules = *baselineLevelRules(level);
        auto recipe = *std::find_if(rules.enabledRecipes.begin(),rules.enabledRecipes.end(),[](const RecipeDefinition& r) {
            return r.recipeId == "D03";
        });
        rules.initialOrders = rules.maxActiveOrders = 1;
        rules.recipeWeights = {1};
        for (const auto& fixture : cases) {
            recipe.baseScore = fixture.points;
            rules.enabledRecipes = {recipe};
            for (const int players : {1,2}) {
                auto game = game::gameplay::makeGameController();
                game->startLevel(level,rules,{egg,{202,StationType::CookingStove,{}},
                    {203,StationType::PlatingCounter,{}},{301,StationType::ServingCounter,{}}},players);
                if (fixture.points > 0) {
                    game->update(0,{{104,ActionType::Interact,players},{202,ActionType::Interact,players},
                        {202,ActionType::ConfirmStove,players}});
                    game->update(4,{{202,ActionType::Interact,players,true},{301,ActionType::Interact,players}});
                }
                for (const auto phase : {GamePhase::Playing,GamePhase::Result}) {
                    const auto state = game->getSnapshot();
                    require(state.phase == phase && state.score == fixture.points && state.stars == fixture.stars &&
                        state.pointsToNextStar == fixture.gap && state.targetReached == fixture.reached &&
                        resultSound(state.stars.value()) == fixture.sound,"Live and final star boundary, gap, goal or sound");
                    if (phase == GamePhase::Playing) game->update(rules.durationSeconds,{});
                }
            }
        }
    };
    run(openingDayId,first);
    run(lunchRushId,second);
    ScoreManager low, high;
    low.recordDelivery(250);
    high.recordDelivery(251);
    require(low.stars(501) == 1 && low.pointsToNextStar(501) == 1 &&
        high.stars(501) == 2 && high.pointsToNextStar(501) == 250,"Odd target rounds upward");
}

int main()
{
    try {
        ScoreManager score;
        require(score.recordDelivery(130) == 0 && score.combo() == 1 && score.maxCombo() == 1, "First delivery");
        score.advance(12);
        require(score.comboRemaining() == 0 && score.combo() == 1 && score.recordDelivery(100) == 20,
                "Exactly 12 seconds is eligible");
        require(score.recordDelivery(240, 80) == 40, "Rush plus combo");
        require(score.recordDelivery(200) == 60 && score.recordDelivery(100) == 60, "Capped bonus");
        require(score.points() == 950 && score.comboBonus() == 180 && score.rushBonus() == 80 &&
                score.maxCombo() == 5, "Cumulative totals");
        score.advance(std::nextafter(12.0F, 13.0F));
        require(score.combo() == 0 && score.maxCombo() == 5 && score.recordDelivery(100) == 0, "Timeout retains best");
        score.breakCombo();
        require(score.combo() == 0 && score.maxCombo() == 5, "Order expiry retains best");
        testStarBoundaries();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
