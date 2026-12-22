#include "view_raylib/sound_fx.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <initializer_list>
#include <vector>

#include "raylib.h"

#ifdef __EMSCRIPTEN__
#include <emscripten.h>

EM_JS(int, webAudioUpload, (const float* ptr, int len, int rate), {
  const ctx = window._sheepCtx = window._sheepCtx ||
      new (window.AudioContext || window.webkitAudioContext)();
  ctx.resume();
  window._sheepBufs = window._sheepBufs || [];
  const buffer = ctx.createBuffer(1, len, rate);
  buffer.getChannelData(0).set(HEAPF32.subarray(ptr / 4, ptr / 4 + len));
  return window._sheepBufs.push(buffer) - 1;
});

EM_JS(void, webAudioPlay, (int id, float pitch, float gain), {
  const ctx = window._sheepCtx;
  const buffer = window._sheepBufs && window._sheepBufs[id];
  if (!ctx || !buffer) return;
  ctx.resume();
  const source = ctx.createBufferSource();
  const volume = ctx.createGain();
  source.buffer = buffer;
  source.playbackRate.value = pitch;
  volume.gain.value = gain;
  source.connect(volume).connect(ctx.destination);
  source.start();
});
#endif

namespace view_raylib {
namespace {

constexpr int kSampleRate = 22050;
constexpr float kPi = 3.14159265358979323846f;
constexpr std::size_t kSoundCount = 10;

using Samples = std::vector<int16_t>;

enum class Waveform { Square, Triangle, Noise };

#ifdef __EMSCRIPTEN__
using SoundHandle = int;
#else
using SoundHandle = Sound;
#endif

std::array<SoundHandle, kSoundCount> sounds{};
std::array<double, kSoundCount> cooldownUntil{};
std::uint32_t jitterState = 0x00c0ffeeu;
bool initialized = false;

constexpr std::size_t soundIndex(sim::SoundId id) {
  return static_cast<std::size_t>(id);
}

constexpr float cooldownFor(sim::SoundId id) {
  if (id == sim::SoundId::GrazeTick) return 0.08f;
  if (id == sim::SoundId::SheepBaa) return 1.1f;
  if (id == sim::SoundId::SheepdogBark || id == sim::SoundId::WolfGrowl) {
    return 1.4f;
  }
  return 0.0f;
}

float ambientPitchJitter() {
  jitterState ^= jitterState << 13;
  jitterState ^= jitterState >> 17;
  jitterState ^= jitterState << 5;
  return 0.95f + 0.1f * static_cast<float>(jitterState) /
                     static_cast<float>(UINT32_MAX);
}

float oscillator(Waveform waveform, float phase, std::uint32_t& noiseState) {
  switch (waveform) {
    case Waveform::Square:
      return std::sin(phase) >= 0.0f ? 1.0f : -1.0f;
    case Waveform::Triangle:
      return (2.0f / kPi) * std::asin(std::sin(phase));
    case Waveform::Noise:
      noiseState ^= noiseState << 13;
      noiseState ^= noiseState >> 17;
      noiseState ^= noiseState << 5;
      return 2.0f * (static_cast<float>(noiseState) /
                     static_cast<float>(UINT32_MAX)) -
             1.0f;
  }
  return 0.0f;
}

int16_t toSample(float value) {
  value = std::clamp(value, -1.0f, 1.0f);
  return static_cast<int16_t>(std::lround(value * 32767.0f));
}

void appendTone(Samples& buf, float frequency, float seconds,
                Waveform waveform, float volume) {
  const int count = static_cast<int>(seconds * kSampleRate);
  std::uint32_t noiseState = 0x12345678u;
  for (int i = 0; i < count; ++i) {
    const float t = static_cast<float>(i) / kSampleRate;
    const float progress = static_cast<float>(i) / count;
    const float envelope = std::min(1.0f, t / 0.004f) * (1.0f - progress);
    const float phase = 2.0f * kPi * frequency * t;
    buf.push_back(toSample(oscillator(waveform, phase, noiseState) *
                           envelope * volume));
  }
}

Samples makeArpeggio(std::initializer_list<float> frequencies,
                     float noteSeconds, Waveform waveform, float volume) {
  Samples buf;
  for (const float frequency : frequencies) {
    appendTone(buf, frequency, noteSeconds, waveform, volume);
  }
  return buf;
}

Samples makeBlip(float firstFrequency, float secondFrequency) {
  Samples buf;
  appendTone(buf, firstFrequency, 0.045f, Waveform::Square, 0.45f);
  if (secondFrequency > 0.0f) {
    appendTone(buf, secondFrequency, 0.06f, Waveform::Square, 0.45f);
  }
  return buf;
}

Samples makeSweep(float startFrequency, float endFrequency, float seconds,
                  float volume, float noiseMix) {
  Samples buf;
  const int count = static_cast<int>(seconds * kSampleRate);
  float phase = 0.0f;
  std::uint32_t noiseState = 0x9e3779b9u;
  for (int i = 0; i < count; ++i) {
    const float progress = static_cast<float>(i) / count;
    const float t = static_cast<float>(i) / kSampleRate;
    const float frequency =
        startFrequency + (endFrequency - startFrequency) * progress;
    phase += 2.0f * kPi * frequency / kSampleRate;
    const float tone = oscillator(Waveform::Square, phase, noiseState);
    const float noise = oscillator(Waveform::Noise, 0.0f, noiseState);
    const float envelope = std::min(1.0f, t / 0.008f) * (1.0f - progress);
    buf.push_back(toSample(((1.0f - noiseMix) * tone + noiseMix * noise) *
                           envelope * volume));
  }
  return buf;
}

Samples makeBleat() {
  Samples buf;
  constexpr float kSeconds = 0.30f;
  const int count = static_cast<int>(kSeconds * kSampleRate);
  float phase = 0.0f;
  std::uint32_t noiseState = 0x12345678u;
  for (int i = 0; i < count; ++i) {
    const float t = static_cast<float>(i) / kSampleRate;
    const float progress = static_cast<float>(i) / count;
    const float frequency = 300.0f + 35.0f * std::sin(2.0f * kPi * 18.0f * t);
    phase += 2.0f * kPi * frequency / kSampleRate;
    const float envelope = std::sin(kPi * progress);
    const float tremolo = 0.75f + 0.25f * std::sin(2.0f * kPi * 28.0f * t);
    buf.push_back(toSample(oscillator(Waveform::Triangle, phase, noiseState) *
                           envelope * tremolo * 0.65f));
  }
  return buf;
}

SoundHandle loadSound(Samples buf) {
#ifdef __EMSCRIPTEN__
  std::vector<float> pcm;
  pcm.reserve(buf.size());
  for (const int16_t sample : buf) {
    pcm.push_back(static_cast<float>(sample) / 32768.0f);
  }
  return webAudioUpload(pcm.data(), static_cast<int>(pcm.size()),
                        kSampleRate);
#else
  Wave wave{static_cast<unsigned int>(buf.size()), kSampleRate, 16, 1,
            buf.data()};
  return LoadSoundFromWave(wave);
#endif
}

}  // namespace

void initSoundFx() {
#ifdef __EMSCRIPTEN__
  if (initialized) return;
#else
  if (initialized || !IsAudioDeviceReady()) return;
#endif

  cooldownUntil.fill(0.0);
  sounds[soundIndex(sim::SoundId::BuySheep)] = loadSound(makeBlip(880.0f, 1320.0f));
  sounds[soundIndex(sim::SoundId::MergeSheep)] =
      loadSound(makeArpeggio({440.0f, 554.37f, 659.25f}, 0.07f,
                             Waveform::Square, 0.40f));
  sounds[soundIndex(sim::SoundId::GrazeTick)] = loadSound(makeBlip(520.0f, 0.0f));
  sounds[soundIndex(sim::SoundId::SheepBaa)] = loadSound(makeBleat());
  sounds[soundIndex(sim::SoundId::WolfGrowl)] =
      loadSound(makeSweep(110.0f, 55.0f, 0.45f, 0.50f, 0.35f));
  sounds[soundIndex(sim::SoundId::WolfCatch)] =
      loadSound(makeSweep(180.0f, 45.0f, 0.32f, 0.65f, 0.50f));
  sounds[soundIndex(sim::SoundId::LevelComplete)] =
      loadSound(makeArpeggio({392.0f, 523.25f, 659.25f, 783.99f}, 0.09f,
                             Waveform::Square, 0.42f));
  sounds[soundIndex(sim::SoundId::GameOver)] =
      loadSound(makeArpeggio({392.0f, 329.63f, 261.63f, 196.0f}, 0.12f,
                             Waveform::Triangle, 0.55f));
  sounds[soundIndex(sim::SoundId::BuyUpgrade)] =
      loadSound(makeArpeggio({659.25f, 830.61f, 987.77f, 1318.51f}, 0.045f,
                             Waveform::Square, 0.38f));
  sounds[soundIndex(sim::SoundId::SheepdogBark)] =
      loadSound(makeSweep(620.0f, 140.0f, 0.16f, 0.60f, 0.18f));
  initialized = true;
}

void playSoundEvents(const std::vector<sim::SoundEvent>& events) {
#ifdef __EMSCRIPTEN__
  if (!initialized) return;
#else
  if (!initialized || !IsAudioDeviceReady()) return;
#endif

  const double now = GetTime();
  for (const sim::SoundEvent& event : events) {
    const std::size_t index = soundIndex(event.id);
    SoundHandle& sound = sounds[index];
#ifdef __EMSCRIPTEN__
    if (sound < 0) continue;
#else
    if (!IsSoundValid(sound)) continue;
#endif

    const float cooldown = cooldownFor(event.id);
    if (now < cooldownUntil[index]) continue;

    float pitch = 1.0f;
    if (event.id == sim::SoundId::SheepBaa) {
      const int tier = std::clamp(event.tier, 1, 24);
      pitch = 1.0f + 0.04f * static_cast<float>(tier - 1);
    }
    if (cooldown > 0.0f) pitch *= ambientPitchJitter();
#ifdef __EMSCRIPTEN__
    webAudioPlay(sound, pitch, 1.0f);
#else
    SetSoundPitch(sound, pitch);
    SetSoundPan(sound, std::clamp(event.pan, -1.0f, 1.0f));
    PlaySound(sound);
#endif
    cooldownUntil[index] = now + cooldown;
  }
}

void shutdownSoundFx() {
#ifdef __EMSCRIPTEN__
  if (!initialized) return;
  sounds.fill(-1);
#else
  if (!IsAudioDeviceReady()) return;

  for (Sound& sound : sounds) {
    if (IsSoundValid(sound)) UnloadSound(sound);
    sound = Sound{};
  }
#endif
  cooldownUntil.fill(0.0);
  initialized = false;
}

}  // namespace view_raylib
