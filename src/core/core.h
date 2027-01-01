#pragma once

#if defined(__ANDROID__)
#include "android/jni/compat_gl.h"
#include "android/jni/compat_cg.h"
#include "android/jni/compat_audio.h"
#elif defined(__linux__)
#include "linux/compat_gl.h"
#include "android/jni/compat_cg.h"
#include "linux/compat_audio.h"
#else
#error "This build targets Android or Linux (OpenGL ES 3.2)."
#endif

#include <dlfcn.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <functional>
#include <future>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

extern std::string gAndroidSaveDir;

#include "core/shared.h"
#include "core/tune.h"
#include "core/profile.h"

#include "core/math.inl"
#include "core/renderer.inl"
#include "core/signage.inl"
#include "core/roadmap.inl"
#include "core/metro_map.inl"
#include "core/metro_diagram.inl"
