#pragma once

#include <dlfcn.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <mutex>

// ============================================================================
//  Linux SDL2 Audio Output Driver (zero libsdl2-dev headers required!)
//  Matches AndroidAudioOut<MixerT> API 100%, with silent/offline fallback.
// ============================================================================

inline bool gLinuxNoAudio = false;

template <typename MixerT>
struct LinuxAudioOut {
  static constexpr uint32_t kSdlInitAudio = 0x00000010u;
  static constexpr uint16_t kAudioF32Sys = 0x8120u;

  struct SdlAudioSpec {
    int freq = 0;
    uint16_t format = 0;
    uint8_t channels = 0;
    uint8_t silence = 0;
    uint16_t samples = 0;
    uint16_t padding = 0;
    uint32_t size = 0;
    void (*callback)(void *userdata, uint8_t *stream, int len) = nullptr;
    void *userdata = nullptr;
  };

  using PfnInitSubSystem = int (*)(uint32_t);
  using PfnQuitSubSystem = void (*)(uint32_t);
  using PfnOpenAudioDevice = uint32_t (*)(const char *, int, const SdlAudioSpec *, SdlAudioSpec *, int);
  using PfnPauseAudioDevice = void (*)(uint32_t, int);
  using PfnCloseAudioDevice = void (*)(uint32_t);
  using PfnGetError = const char *(*)(void);

  void *sdlLib = nullptr;
  PfnInitSubSystem sdlInitSub = nullptr;
  PfnQuitSubSystem sdlQuitSub = nullptr;
  PfnOpenAudioDevice sdlOpenDev = nullptr;
  PfnPauseAudioDevice sdlPauseDev = nullptr;
  PfnCloseAudioDevice sdlCloseDev = nullptr;
  PfnGetError sdlGetError = nullptr;

  uint32_t dev = 0;
  bool sdlAudioInited = false;
  bool silent = false;
  MixerT *mixer = nullptr;
  int sampleRate = 44100;
  std::atomic<bool> running{false};
  std::mutex lifeMu;

  static void audioCallback(void *userData, uint8_t *stream, int len) {
    auto *self = static_cast<LinuxAudioOut *>(userData);
    const int numFrames = len / (int)(2 * sizeof(float));
    float *out = reinterpret_cast<float *>(stream);
    if (!self->running.load(std::memory_order_relaxed) || !self->mixer) {
      memset(out, 0, (size_t)len);
      return;
    }
    constexpr int CHUNK = 512;
    float L[CHUNK], R[CHUNK];
    int done = 0;
    while (done < numFrames) {
      int n = std::min(CHUNK, numFrames - done);
      self->mixer->render(L, R, n);
      float *dst = out + done * 2;
      for (int i = 0; i < n; i++) {
        dst[i * 2] = L[i];
        dst[i * 2 + 1] = R[i];
      }
      done += n;
    }
  }

  bool loadSdlAudio() {
    if (sdlLib) return sdlOpenDev != nullptr;
    sdlLib = dlopen("libSDL2-2.0.so.0", RTLD_LAZY | RTLD_LOCAL);
    if (!sdlLib) sdlLib = dlopen("libSDL2.so", RTLD_LAZY | RTLD_LOCAL);
    if (!sdlLib) {
      fprintf(stderr, "[W/Gridlock02] Audio: libSDL2-2.0.so.0 not found; running silent.\n");
      return false;
    }
    sdlInitSub = reinterpret_cast<PfnInitSubSystem>(dlsym(sdlLib, "SDL_InitSubSystem"));
    sdlQuitSub = reinterpret_cast<PfnQuitSubSystem>(dlsym(sdlLib, "SDL_QuitSubSystem"));
    sdlOpenDev = reinterpret_cast<PfnOpenAudioDevice>(dlsym(sdlLib, "SDL_OpenAudioDevice"));
    sdlPauseDev = reinterpret_cast<PfnPauseAudioDevice>(dlsym(sdlLib, "SDL_PauseAudioDevice"));
    sdlCloseDev = reinterpret_cast<PfnCloseAudioDevice>(dlsym(sdlLib, "SDL_CloseAudioDevice"));
    sdlGetError = reinterpret_cast<PfnGetError>(dlsym(sdlLib, "SDL_GetError"));
    if (!sdlInitSub || !sdlOpenDev || !sdlPauseDev || !sdlCloseDev) {
      fprintf(stderr, "[W/Gridlock02] Audio: missing SDL2 audio symbols; running silent.\n");
      sdlOpenDev = nullptr;
      return false;
    }
    return true;
  }

