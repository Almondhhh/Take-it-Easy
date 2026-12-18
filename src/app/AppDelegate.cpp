#include "AppDelegate.h"

#include "presentation/scenes/RestaurantScene.h"
#include "presentation/scenes/LevelEditorScene.h"
#include "presentation/audio/AudioManager.h"
#include "core/ScoreManager.h"
#include "core/BaselineLevels.h"
#include <charconv>
#include <cstdlib>
#include <string>
#include <fstream>
#if CC_TARGET_PLATFORM == CC_PLATFORM_WIN32
#include <windows.h>
#include <filesystem>
#endif

namespace {
void smokeTrace(const char* message) {
    if (std::getenv("RESTAURANT_SMOKE_VIEW")) std::ofstream("smoke-trace.txt",std::ios::app) << message << '\n';
}
#if CC_TARGET_PLATFORM == CC_PLATFORM_WIN32
GLFWkeyfun cocosKeyCallback = nullptr;
void onKey(GLFWwindow* window, int key, int scancode, int action, int mods)
{
    // Cocos 会把 GLFW 的主键盘和数字小键盘合并，先分流双人关卡中的小键盘。
    if (key >= GLFW_KEY_KP_1 && key <= GLFW_KEY_KP_9) {
        auto* scene = dynamic_cast<restaurant::presentation::RestaurantScene*>(
            cocos2d::Director::getInstance()->getRunningScene());
        if (scene && action != GLFW_REPEAT &&
            scene->handleKeypadDigit(key - GLFW_KEY_KP_1 + 1,action == GLFW_PRESS)) return;
    }
    if (cocosKeyCallback) cocosKeyCallback(window,key,scancode,action,mods);
}
#endif
}

USING_NS_CC;

AppDelegate::~AppDelegate()
{
    restaurant::presentation::AudioManager::instance().shutdown();
}

void AppDelegate::initGLContextAttrs()
{
    smokeTrace("GL attrs");
    GLContextAttrs attributes{8, 8, 8, 8, 24, 8, 0};
    GLView::setGLContextAttrs(attributes);
}

