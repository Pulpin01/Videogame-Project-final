#include "audio.hpp"
#include <windows.h>
#include <mmsystem.h>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <unordered_map>

namespace underfall {

namespace {
constexpr int SAMPLE_RATE = 44100;
constexpr int CHUNK_SAMPLES = 882; // 20 ms at 44100 Hz
constexpr int NUM_BUFFERS = 4;

const std::unordered_map<std::string, std::vector<float>>& getTrackData(const std::string& name, int& tempoMs, WaveType& wave, WaveType& bassWave, std::vector<float>& bassOut) {
  static const std::unordered_map<std::string, std::vector<float>> melodies = {
      {"ruins", {293.66f, 349.23f, 440.0f, 392.0f, 349.23f, 329.63f, 293.66f, 0.0f, 293.66f, 349.23f, 440.0f, 523.25f, 440.0f, 392.0f, 349.23f, 0.0f}},
      {"cavern", {329.63f, 493.88f, 440.0f, 392.0f, 329.63f, 0.0f, 293.66f, 329.63f, 392.0f, 587.33f, 523.25f, 493.88f, 440.0f, 0.0f, 392.0f, 0.0f}},
      {"throne", {220.0f, 261.63f, 329.63f, 311.13f, 293.66f, 261.63f, 220.0f, 0.0f, 220.0f, 329.63f, 440.0f, 415.3f, 392.0f, 329.63f, 293.66f, 0.0f}},
      {"battle", {392.0f, 0.0f, 440.0f, 493.88f, 523.25f, 0.0f, 493.88f, 440.0f, 392.0f, 329.63f, 392.0f, 0.0f, 440.0f, 392.0f, 329.63f, 293.66f}},
      {"boss", {440.0f, 440.0f, 523.25f, 493.88f, 440.0f, 392.0f, 440.0f, 523.25f, 587.33f, 523.25f, 493.88f, 440.0f, 392.0f, 440.0f, 493.88f, 659.25f}}
  };

  if (name == "ruins") {
    tempoMs = 250;
    wave = WaveType::Triangle;
    bassWave = WaveType::Sine;
    bassOut = {146.83f, 0.0f, 146.83f, 0.0f, 174.61f, 0.0f, 130.81f, 0.0f, 146.83f, 0.0f, 174.61f, 0.0f, 164.81f, 0.0f, 146.83f, 0.0f};
  } else if (name == "cavern") {
    tempoMs = 230;
    wave = WaveType::Sine;
    bassWave = WaveType::Triangle;
    bassOut = {164.81f, 164.81f, 0.0f, 146.83f, 130.81f, 130.81f, 0.0f, 146.83f, 164.81f, 164.81f, 0.0f, 196.0f, 174.61f, 0.0f, 146.83f, 0.0f};
  } else if (name == "throne") {
    tempoMs = 220;
    wave = WaveType::Sawtooth;
    bassWave = WaveType::Square;
    bassOut = {110.0f, 0.0f, 110.0f, 110.0f, 130.81f, 0.0f, 123.47f, 0.0f, 110.0f, 0.0f, 146.83f, 0.0f, 130.81f, 0.0f, 98.0f, 0.0f};
  } else if (name == "battle") {
    tempoMs = 145;
    wave = WaveType::Square;
    bassWave = WaveType::Triangle;
    bassOut = {196.0f, 196.0f, 220.0f, 220.0f, 261.63f, 261.63f, 196.0f, 196.0f, 164.81f, 164.81f, 196.0f, 196.0f, 146.83f, 146.83f, 164.81f, 196.0f};
  } else if (name == "boss") {
    tempoMs = 120;
    wave = WaveType::Sawtooth;
    bassWave = WaveType::Square;
    bassOut = {110.0f, 220.0f, 110.0f, 220.0f, 130.81f, 261.63f, 130.81f, 261.63f, 146.83f, 293.66f, 146.83f, 293.66f, 123.47f, 246.94f, 164.81f, 329.63f};
  }
  return melodies;
}
} // namespace

AudioSystem::~AudioSystem() {
  shutdown();
}

bool AudioSystem::init() {
  if (running_.load()) return true;
  running_.store(true);
  thread_ = std::thread(&AudioSystem::audioLoop, this);
  return true;
}

void AudioSystem::shutdown() {
  if (!running_.exchange(false)) return;
  if (thread_.joinable()) {
    thread_.join();
  }
}

bool AudioSystem::toggleMute() {
  bool next = !muted_.load();
  muted_.store(next);
  return next;
}

void AudioSystem::playMusic(const std::string& trackName) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (currentTrack_ == trackName) return;
  currentTrack_ = trackName;
  stepIndex_ = 0;
  bgmAccumulator_ = 100.0f; // Trigger first note immediately
}

