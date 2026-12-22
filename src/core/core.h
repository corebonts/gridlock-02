#pragma once

#ifndef __ANDROID__
#error "This build targets Android (ARM64 OpenGL ES 3.2)."
#endif

#include "android/jni/compat_gl.h"
#include "android/jni/compat_cg.h"
#include "android/jni/compat_audio.h"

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

#include "core/math.inl"
#include "core/renderer.inl"
#include "core/signage.inl"
#include "core/roadmap.inl"