  bool start(MixerT *m, int sr) {
    std::lock_guard<std::mutex> lk(lifeMu);
    mixer = m;
    sampleRate = sr;
    stopLocked();

    if (gLinuxNoAudio) {
      silent = true;
      running.store(true, std::memory_order_release);
      return true;
    }

    if (!loadSdlAudio()) {
      silent = true;
      running.store(true, std::memory_order_release);
      return true;
    }

    if (!sdlAudioInited) {
      if (sdlInitSub(kSdlInitAudio) != 0) {
        fprintf(stderr, "[W/Gridlock02] Audio: SDL_InitSubSystem(AUDIO) failed: %s; running silent.\n",
                sdlGetError ? sdlGetError() : "?");
        silent = true;
        running.store(true, std::memory_order_release);
        return true;
      }
      sdlAudioInited = true;
    }

    SdlAudioSpec want{};
    want.freq = sr;
    want.format = kAudioF32Sys;
    want.channels = 2;
    want.samples = 1024;
    want.callback = audioCallback;
    want.userdata = this;

    SdlAudioSpec have{};
    dev = sdlOpenDev(nullptr, 0, &want, &have, 0);
    if (dev == 0) {
      fprintf(stderr, "[W/Gridlock02] Audio: SDL_OpenAudioDevice failed: %s; running silent.\n",
              sdlGetError ? sdlGetError() : "?");
      silent = true;
      running.store(true, std::memory_order_release);
      return true;
    }

    silent = false;
    running.store(true, std::memory_order_release);
    sdlPauseDev(dev, 0);
    fprintf(stderr, "[I/Gridlock02] SDL2 audio started: sr=%d ch=%u samples=%u\n",
            have.freq, (unsigned)have.channels, (unsigned)have.samples);
    return true;
  }

  void pollRestart() {}

  void pause() {
    std::lock_guard<std::mutex> lk(lifeMu);
    running.store(false, std::memory_order_release);
    if (dev && sdlPauseDev) sdlPauseDev(dev, 1);
  }

  void resume() {
    std::lock_guard<std::mutex> lk(lifeMu);
    running.store(true, std::memory_order_release);
    if (dev && sdlPauseDev) sdlPauseDev(dev, 0);
  }

  void stop() {
    std::lock_guard<std::mutex> lk(lifeMu);
    stopLocked();
    if (sdlAudioInited && sdlQuitSub) {
      sdlQuitSub(kSdlInitAudio);
      sdlAudioInited = false;
    }
  }

  bool pumpOffline(int numFrames, float &outPeak, bool &outFinite) {
    outPeak = 0.0f;
    outFinite = true;
    if (!mixer || numFrames <= 0) return false;
    const bool wasRunning = running.load(std::memory_order_relaxed);
    running.store(true, std::memory_order_release);
    constexpr int CHUNK = 512;
    float L[CHUNK], R[CHUNK];
    int done = 0;
    while (done < numFrames) {
      int n = std::min(CHUNK, numFrames - done);
      mixer->render(L, R, n);
      for (int i = 0; i < n; i++) {
        if (!std::isfinite(L[i]) || !std::isfinite(R[i])) {
          outFinite = false;
        } else {
          outPeak = std::max(outPeak, std::max(std::fabs(L[i]), std::fabs(R[i])));
        }
      }
      done += n;
    }
    if (!wasRunning) running.store(false, std::memory_order_release);
    return true;
  }

 private:
  void stopLocked() {
    running.store(false, std::memory_order_release);
    if (dev && sdlCloseDev) {
      sdlCloseDev(dev);
      dev = 0;
    }
  }
};

template <typename MixerT>
using PlatformAudioOut = LinuxAudioOut<MixerT>;
