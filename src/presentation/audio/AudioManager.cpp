#include "presentation/audio/AudioManager.h"
#include "gameplay/EditableLevel.h"
#include "core/BaselineLevels.h"
#include "base/CCUserDefault.h"
#include "platform/CCFileUtils.h"
#include <algorithm>
#include <array>
#include <cstdlib>
#include <fstream>
#include <string>
#if defined(_WIN32)
#include <windows.h>
#include <xaudio2.h>
#include <cstring>
#include <cstdint>
#include <memory>
#include <unordered_map>
#else
#include "AudioEngine.h"
#endif

namespace restaurant::presentation {
namespace {
using cocos2d::FileUtils;
using cocos2d::UserDefault;
constexpr bool playGameAudio = true;
constexpr std::array<const char*, 13> soundNames{
    "ui_click", "serve", "error_soft", "ready_chime", "expired", "burn_warning",
    "burn", "rush", "pickup", "cook_start", "success", "fail", "victory_3star"
};

#if defined(_WIN32)
// Cocos 4.0 的 Win32 预编译音频库依赖旧版 VC++ 运行库；本项目的 WAV 由系统 XAudio2 播放。
class AudioRuntime {
public:
    static constexpr int INVALID_AUDIO_ID = -1;
    static int play2d(const std::string& path, bool loop, float volume)
    {
        auto& runtime = instance();
        if (!runtime.master_) return INVALID_AUDIO_ID;
        auto voice = std::make_unique<Voice>();
        voice->data = FileUtils::getInstance()->getDataFromFile(path);
        WAVEFORMATEX format{};
        XAUDIO2_BUFFER buffer{};
        if (!readWave(voice->data,format,buffer) ||
            FAILED(runtime.engine_->CreateSourceVoice(&voice->source,&format))) return INVALID_AUDIO_ID;
        buffer.Flags = XAUDIO2_END_OF_STREAM;
        buffer.LoopCount = loop ? XAUDIO2_LOOP_INFINITE : 0;
        voice->source->SetVolume(volume);
        if (FAILED(voice->source->SubmitSourceBuffer(&buffer)) || FAILED(voice->source->Start()))
            return INVALID_AUDIO_ID;
        const int id = runtime.nextId_++;
        runtime.voices_.emplace(id,std::move(voice));
        return id;
    }
    static bool alive(int id)
    {
        const auto found = instance().voices_.find(id);
        if (found == instance().voices_.end()) return false;
        XAUDIO2_VOICE_STATE state{};
        found->second->source->GetState(&state,XAUDIO2_VOICE_NOSAMPLESPLAYED);
        return state.BuffersQueued != 0;
    }
    static void pause(int id) { if (auto* voice = findVoice(id)) voice->Stop(); }
    static void resume(int id) { if (auto* voice = findVoice(id); voice && alive(id)) voice->Start(); }
    static void setVolume(int id, float volume) { if (auto* voice = findVoice(id)) voice->SetVolume(volume); }
    static float getVolume(int id)
    {
        float gain = 0;
        if (auto* voice = findVoice(id)) voice->GetVolume(&gain);
        return gain;
    }
    static void stop(int id) { if (id != INVALID_AUDIO_ID) instance().voices_.erase(id); }
private:
    struct Voice {
        cocos2d::Data data;
        IXAudio2SourceVoice* source = nullptr;
        ~Voice() { if (source) source->DestroyVoice(); }
    };
    static AudioRuntime& instance() { static AudioRuntime runtime; return runtime; }
    static IXAudio2SourceVoice* findVoice(int id)
    {
        const auto found = instance().voices_.find(id);
        return found == instance().voices_.end() ? nullptr : found->second->source;
    }
    AudioRuntime()
    {
        comInitialized_ = SUCCEEDED(CoInitializeEx(nullptr,COINIT_MULTITHREADED));
        if (SUCCEEDED(XAudio2Create(&engine_))) engine_->CreateMasteringVoice(&master_);
    }
    ~AudioRuntime()
    {
        voices_.clear();
        if (master_) master_->DestroyVoice();
        if (engine_) engine_->Release();
        if (comInitialized_) CoUninitialize();
    }
    static bool readWave(const cocos2d::Data& data, WAVEFORMATEX& format, XAUDIO2_BUFFER& buffer)
    {
        const auto* bytes = data.getBytes();
        const auto size = static_cast<std::size_t>(data.getSize());
        if (size < 12 || std::memcmp(bytes,"RIFF",4) != 0 || std::memcmp(bytes + 8,"WAVE",4) != 0)
            return false;
        for (std::size_t offset = 12; size - offset >= 8;) {
            std::uint32_t length = 0;
            std::memcpy(&length,bytes + offset + 4,4);
            const std::size_t start = offset + 8;
            if (length > size - start) return false;
            if (std::memcmp(bytes + offset,"fmt ",4) == 0 && length >= 16)
                std::memcpy(&format,bytes + start,16);
            if (std::memcmp(bytes + offset,"data",4) == 0) {
                buffer.AudioBytes = length;
                buffer.pAudioData = bytes + start;
            }
            const auto padding = length % 2;
            if (padding > size - start - length) break;
            offset = start + length + padding;
        }
        return format.wFormatTag == WAVE_FORMAT_PCM && format.wBitsPerSample == 16 &&
               buffer.AudioBytes > 0;
    }
    std::unordered_map<int,std::unique_ptr<Voice>> voices_;
    IXAudio2* engine_ = nullptr;
    IXAudio2MasteringVoice* master_ = nullptr;
    bool comInitialized_ = false;
    int nextId_ = 0;
};
#else
class AudioRuntime : public cocos2d::AudioEngine {
public:
    static bool alive(int id) { return getState(id) != AudioState::ERROR; }
};
#endif
}

AudioManager& AudioManager::instance()
{
    static AudioManager audio;
    return audio;
}

AudioManager::AudioManager()
{
    auto* defaults = UserDefault::getInstance();
    settings_ = {std::clamp(defaults->getIntegerForKey("audio.master", settings_.master), 0, 100),
                 std::clamp(defaults->getIntegerForKey("audio.music", settings_.music), 0, 100),
                 std::clamp(defaults->getIntegerForKey("audio.effects", settings_.effects), 0, 100),
                 defaults->getBoolForKey("audio.muted", false)};
}

float AudioManager::volume(int channel) const
{
    return settings_.muted ? 0.0F : static_cast<float>(settings_.master * channel) / 10000.0F;
}

void AudioManager::setSettings(AudioSettings settings)
{
    settings_ = {std::clamp(settings.master, 0, 100), std::clamp(settings.music, 0, 100),
                 std::clamp(settings.effects, 0, 100), settings.muted};
    auto* defaults = UserDefault::getInstance();
    defaults->setIntegerForKey("audio.master", settings_.master);
    defaults->setIntegerForKey("audio.music", settings_.music);
    defaults->setIntegerForKey("audio.effects", settings_.effects);
    defaults->setBoolForKey("audio.muted", settings_.muted);
    defaults->flush();
    if (active_ && musicId_ == AudioRuntime::INVALID_AUDIO_ID) startMusic();
    updateVolumes();
}

void AudioManager::updateVolumes()
{
    if (musicId_ != AudioRuntime::INVALID_AUDIO_ID) {
        AudioRuntime::setVolume(musicId_, volume(settings_.music));
        if (std::getenv("RESTAURANT_SMOKE_VIEW"))
            std::ofstream("smoke-trace.txt",std::ios::app) << "BGM gain " << AudioRuntime::getVolume(musicId_) << '\n';
    }
    for (int id : gameEffects_) AudioRuntime::setVolume(id, .55F * volume(settings_.effects));
    for (int id : interfaceEffects_) AudioRuntime::setVolume(id, .55F * volume(settings_.effects));
}

void AudioManager::enter(Music music, bool paused)
{
    if (music != music_) {
        stopMusic();
        music_ = music;
    }
    active_ = true;
    gamePaused_ = paused;
    updatePause();
}

Music musicForLevel(std::string_view levelId)
{
    using namespace game::core;
    switch (baselineLevelMusic(levelId)) {
    case KitchenMusic::BakingTime: return Music::Kitchen;
    case KitchenMusic::Cute: return Music::KitchenLevel2;
    case KitchenMusic::CoffeeJazz: return Music::KitchenLevel3;
    case KitchenMusic::Summer: return Music::KitchenLevel45;
    }
    return Music::Kitchen;
}

Music musicForCustom(game::editor::MusicChoice choice)
{
    constexpr std::array tracks{Music::JazzCocktail,Music::Kitchen,Music::KitchenLevel2,
        Music::KitchenLevel3,Music::KitchenLevel45,Music::None};
    static_assert(tracks.size() == game::editor::musicOptions.size());
    return tracks[static_cast<int>(choice)];
}

void AudioManager::startMusic()
{
    if (!playGameAudio) return;
    if (music_ == Music::None || backgrounded_ || gamePaused_ || volume(settings_.music) == 0) return;
    const char* path = nullptr;
    switch (music_) {
    case Music::None: return;
    case Music::JazzCocktail: path = "assets/audio/bgm/menu.wav"; break;
    case Music::Kitchen: path = "assets/audio/bgm/kitchen.wav"; break;
    case Music::KitchenLevel2: path = "assets/audio/bgm/kitchen_level2.wav"; break;
    case Music::KitchenLevel3: path = "assets/audio/bgm/kitchen_level3.wav"; break;
    case Music::KitchenLevel45: path = "assets/audio/bgm/kitchen_level45.wav"; break;
    }
    if (FileUtils::getInstance()->isFileExist(path)) {
        musicId_ = AudioRuntime::play2d(path, true, volume(settings_.music));
        if (musicId_ != AudioRuntime::INVALID_AUDIO_ID && std::getenv("RESTAURANT_SMOKE_VIEW"))
            std::ofstream("smoke-trace.txt",std::ios::app) << "BGM started " << path << '\n';
    }
}

void AudioManager::play(Sound sound, bool interfaceSound)
{
    if (!playGameAudio) return;
    if (!active_ || backgrounded_ || (!interfaceSound && gamePaused_) || volume(settings_.effects) == 0) return;
    const auto path = std::string("assets/audio/sfx/") + soundNames[static_cast<std::size_t>(sound)] + ".wav";
    if (!FileUtils::getInstance()->isFileExist(path)) return;
    for (auto* channel : {&gameEffects_,&interfaceEffects_}) {
        channel->erase(std::remove_if(channel->begin(),channel->end(),[](int id) {
            if (AudioRuntime::alive(id)) return false;
            AudioRuntime::stop(id);
            return true;
        }),channel->end());
    }
    if (gameEffects_.size() + interfaceEffects_.size() >= 4) {
        auto& oldest = gameEffects_.empty() ? interfaceEffects_ : gameEffects_;
        AudioRuntime::stop(oldest.front());
        oldest.erase(oldest.begin());
    }
    auto& channel = interfaceSound ? interfaceEffects_ : gameEffects_;
    const int id = AudioRuntime::play2d(path, false, .55F * volume(settings_.effects));
    if (id != AudioRuntime::INVALID_AUDIO_ID) {
        channel.push_back(id);
        if (std::getenv("RESTAURANT_SMOKE_VIEW"))
            std::ofstream("smoke-trace.txt",std::ios::app) << "SFX started " << path << '\n';
    }
}

bool AudioManager::hasActiveAudio() const
{
    return (musicId_ != AudioRuntime::INVALID_AUDIO_ID && AudioRuntime::alive(musicId_)) ||
        std::any_of(gameEffects_.begin(),gameEffects_.end(),AudioRuntime::alive) ||
        std::any_of(interfaceEffects_.begin(),interfaceEffects_.end(),AudioRuntime::alive);
}

void AudioManager::leave(bool keepMusic)
{
    if (!keepMusic) stopMusic();
    for (int id : gameEffects_) AudioRuntime::stop(id);
    gameEffects_.clear();
    // 菜单点击可跨场景播完，但不会保留上一关的玩法音效。
    active_ = false;
}

void AudioManager::stopMusic()
{
    if (musicId_ != AudioRuntime::INVALID_AUDIO_ID) AudioRuntime::stop(musicId_);
    musicId_ = AudioRuntime::INVALID_AUDIO_ID;
}

void AudioManager::setGamePaused(bool paused)
{
    gamePaused_ = paused;
    updatePause();
}

void AudioManager::setBackgrounded(bool backgrounded)
{
    backgrounded_ = backgrounded;
    updatePause();
    for (int id : interfaceEffects_) {
        if (backgrounded) AudioRuntime::pause(id); else AudioRuntime::resume(id);
    }
}

void AudioManager::updatePause()
{
    if (backgrounded_ || gamePaused_) {
        if (musicId_ != AudioRuntime::INVALID_AUDIO_ID) AudioRuntime::pause(musicId_);
        for (int id : gameEffects_) AudioRuntime::pause(id);
    } else {
        if (musicId_ != AudioRuntime::INVALID_AUDIO_ID) AudioRuntime::resume(musicId_);
        else if (active_) startMusic();
        for (int id : gameEffects_) AudioRuntime::resume(id);
    }
}

void AudioManager::shutdown()
{
    leave();
    stopMusic();
    for (int id : interfaceEffects_) AudioRuntime::stop(id);
    interfaceEffects_.clear();
#if !defined(_WIN32)
    AudioRuntime::end();
#endif
}

}
