#pragma once

#include <vector>
#include <string_view>

namespace game::editor { enum class MusicChoice; }

namespace restaurant::presentation {

enum class Sound { Click, Delivery, Error, Ready, Expired, BurnWarning, Burned, Rush, Pickup, Start, Win, Lose, WinThreeStars };

constexpr Sound resultSound(int stars)
{
    return stars >= 3 ? Sound::WinThreeStars : stars > 0 ? Sound::Win : Sound::Lose;
}
enum class Music { None, JazzCocktail, Kitchen, KitchenLevel2, KitchenLevel3, KitchenLevel45 };
Music musicForLevel(std::string_view levelId);
Music musicForCustom(game::editor::MusicChoice choice);

struct AudioSettings {
    int master = 80;
    int music = 40;
    int effects = 70;
    bool muted = false;
};

// 管理一个循环 BGM 声部和短音效，音量设置跨场景保存。
class AudioManager {
public:
    static AudioManager& instance();
    AudioSettings settings() const { return settings_; }
    void setSettings(AudioSettings settings);
    // 同一首曲目继续使用现有声部；不同曲目先停止旧声部再启动新声部。
    void enter(Music music, bool paused);
    // 菜单类页面可保留 BGM 以无缝切换；玩法音效始终清理。
    void leave(bool keepMusic = false);
    void setGamePaused(bool paused);
    void setBackgrounded(bool backgrounded);
    void play(Sound sound, bool interfaceSound = false);
    bool hasActiveAudio() const;
    void shutdown();
private:
    AudioManager();
    void updateVolumes();
    void updatePause();
    void startMusic();
    void stopMusic();
    float volume(int channel) const;
    AudioSettings settings_;
    std::vector<int> gameEffects_;
    std::vector<int> interfaceEffects_;
    int musicId_ = -1;
    bool active_ = false;
    Music music_ = Music::None;
    bool gamePaused_ = false;
    bool backgrounded_ = false;
};

}