void AudioSystem::stopMusic() {
  std::lock_guard<std::mutex> lock(mutex_);
  currentTrack_.clear();
  stepIndex_ = 0;
  bgmAccumulator_ = 0.0f;
}

void AudioSystem::tone(float freq, float duration, WaveType wave, float volume, float slideTo, float delay) {
  if (muted_.load() || !running_.load()) return;
  Voice v;
  v.wave = wave;
  v.freqStart = freq;
  v.freqEnd = (slideTo > 0.0f) ? std::max(20.0f, slideTo) : freq;
  v.duration = std::max(0.01f, duration);
  v.delayRemaining = std::max(0.0f, delay);
  v.volume = volume;
  v.rngState = static_cast<uint32_t>(std::rand()) ^ 0x9E3779B9u;

  std::lock_guard<std::mutex> lock(mutex_);
  if (voices_.size() < 64) {
    voices_.push_back(v);
  }
}

void AudioSystem::noise(float duration, float volume, float delay) {
  tone(440.0f, duration, WaveType::Noise, volume, -1.0f, delay);
}

void AudioSystem::sfxMove() {
  tone(520.0f, 0.045f, WaveType::Square, 0.14f);
}

void AudioSystem::sfxSelect() {
  tone(660.0f, 0.06f, WaveType::Square, 0.18f);
  tone(880.0f, 0.08f, WaveType::Square, 0.18f, -1.0f, 0.045f);
}

void AudioSystem::sfxCancel() {
  tone(420.0f, 0.06f, WaveType::Square, 0.15f, 240.0f);
}

void AudioSystem::sfxBlip(const std::string& voice) {
  float base = 390.0f;
  WaveType w = WaveType::Square;
  if (voice == "vesper") base = 280.0f;
  else if (voice == "cryo") base = 210.0f;
  else if (voice == "malakor") { base = 145.0f; w = WaveType::Sawtooth; }
  else if (voice == "enemy") base = 460.0f;
  else if (voice == "npc") base = 510.0f;

  float jitter = (static_cast<float>(std::rand() % 100) / 100.0f - 0.5f) * 35.0f;
  tone(base + jitter, 0.032f, w, 0.11f);
}

void AudioSystem::sfxSlash() {
  noise(0.12f, 0.28f);
  tone(740.0f, 0.14f, WaveType::Sawtooth, 0.22f, 180.0f);
}

void AudioSystem::sfxHit() {
  noise(0.18f, 0.35f);
  tone(160.0f, 0.18f, WaveType::Sawtooth, 0.35f, 55.0f);
}

void AudioSystem::sfxHurt() {
  tone(240.0f, 0.08f, WaveType::Sawtooth, 0.32f, 95.0f);
  tone(140.0f, 0.14f, WaveType::Square, 0.28f, 70.0f, 0.05f);
}

void AudioSystem::sfxHeal() {
  tone(523.25f, 0.09f, WaveType::Triangle, 0.25f, -1.0f, 0.0f);
  tone(659.25f, 0.09f, WaveType::Triangle, 0.25f, -1.0f, 0.07f);
  tone(783.99f, 0.14f, WaveType::Triangle, 0.28f, -1.0f, 0.14f);
}

