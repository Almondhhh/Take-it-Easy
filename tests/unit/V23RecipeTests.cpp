#include "core/BaselineLevels.h"
#include "gameplay/GameController.h"
#include "core/PlayerInventory.h"
#include <algorithm>
#include <iostream>
#include <stdexcept>

using namespace game::core;
using game::gameplay::makeGameController;
static void need(bool okay,const char* message) { if (!okay) throw std::runtime_error(message); }
static std::vector<StationDefinition> kitchen() {
    return {{101,StationType::IngredientShelf,IngredientType::Tomato},
        {102,StationType::IngredientShelf,IngredientType::Lettuce},
        {103,StationType::IngredientShelf,IngredientType::Mushroom},
        {104,StationType::IngredientShelf,IngredientType::Egg},
        {105,StationType::IngredientShelf,IngredientType::Milk},
        {106,StationType::IngredientShelf,IngredientType::Bread},
        {107,StationType::IngredientShelf,IngredientType::Cheese},
        {201,StationType::CuttingBoard,{}},{202,StationType::CookingStove,{}},
        {203,StationType::PlatingCounter,{}},{204,StationType::Oven,{}},{301,StationType::ServingCounter,{}},{401,StationType::TrashBin,{}}};
}
static void act(game::gameplay::GameController& game,int id,ActionType action=ActionType::Interact) {
    const auto result=game.update(0,{{id,action}});
    need(result.size()==1 && result[0].status==ActionStatus::Applied,"action rejected");
}
static void pick(game::gameplay::GameController& game,int id) {
    act(game,id);
    const auto snap=game.getSnapshot();
    for(int i=0;i<9;++i) if(snap.inventorySlots[i].item &&
        snap.inventorySlots[i].item->index()==0 &&
        std::get<Ingredient>(*snap.inventorySlots[i].item).type==
            (id==101?IngredientType::Tomato:id==102?IngredientType::Lettuce:id==103?IngredientType::Mushroom:
             id==104?IngredientType::Egg:id==105?IngredientType::Milk:id==106?IngredientType::Bread:IngredientType::Cheese) &&
        std::get<Ingredient>(*snap.inventorySlots[i].item).state==IngredientState::Raw) {
        game.selectInventorySlot(i); return;
    }
    throw std::runtime_error("pickup missing");
}
static void cut(game::gameplay::GameController& game,int id) {
    pick(game,id); act(game,201); game.update(2.5F,{}); act(game,201);
}
static void finish(game::gameplay::GameController& game,const char* id,int station,int expectedScore) {
    if(station==202) { act(game,202,ActionType::ConfirmStove); game.update(6.0F,{}); }
    else act(game,203,ActionType::ConfirmPlate);
    act(game,station);
    const auto snap=game.getSnapshot();
    need(snap.heldItem && itemId(*snap.heldItem)==std::string("DISH_")+id,"wrong finished dish");
    act(game,301);
    const auto delivered=game.getSnapshot();
    need(delivered.stats.completedOrders==1 && delivered.score==expectedScore &&
         !delivered.heldItem,"dish must complete one order, consume one dish and award base score");
}
static void recipe(const char* id, const LevelId& levelId) {
    auto rules=*baselineLevelRules(levelId);
    auto found=std::find_if(rules.enabledRecipes.begin(),rules.enabledRecipes.end(),
        [id](const RecipeDefinition& r){return r.recipeId==id;});
    need(found!=rules.enabledRecipes.end(),"recipe missing");
    rules.enabledRecipes={*found}; rules.recipeWeights={1}; rules.initialOrders=1; rules.maxActiveOrders=1;
    rules.randomSeed=23; rules.durationSeconds=300;
    rules.rushProbability=0;
    auto game=makeGameController(); game->startLevel(levelId,rules,kitchen());
    if(std::string(id)=="D01") {
        cut(*game,101); act(*game,203); cut(*game,102); act(*game,203);
        finish(*game,id,203,130);
    } else if(std::string(id)=="D02") {
        cut(*game,103); act(*game,202); pick(*game,105); act(*game,202); finish(*game,id,202,160);
    } else if(std::string(id)=="D03") {
        pick(*game,104); act(*game,202); finish(*game,id,202,100);
    } else if(std::string(id)=="D04") {
        pick(*game,106); act(*game,203); cut(*game,101); act(*game,203);
        cut(*game,102); act(*game,203); finish(*game,id,203,200);
    } else if(std::string(id)=="D05") {
        pick(*game,106); act(*game,202); cut(*game,103); act(*game,202);
        pick(*game,107); act(*game,202); finish(*game,id,202,240);
    } else if(std::string(id)=="D06") {
        cut(*game,103); act(*game,202); pick(*game,104); act(*game,202);
        pick(*game,107); act(*game,202); finish(*game,id,202,260);
    } else {
        cut(*game,101); act(*game,204); game->update(5,{}); act(*game,204); act(*game,203);
        const bool toast = std::string(id)=="D08";
        if (toast) { pick(*game,106); act(*game,203); pick(*game,107); act(*game,203); }
        finish(*game,id,203,toast ? 210 : 125);
    }
    std::cout<<id<<" delivered\n";
}
static void mechanics() {
    PlayerInventory bag;
    const Item milk=Ingredient{IngredientType::Milk,IngredientState::Raw};
    const Item bread=Ingredient{IngredientType::Bread,IngredientState::Raw};
    const Item cheese=Ingredient{IngredientType::Cheese,IngredientState::Raw};
    need(itemId(milk)=="MILK" && itemId(bread)=="BREAD" && itemId(cheese)=="CHEESE","new item IDs");
    // 教学只冻结关卡和订单计时，加工仍推进；普通关卡继续正常倒计时。
    auto tutorialRules=*baselineLevelRules(openingDayId);
    tutorialRules.randomSeed=23;
    auto clockGame=makeGameController();
    clockGame->startLevel(openingDayId,tutorialRules,kitchen());
    const auto clockBefore=clockGame->getSnapshot();
    clockGame->update(5.0F,{},true);
    const auto clockFrozen=clockGame->getSnapshot();
    need(clockFrozen.remainingSeconds==clockBefore.remainingSeconds &&
         clockFrozen.activeOrders.size()==clockBefore.activeOrders.size() &&
         clockFrozen.activeOrders[0].remainingSeconds==clockBefore.activeOrders[0].remainingSeconds,
         "tutorial clock must stay frozen");
    clockGame->update(1.0F,{});
    need(clockGame->getSnapshot().remainingSeconds<clockBefore.remainingSeconds,
         "normal level clock must continue");
    for(int i=0;i<3;++i) need(bag.tryHold(milk),"milk stack");
    need(bag.tryHold(milk) && bag.slots()[1].quantity==1,"fourth milk uses next slot");
    PlayerInventory full;
    for(int i=0;i<9;++i) {
        const Item distinct=Dish{"inventory-test-"+std::to_string(i)};
        for(int count=0;count<3;++count) need(full.tryHold(distinct),"nine-slot stack setup");
    }
    need(!full.tryHold(milk) && !full.canHold(milk),"full inventory must reject pickup");
    for(const auto& slot:full.slots()) need(slot.item && slot.quantity==3,"full pickup changed a slot");
    full.selectSlot(8);
    need(full.selectedSlot()==8 && itemId(*full.heldItem())=="DISH_inventory-test-8","slot nine selection");
    need(itemId(Ingredient{IngredientType::Mushroom,IngredientState::Raw}) !=
         itemId(Ingredient{IngredientType::Mushroom,IngredientState::Chopped}),"state IDs separated");
    auto rules=*baselineLevelRules(lunchRushId);
    rules.enabledRecipes={rules.enabledRecipes[1]}; rules.recipeWeights={1}; rules.randomSeed=23;
    auto game=makeGameController(); game->startLevel(lunchRushId,rules,kitchen());
    cut(*game,103); act(*game,202);
    const auto incompleteStove=game->update(0,{{202,ActionType::ConfirmStove}});
    need(incompleteStove.size()==1 && incompleteStove[0].status==ActionStatus::Rejected &&
         incompleteStove[0].failureReason==FailureReason::IncompleteRecipe,
         "partial stove recipe must reject F without losing ingredients");
    game->update(10,{});
    const auto partial=game->getSnapshot();
    auto stove=std::find_if(partial.stations.begin(),partial.stations.end(),
        [](const StationSnapshot& s){return s.station.stationId==202;});
    need(stove!=partial.stations.end() && stove->state==StationState::Plating,
         "partial stove recipe must not heat");
    pick(*game,101);
    const auto before=game->getSnapshot();
    const auto rejected=game->update(0,{{202,ActionType::Interact}});
    const auto after=game->getSnapshot();
    need(rejected[0].status==ActionStatus::Rejected &&
         after.inventorySlots[after.selectedSlot].quantity==before.inventorySlots[before.selectedSlot].quantity &&
         itemId(*after.heldItem)==itemId(*before.heldItem),"wrong stove ingredient consumed");
    act(*game,202,ActionType::WithdrawIngredient);
    const auto undone=game->getSnapshot();
    need(undone.heldItem && itemId(*undone.heldItem)=="CHOPPED_MUSHROOM" &&
         std::any_of(undone.inventorySlots.begin(),undone.inventorySlots.end(),
             [](const InventorySlot& slot){return slot.item && itemId(*slot.item)=="RAW_TOMATO";}),
         "stove R must return the last ingredient without losing inventory");
    for (int shelf : {105,106,107}) {
        auto cutting=makeGameController();
        cutting->startLevel(lunchRushId,rules,kitchen());
        pick(*cutting,shelf);
        const auto heldBefore=cutting->getSnapshot().heldItem;
        const auto outcome=cutting->update(0,{{201,ActionType::Interact}});
        need(outcome.size()==1 && outcome[0].status==ActionStatus::Rejected &&
             cutting->getSnapshot().heldItem &&
             itemId(*cutting->getSnapshot().heldItem)==itemId(*heldBefore),
             "milk, bread and cheese must not be chopped");
    }
    auto burnRules=*baselineLevelRules(lunchRushId);
    burnRules.enabledRecipes={burnRules.enabledRecipes[2]};
    burnRules.recipeWeights={1};
    burnRules.initialOrders=1;
    burnRules.maxActiveOrders=1;
    auto burned=makeGameController();
    burned->startLevel(lunchRushId,burnRules,kitchen());
    pick(*burned,104); act(*burned,202);
    burned->update(10.0F,{});
    const auto beforeConfirm=burned->getSnapshot();
    need(std::any_of(beforeConfirm.stations.begin(),beforeConfirm.stations.end(),
         [](const StationSnapshot& s){return s.station.stationId==202 && s.state==StationState::Plating;}),
         "complete stove ingredients must wait for F");
    act(*burned,202,ActionType::ConfirmStove);
    burned->update(10.0F,{});
    const auto burnedSnapshot=burned->getSnapshot();
    const auto burnedStation=std::find_if(burnedSnapshot.stations.begin(),burnedSnapshot.stations.end(),
        [](const StationSnapshot& s){return s.station.stationId==202;});
    need(burnedStation!=burnedSnapshot.stations.end() && burnedStation->burnedDish &&
         burnedStation->burnedDish->recipeId=="D03","burned stove must show its own dish");
    act(*burned,202);
    need(burned->getSnapshot().heldItem && itemId(*burned->getSnapshot().heldItem)=="BURNT_DISH_D03",
         "burned egg must retain its recipe identity");
    const auto wrongDelivery=burned->update(0,{{301,ActionType::Interact}});
    need(wrongDelivery[0].status==ActionStatus::Rejected &&
         burned->getSnapshot().heldItem && burned->getSnapshot().stats.completedOrders==0,
         "burned dish must not be delivered or consumed");

    auto plateRules=*baselineLevelRules(openingDayId);
    plateRules.enabledRecipes={plateRules.enabledRecipes[0]};
    plateRules.recipeWeights={1};
    plateRules.initialOrders=1;
    plateRules.maxActiveOrders=1;
    auto plated=makeGameController();
    plated->startLevel(openingDayId,plateRules,kitchen());
    cut(*plated,101); act(*plated,203);
    cut(*plated,102); act(*plated,203);
    pick(*plated,105); // 保持当前格有牛奶，模拟背包里还有食材的真实操作。
    act(*plated,203,ActionType::ConfirmPlate);
    act(*plated,203);
    const auto platedSnapshot=plated->getSnapshot();
    need(platedSnapshot.heldItem && itemId(*platedSnapshot.heldItem)=="DISH_D01",
         "ready plate must be collectible while another item is selected");
    need(std::any_of(platedSnapshot.inventorySlots.begin(),platedSnapshot.inventorySlots.end(),
         [](const InventorySlot& slot){return slot.item && itemId(*slot.item)=="MILK" && slot.quantity==1;}),
         "collecting a dish must preserve the selected ingredient");
}
int main() {
    try {
        need(baselineLevelRules(openingDayId)->enabledRecipes.size()==4,"first level unlock count");
        need(baselineLevelRules(lunchRushId)->enabledRecipes.size()==6,"second level unlock count");
        for(const auto* id:{"D01","D02","D03","D04","D05","D06"}) recipe(id,lunchRushId);
        for(const auto* id:{"D01","D02","D03","D04","D05","D06","D07","D08"}) recipe(id,movingKitchenId);
        mechanics();
    } catch(const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
}