bool AppDelegate::applicationDidFinishLaunching()
{
    smokeTrace("application launch");
    auto* director = Director::getInstance();
    auto* view = director->getOpenGLView();
    const char* smoke = std::getenv("RESTAURANT_SMOKE_VIEW");
    const std::string viewName = smoke ? smoke : "";

    if (view == nullptr) {
        smokeTrace("create GL view");
        const Size size = viewName == "b2_small" || viewName == "b41_coop_min" ||
            viewName == "select_coop_min" || viewName == "b63_rush_min" || viewName == "b8_music_min" ||
            viewName == "b8_spawn_edge_min" ? Size(680,420) :
            viewName == "b2_wide" ? Size(1360,760) : Size(1024,576);
        view = GLViewImpl::createWithRect(
            "轻松小厨（Take It Easy）",
            Rect(0.0F, 0.0F, size.width, size.height), 1.0F, true);
        director->setOpenGLView(view);
    }
    smokeTrace("GL view ready");

    view->setDesignResolutionSize(1280.0F, 720.0F, ResolutionPolicy::SHOW_ALL);
    // SHOW_ALL 保持 16:9 游戏画面不变形；宽屏窗口的留白由清屏色填充。
    // 颜色取自主菜单与选关背景图片的底色 RGB(246,232,206)。
    director->setClearColor(Color4F(246.0F / 255.0F, 232.0F / 255.0F,
                                    206.0F / 255.0F, 1.0F));
    director->setDisplayStats(false);
    director->setAnimationInterval(1.0F / 60.0F);
    FileUtils::getInstance()->addSearchPath("Resources");
    if (smoke) {
#if CC_TARGET_PLATFORM == CC_PLATFORM_WIN32
        // Windows 窄字符环境变量使用系统代码页，Cocos 要求 UTF-8。
        // 直接读取宽字符，避免中文路径在用户设置和截图写入时被二次转码。
        if (const auto* writable = _wgetenv(L"RESTAURANT_SMOKE_WRITABLE"); writable && *writable) {
            const std::filesystem::path directory(writable);
            std::error_code error;
            std::filesystem::create_directories(directory, error);
            if (error) { smokeTrace("invalid writable directory"); return false; }
            FileUtils::getInstance()->setWritablePath((directory / "").generic_u8string());
        }
#else
        if (const char* writable = std::getenv("RESTAURANT_SMOKE_WRITABLE"))
            FileUtils::getInstance()->setWritablePath(writable);
#endif
    }
#if CC_ICON_SET_SUPPORT
    view->setIcon("assets/ui/app_logo.png");
#endif
#if CC_TARGET_PLATFORM == CC_PLATFORM_WIN32
    auto* glfwWindow = static_cast<GLViewImpl*>(view)->getWindow();
    cocosKeyCallback = glfwSetKeyCallback(glfwWindow,onKey);
    if (viewName == "b41_coop_max" || viewName == "select_coop_max" || viewName == "b63_rush_max" ||
        viewName == "b8_music_max" || viewName == "b8_spawn_edge_max")
        glfwMaximizeWindow(glfwWindow);
    // GLFW 的窗口图标在部分 Win11 环境未返回 WM_GETICON；直接从 EXE 资源
    // 设置大小图标，确保标题栏、任务栏与程序文件使用同一张熊头像。
    const auto window = ::FindWindowW(nullptr,L"轻松小厨（Take It Easy）");
    smokeTrace(window ? "window handle found for icon" : "window handle missing for icon");
    if (window) {
        const auto module = ::GetModuleHandleW(nullptr);
        const auto smallIcon = static_cast<HICON>(::LoadImageW(module,MAKEINTRESOURCEW(1),IMAGE_ICON,16,16,LR_DEFAULTCOLOR));
        const auto largeIcon = static_cast<HICON>(::LoadImageW(module,MAKEINTRESOURCEW(1),IMAGE_ICON,32,32,LR_DEFAULTCOLOR));
        smokeTrace(smallIcon && largeIcon ? "icon resources loaded" : "icon resources missing");
        if (smallIcon) ::SendMessageW(window,WM_SETICON,ICON_SMALL,reinterpret_cast<LPARAM>(smallIcon));
        if (largeIcon) ::SendMessageW(window,WM_SETICON,ICON_BIG,reinterpret_cast<LPARAM>(largeIcon));
        smokeTrace(::SendMessageW(window,WM_GETICON,ICON_SMALL,0) &&
                   ::SendMessageW(window,WM_GETICON,ICON_BIG,0) ?
                   "window icons registered" : "window icons not registered");
    }
#endif
    using restaurant::presentation::RestaurantScene;
    const bool movingSmoke = viewName.rfind("b7_",0) == 0;
    const bool bakerySmoke = viewName.rfind("b5_",0) == 0;
    const bool takeawaySmoke = viewName.rfind("b63_",0) == 0 || viewName.rfind("b81_",0) == 0 ||
        viewName == "b6_trash" || viewName == "b6_takeaway" || viewName == "b6_coop" || viewName == "b6_packed" ||
        viewName == "b62_processing" || viewName == "b62_ready" || viewName == "b62_help";
    const bool resultAudioSmoke = viewName == "b4_audio_restart" || viewName == "b4_audio_return" ||
        viewName == "b4_audio_oneshot";
    const bool coopSmoke = viewName == "b4_coop1" || viewName == "b4_coop2" || viewName == "b4_roundtrip" ||
        viewName == "b41_coop_min" || viewName == "b41_coop_max";
    const bool starSmoke = viewName.size() == 8 && viewName.rfind("b4_star",0) == 0 &&
        viewName.back() >= '0' && viewName.back() <= '3';
    int boundaryScore = 0;
    bool boundarySmoke = false;
    if (viewName.rfind("b41_l1_",0) == 0 || viewName.rfind("b41_l2_",0) == 0 ||
        viewName.rfind("b41_l4_",0) == 0 || viewName.rfind("b41_l5_",0) == 0) {
        const auto* end = viewName.data() + viewName.size();
        const auto parsed = std::from_chars(viewName.data() + 7,end,boundaryScore);
        boundarySmoke = parsed.ec == std::errc{} && parsed.ptr == end && boundaryScore >= 0;
    }
    const auto page = (viewName == "tutorial" || viewName.rfind("tutorial_",0) == 0)
        ? RestaurantScene::Page::Tutorial
        : viewName == "select" || viewName.rfind("select_coop",0) == 0 ? RestaurantScene::Page::Select
        : viewName == "result" || starSmoke || boundarySmoke || resultAudioSmoke ? RestaurantScene::Page::Result
        : viewName == "b4_mode" ? RestaurantScene::Page::Mode
        : (coopSmoke || movingSmoke || bakerySmoke || takeawaySmoke || viewName == "level1" || viewName == "level2" || viewName == "pause" || viewName == "help" || viewName == "debug" || viewName == "hover" || viewName == "interact" || viewName == "ui_win" || viewName == "ui_goal" || viewName == "ui_loss" || viewName == "ui_refill" || (viewName.rfind("b2_",0) == 0 && viewName.rfind("b2_audio",0) != 0) || viewName.rfind("v21_",0) == 0 || viewName.rfind("v22_",0) == 0 || viewName.rfind("v23_",0) == 0)
            ? RestaurantScene::Page::Playing : RestaurantScene::Page::Menu;
    restaurant::presentation::PresentationSnapshot fixture;
    if (starSmoke || boundarySmoke || resultAudioSmoke) {
        const int points[] = {0, 1, 250, 500};
        game::core::ScoreManager score;
        score.recordDelivery(resultAudioSmoke ? 500 : boundarySmoke ? boundaryScore : points[viewName.back() - '0']);
        fixture.score = score.points();
        const int displayedLevel = boundarySmoke ? viewName[5] - '0' : 1;
        const int internalLevel = displayedLevel;
        fixture.target = game::core::baselineLevelRules(game::core::baselineLevelId(internalLevel))->targetScore;
        fixture.targetReached = score.targetReached(fixture.target);
        fixture.stars = score.stars(fixture.target);
        fixture.pointsToNextStar = score.pointsToNextStar(fixture.target);
    }
    smokeTrace("open scene");
    const int level = takeawaySmoke ? 5 : movingSmoke ? 4 : bakerySmoke ? 3 : (viewName == "level2" || viewName == "b4_coop2" || viewName == "b41_coop_max" || viewName == "b2_wide" ||
        (boundarySmoke && viewName[5] == '2') ||
        viewName == "b2_rush" || viewName == "v22_reach2" || viewName.rfind("v23_dish_",0) == 0 ||
        viewName == "v23_shelves2") ? 2 : 1;
    const int resultLevel = boundarySmoke ? viewName[5] - '0' : level;
    if (viewName.rfind("b8_",0) == 0) {
        director->runWithScene(restaurant::presentation::LevelEditorScene::create());
        return true;
    }
    director->runWithScene(RestaurantScene::open(page,resultLevel,fixture,
        coopSmoke || viewName == "b7_coop" || viewName == "b7_safety" || viewName == "b5_coop" || viewName == "b6_coop" || viewName == "b81_pack8" || viewName.rfind("select_coop",0) == 0 ||
        viewName == "b63_rush_min" || viewName == "b63_rush_max"));
    smokeTrace("runWithScene returned");
    return true;
}

void AppDelegate::applicationDidEnterBackground()
{
    restaurant::presentation::AudioManager::instance().setBackgrounded(true);
    Director::getInstance()->stopAnimation();
}

void AppDelegate::applicationWillEnterForeground()
{
    Director::getInstance()->startAnimation();
    restaurant::presentation::AudioManager::instance().setBackgrounded(false);
}