void AudioSystem::sfxSpare() {
  const float notes[] = {523.25f, 659.25f, 783.99f, 1046.5f};
  for (int i = 0; i < 4; ++i) {
    tone(notes[i], 0.14f, WaveType::Triangle, 0.22f, -1.0f, i * 0.06f);
  }
}

void AudioSystem::sfxSave() {
  const float notes[] = {440.0f, 554.37f, 659.25f, 880.0f};
  for (int i = 0; i < 4; ++i) {
    tone(notes[i], 0.16f, WaveType::Sine, 0.26f, -1.0f, i * 0.07f);
  }
}

void AudioSystem::sfxEncounter() {
  tone(600.0f, 0.06f, WaveType::Square, 0.22f, -1.0f, 0.0f);
  tone(820.0f, 0.06f, WaveType::Square, 0.22f, -1.0f, 0.06f);
  tone(980.0f, 0.12f, WaveType::Square, 0.24f, -1.0f, 0.12f);
}

void AudioSystem::sfxLevelUp() {
  const float notes[] = {523.25f, 587.33f, 659.25f, 783.99f, 1046.5f};
  for (int i = 0; i < 5; ++i) {
    tone(notes[i], 0.18f, WaveType::Square, 0.22f, -1.0f, i * 0.08f);
  }
}

void AudioSystem::sfxJump() {
  tone(290.0f, 0.09f, WaveType::Square, 0.14f, 520.0f);
}

void AudioSystem::sfxGraze() {
  tone(1100.0f, 0.03f, WaveType::Triangle, 0.08f);
}

void AudioSystem::mixBuffer(int16_t* out, int numSamples) {
  std::lock_guard<std::mutex> lock(mutex_);
  const float dt = 1.0f / SAMPLE_RATE;
  const float chunkDur = static_cast<float>(numSamples) * dt;

  // Step BGM
  if (!currentTrack_.empty()) {
    int tempoMs = 250;
    WaveType mWave = WaveType::Triangle;
    WaveType bWave = WaveType::Sine;
    std::vector<float> bass;
    const auto& melodies = getTrackData(currentTrack_, tempoMs, mWave, bWave, bass);
    auto it = melodies.find(currentTrack_);
    if (it != melodies.end() && !it->second.empty()) {
      const auto& mel = it->second;
      float stepSec = static_cast<float>(tempoMs) / 1000.0f;
      bgmAccumulator_ += chunkDur;
      if (bgmAccumulator_ >= stepSec) {
        if (bgmAccumulator_ > stepSec * 2.0f) bgmAccumulator_ = 0.0f;
        else bgmAccumulator_ -= stepSec;

        size_t idx = static_cast<size_t>(stepIndex_) % mel.size();
        float mNote = mel[idx];
        float bNote = (idx < bass.size()) ? bass[idx] : 0.0f;
        if (mNote > 0.0f && !muted_.load() && voices_.size() < 64) {
          voices_.push_back(Voice{mWave, mNote, mNote, stepSec * 0.85f, 0.0f, 0.0f, 0.08f, 0.0f, 0x1234u});
        }
        if (bNote > 0.0f && !muted_.load() && voices_.size() < 64) {
          voices_.push_back(Voice{bWave, bNote, bNote, stepSec * 0.9f, 0.0f, 0.0f, 0.06f, 0.0f, 0x5678u});
        }
        stepIndex_++;
      }
    }
  }

  const bool isMuted = muted_.load();
  for (int i = 0; i < numSamples; ++i) {
    float sample = 0.0f;
    for (auto& v : voices_) {
      if (v.delayRemaining > 0.0f) {
        v.delayRemaining -= dt;
        continue;
      }
      if (v.elapsed >= v.duration) continue;

      float t = v.elapsed / v.duration;
      float freq = v.freqStart * std::pow(v.freqEnd / std::max(1.0f, v.freqStart), t);
      float env = 1.0f;
      if (v.elapsed < 0.008f) env = v.elapsed / 0.008f;
      else env = std::max(0.0f, 1.0f - t);

      float oscVal = 0.0f;
      switch (v.wave) {
        case WaveType::Square:
          oscVal = (v.phase < 0.5f) ? 1.0f : -1.0f;
          break;
        case WaveType::Triangle:
          oscVal = 4.0f * std::abs(v.phase - 0.5f) - 1.0f;
          break;
        case WaveType::Sawtooth:
          oscVal = 2.0f * v.phase - 1.0f;
          break;
        case WaveType::Sine:
          oscVal = std::sin(v.phase * 6.2831853f);
          break;
        case WaveType::Noise: {
          v.rngState ^= v.rngState << 13;
          v.rngState ^= v.rngState >> 17;
          v.rngState ^= v.rngState << 5;
          oscVal = static_cast<float>(static_cast<int32_t>(v.rngState)) / 2147483648.0f;
          break;
        }
      }

      v.phase += freq * dt;
      if (v.phase >= 1.0f) v.phase -= std::floor(v.phase);
      v.elapsed += dt;

      if (!isMuted) {
        sample += oscVal * v.volume * env * 0.25f;
      }
    }

    sample = std::max(-0.95f, std::min(0.95f, sample));
    out[i] = static_cast<int16_t>(sample * 32767.0f);
  }

  voices_.erase(
      std::remove_if(voices_.begin(), voices_.end(), [](const Voice& v) { return v.elapsed >= v.duration; }),
      voices_.end());
}

