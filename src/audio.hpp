#pragma once

#include <atomic>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace underfall {

enum class WaveType { Square, Triangle, Sawtooth, Sine, Noise };

class AudioSystem {
public:
  AudioSystem() = default;
  ~AudioSystem();

  AudioSystem(const AudioSystem&) = delete;
  AudioSystem& operator=(const AudioSystem&) = delete;

  bool init();
  void shutdown();

  bool toggleMute();
  bool isMuted() const { return muted_.load(); }

  void playMusic(const std::string& trackName);
  void stopMusic();

  void tone(float freq, float duration, WaveType wave = WaveType::Square, float volume = 0.25f, float slideTo = -1.0f, float delay = 0.0f);
  void noise(float duration, float volume = 0.2f, float delay = 0.0f);

  // Sound effects matching original UNDERFALL
  void sfxMove();
  void sfxSelect();
  void sfxCancel();
  void sfxBlip(const std::string& voice = "default");
  void sfxSlash();
  void sfxHit();
  void sfxHurt();
  void sfxHeal();
  void sfxSpare();
  void sfxSave();
  void sfxEncounter();
  void sfxLevelUp();
  void sfxJump();
  void sfxGraze();

private:
  struct Voice {
    WaveType wave = WaveType::Square;
    float freqStart = 440.0f;
    float freqEnd = 440.0f;
    float duration = 0.1f;
    float elapsed = 0.0f;
    float delayRemaining = 0.0f;
    float volume = 0.2f;
    float phase = 0.0f;
    uint32_t rngState = 0x12345678u;
  };

  struct Track {
    int tempoMs = 250;
    WaveType wave = WaveType::Triangle;
    WaveType bassWave = WaveType::Sine;
    std::vector<float> melody;
    std::vector<float> bass;
  };

  void audioLoop();
  void mixBuffer(int16_t* out, int numSamples);
  void triggerTrackStep(const Track& t);

  std::atomic<bool> running_{false};
  std::atomic<bool> muted_{false};
  std::thread thread_;
  std::mutex mutex_;

  std::vector<Voice> voices_;
  std::string currentTrack_;
  int stepIndex_ = 0;
  float bgmAccumulator_ = 0.0f;
};

} // namespace underfall
