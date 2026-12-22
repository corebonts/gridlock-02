#pragma once

#include <aaudio/AAudio.h>
#include <android/log.h>
#include <atomic>
#include <algorithm>
#include <cstring>
#include <mutex>

// Lock-free stereo AAudio output driver matching Mixer::render(float *L, float *R, int n)
template <typename MixerT>
struct AndroidAudioOut {
  AAudioStream *stream = nullptr;
  MixerT *mixer = nullptr;
  int sampleRate = 44100;
  std::atomic<bool> running{false};
  std::atomic<bool> needsRestart{false};
  std::mutex lifeMu;

  static aaudio_data_callback_result_t dataCallback(AAudioStream *, void *userData, void *audioData, int32_t numFrames) {
    auto *self = static_cast<AndroidAudioOut *>(userData);
    float *out = static_cast<float *>(audioData);
    if (!self->running.load(std::memory_order_relaxed) || !self->mixer) {
      memset(out, 0, (size_t)numFrames * 2 * sizeof(float));
      return AAUDIO_CALLBACK_RESULT_CONTINUE;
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
    return AAUDIO_CALLBACK_RESULT_CONTINUE;
  }

  static void errorCallback(AAudioStream *, void *userData, aaudio_result_t error) {
    auto *self = static_cast<AndroidAudioOut *>(userData);
    __android_log_print(ANDROID_LOG_WARN, "Gridlock02", "AAudio error callback: %d (%s)", error, AAudio_convertResultToText(error));
    if (error == AAUDIO_ERROR_DISCONNECTED) {
      self->needsRestart.store(true, std::memory_order_release);
    }
  }

  bool start(MixerT *m, int sr) {
    std::lock_guard<std::mutex> lk(lifeMu);
    mixer = m;
    sampleRate = sr;
    stopLocked();

    AAudioStreamBuilder *b = nullptr;
    if (AAudio_createStreamBuilder(&b) != AAUDIO_OK || !b) return false;
    AAudioStreamBuilder_setDirection(b, AAUDIO_DIRECTION_OUTPUT);
    AAudioStreamBuilder_setSharingMode(b, AAUDIO_SHARING_MODE_SHARED);
    AAudioStreamBuilder_setSampleRate(b, sr);
    AAudioStreamBuilder_setChannelCount(b, 2);
    AAudioStreamBuilder_setFormat(b, AAUDIO_FORMAT_PCM_FLOAT);
    AAudioStreamBuilder_setPerformanceMode(b, AAUDIO_PERFORMANCE_MODE_LOW_LATENCY);
    AAudioStreamBuilder_setUsage(b, AAUDIO_USAGE_GAME);
    AAudioStreamBuilder_setDataCallback(b, dataCallback, this);
    AAudioStreamBuilder_setErrorCallback(b, errorCallback, this);

    aaudio_result_t r = AAudioStreamBuilder_openStream(b, &stream);
    AAudioStreamBuilder_delete(b);
    if (r != AAUDIO_OK || !stream) {
      __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "AAudio openStream failed: %s", AAudio_convertResultToText(r));
      stream = nullptr;
      return false;
    }

    int32_t burst = AAudioStream_getFramesPerBurst(stream);
    if (burst > 0) AAudioStream_setBufferSizeInFrames(stream, burst * 2);

    running.store(true, std::memory_order_release);
    needsRestart.store(false, std::memory_order_release);
    r = AAudioStream_requestStart(stream);
    if (r != AAUDIO_OK) {
      __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "AAudio requestStart failed: %s", AAudio_convertResultToText(r));
      stopLocked();
      return false;
    }
    __android_log_print(ANDROID_LOG_INFO, "Gridlock02", "AAudio started: sr=%d burst=%d",
                        AAudioStream_getSampleRate(stream), burst);
    return true;
  }

  void pollRestart() {
    if (needsRestart.exchange(false, std::memory_order_acq_rel) && mixer) {
      start(mixer, sampleRate);
    }
  }

  void pause() {
    std::lock_guard<std::mutex> lk(lifeMu);
    running.store(false, std::memory_order_release);
    if (stream) AAudioStream_requestPause(stream);
  }

  void resume() {
    std::lock_guard<std::mutex> lk(lifeMu);
    if (!stream) {
      if (mixer) {
        lifeMu.unlock();
        start(mixer, sampleRate);
        lifeMu.lock();
      }
      return;
    }
    running.store(true, std::memory_order_release);
    if (AAudioStream_requestStart(stream) != AAUDIO_OK) {
      needsRestart.store(true, std::memory_order_release);
    }
  }

  void stop() {
    std::lock_guard<std::mutex> lk(lifeMu);
    stopLocked();
  }

 private:
  void stopLocked() {
    running.store(false, std::memory_order_release);
    if (stream) {
      AAudioStream_requestStop(stream);
      AAudioStream_close(stream);
      stream = nullptr;
    }
  }
};

template <typename MixerT>
using PlatformAudioOut = AndroidAudioOut<MixerT>;