void AudioSystem::audioLoop() {
  WAVEFORMATEX wfx{};
  wfx.wFormatTag = WAVE_FORMAT_PCM;
  wfx.nChannels = 1;
  wfx.nSamplesPerSec = SAMPLE_RATE;
  wfx.wBitsPerSample = 16;
  wfx.nBlockAlign = 2;
  wfx.nAvgBytesPerSec = SAMPLE_RATE * 2;

  HWAVEOUT hWaveOut = nullptr;
  if (waveOutOpen(&hWaveOut, WAVE_MAPPER, &wfx, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR) {
    return;
  }

  std::vector<std::vector<int16_t>> buffers(NUM_BUFFERS, std::vector<int16_t>(CHUNK_SAMPLES, 0));
  std::vector<WAVEHDR> headers(NUM_BUFFERS);

  for (int i = 0; i < NUM_BUFFERS; ++i) {
    headers[i] = WAVEHDR{};
    headers[i].lpData = reinterpret_cast<LPSTR>(buffers[i].data());
    headers[i].dwBufferLength = CHUNK_SAMPLES * sizeof(int16_t);
    waveOutPrepareHeader(hWaveOut, &headers[i], sizeof(WAVEHDR));
    mixBuffer(buffers[i].data(), CHUNK_SAMPLES);
    waveOutWrite(hWaveOut, &headers[i], sizeof(WAVEHDR));
  }

  while (running_.load()) {
    bool didWork = false;
    for (int i = 0; i < NUM_BUFFERS; ++i) {
      if (headers[i].dwFlags & WHDR_DONE) {
        mixBuffer(buffers[i].data(), CHUNK_SAMPLES);
        waveOutWrite(hWaveOut, &headers[i], sizeof(WAVEHDR));
        didWork = true;
      }
    }
    if (!didWork) {
      Sleep(5);
    }
  }

  waveOutReset(hWaveOut);
  for (int i = 0; i < NUM_BUFFERS; ++i) {
    waveOutUnprepareHeader(hWaveOut, &headers[i], sizeof(WAVEHDR));
  }
  waveOutClose(hWaveOut);
}

} // namespace underfall
