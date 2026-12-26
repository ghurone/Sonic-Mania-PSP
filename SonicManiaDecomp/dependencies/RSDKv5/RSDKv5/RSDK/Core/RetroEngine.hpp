#ifndef RETROENGINE_H
#define RETROENGINE_H

// ================
// STANDARD LIBS
// ================
#include <stdio.h>
#include <string.h>
#include <cmath>
#include <ctime>

// ================
// STANDARD TYPES
// ================
typedef signed char int8;
typedef unsigned char uint8;
typedef signed short int16;
typedef unsigned short uint16;
typedef signed int int32;
typedef unsigned int uint32;
typedef signed long long int64;
typedef unsigned long long uint64;

typedef uint32 bool32;
typedef uint32 color;

namespace RSDK
{

enum GamePlatforms {
    PLATFORM_PC,
    PLATFORM_PS4,
    PLATFORM_XB1,
    PLATFORM_SWITCH,

    PLATFORM_DEV = 0xFF,
};

enum GameLanguages {
    LANGUAGE_EN,
    LANGUAGE_FR,
    LANGUAGE_IT,
    LANGUAGE_GE,
    LANGUAGE_SP,
    LANGUAGE_JP,
    LANGUAGE_KO,
    LANGUAGE_SC,
    LANGUAGE_TC,
};

enum GameRegions {
    REGION_US,
    REGION_JP,
    REGION_EU,
};

} // namespace RSDK

// =================
// INTELLISENSE HACKS (hopefully rdc doesn't kill me)
// =================

#ifdef _INTELLISENSE_NX
#undef __unix__
#undef __linux__
#endif

#ifdef _INTELLISENSE_ANDROID
#undef _WIN32
#undef _LIBCPP_MSVCRT_LIKE
#endif

#ifndef RETRO_USE_ORIGINAL_CODE
#define RETRO_USE_ORIGINAL_CODE (0)
#endif

#ifndef RETRO_STANDALONE
#define RETRO_STANDALONE (1)
#endif

// ============================
// PLATFORMS
// ============================
#define RETRO_WIN    (0)
#define RETRO_PS4    (1)
#define RETRO_XB1    (2)
#define RETRO_SWITCH (3)
// CUSTOM
#define RETRO_OSX     (4)
#define RETRO_LINUX   (5)
#define RETRO_iOS     (6)
#define RETRO_ANDROID (7)
#define RETRO_UWP     (8)
#define RETRO_PSP     (9)

// ============================
// PLATFORMS (used mostly in legacy but could come in handy here)
// ============================
#define RETRO_STANDARD (0)
#define RETRO_MOBILE   (1)

#define sprintf_s(x, _, ...) snprintf(x, _, __VA_ARGS__)

#if defined _WIN32
#undef sprintf_s

#if defined WINAPI_FAMILY
#if WINAPI_FAMILY != WINAPI_FAMILY_APP
#define RETRO_PLATFORM   (RETRO_WIN)
#define RETRO_DEVICETYPE (RETRO_STANDARD)
#else
#define RETRO_PLATFORM   (RETRO_UWP)
#define RETRO_DEVICETYPE (RETRO_STANDARD)
#endif
#else
#define RETRO_PLATFORM   (RETRO_WIN)
#define RETRO_DEVICETYPE (RETRO_STANDARD)
#endif

#elif defined __APPLE__
#define RETRO_USING_MOUSE
#define RETRO_USING_TOUCH
#include <TargetConditionals.h>

#if TARGET_IPHONE_SIMULATOR
#define RETRO_PLATFORM   (RETRO_iOS)
#define RETRO_DEVICETYPE (RETRO_MOBILE)
#elif TARGET_OS_IPHONE
#define RETRO_PLATFORM   (RETRO_iOS)
#define RETRO_DEVICETYPE (RETRO_MOBILE)
#elif TARGET_OS_MAC
#define RETRO_PLATFORM   (RETRO_OSX)
#define RETRO_DEVICETYPE (RETRO_STANDARD)
#else
#error "Unknown Apple platform"
#endif
#elif defined __ANDROID__
#define RETRO_PLATFORM   (RETRO_ANDROID)
#define RETRO_DEVICETYPE (RETRO_MOBILE)
#elif defined __PSP__
#define RETRO_PLATFORM   (RETRO_PSP)
#define RETRO_DEVICETYPE (RETRO_STANDARD)
#elif defined __SWITCH__
#define RETRO_PLATFORM   (RETRO_SWITCH)
#define RETRO_DEVICETYPE (RETRO_STANDARD)
#elif defined __linux__
#define RETRO_PLATFORM   (RETRO_LINUX)
#define RETRO_DEVICETYPE (RETRO_STANDARD)
#else
#define RETRO_PLATFORM   (RETRO_WIN)
#define RETRO_DEVICETYPE (RETRO_STANDARD)
#endif

#ifndef SCREEN_XMAX
#if RETRO_PLATFORM == RETRO_PSP
#define SCREEN_XMAX (432)
#else
#define SCREEN_XMAX (1280)
#endif
#endif

#ifndef SCREEN_YSIZE
#define SCREEN_YSIZE (240)
#endif

#define SCREEN_CENTERY (SCREEN_YSIZE / 2)

// ============================
// RENDER DEVICE BACKENDS
// ============================
#define RETRO_RENDERDEVICE_DIRECTX9  (0)
#define RETRO_RENDERDEVICE_DIRECTX11 (0)
// CUSTOM
#define RETRO_RENDERDEVICE_SDL2 (0)
#define RETRO_RENDERDEVICE_GLFW (0)
#define RETRO_RENDERDEVICE_VK   (0)
#define RETRO_RENDERDEVICE_EGL  (0)
#define RETRO_RENDERDEVICE_PSP  (0)

// ============================
// AUDIO DEVICE BACKENDS
// ============================
#define RETRO_AUDIODEVICE_XAUDIO (0)
// CUSTOM
#ifndef RETRO_AUDIODEVICE_SDL2
#define RETRO_AUDIODEVICE_SDL2 (0)
#endif
#define RETRO_AUDIODEVICE_OBOE (0)
#define RETRO_AUDIODEVICE_PSP  (0)
#ifndef RETRO_AUDIODEVICE_PORT
#define RETRO_AUDIODEVICE_PORT (0)
#endif
#ifndef RETRO_AUDIODEVICE_MINI
#define RETRO_AUDIODEVICE_MINI (0)
#endif

// ============================
// INPUT DEVICE BACKENDS
// ============================
#define RETRO_INPUTDEVICE_KEYBOARD (1)
#define RETRO_INPUTDEVICE_XINPUT   (0)
#define RETRO_INPUTDEVICE_RAWINPUT (0)
#define RETRO_INPUTDEVICE_STEAM    (0)
#define RETRO_INPUTDEVICE_NX       (0)
// CUSTOM
#define RETRO_INPUTDEVICE_SDL2   (0)
#define RETRO_INPUTDEVICE_GLFW   (0)
#define RETRO_INPUTDEVICE_PDBOAT (0)
#define RETRO_INPUTDEVICE_PSP    (0)

// ============================
// USER CORE BACKENDS
// ============================
#define RETRO_USERCORE_ID (0)

#define RETRO_USERCORE_DUMMY (!(RETRO_USERCORE_ID & 0x80)) // bit 7 disables the dummy core stuff if you ever need that for some odd reason
#define RETRO_USERCORE_STEAM (RETRO_USERCORE_ID == 1)
#define RETRO_USERCORE_PS4   (RETRO_USERCORE_ID == 2)
#define RETRO_USERCORE_XB1   (RETRO_USERCORE_ID == 3)
#define RETRO_USERCORE_NX    (RETRO_USERCORE_ID == 4)
#define RETRO_USERCORE_EOS   (RETRO_USERCORE_ID == 5)

// ============================
// ENGINE CONFIG
// ============================

// Determines if the engine is RSDKv5 rev01 (all versions of mania pre-plus), rev02 (all versions of mania post-plus) or RSDKv5U (sonic origins)
#ifndef RETRO_REVISION
#define RETRO_REVISION (3)
#endif

// RSDKv5 Rev02 (Used prior to Sonic Mania Plus)
#define RETRO_REV01 (RETRO_REVISION >= 1)

// RSDKv5 Rev02 (Used in Sonic Mania Plus)
#define RETRO_REV02 (RETRO_REVISION >= 2)

// RSDKv5U (Used in Sonic Origins)
#define RETRO_REV0U (RETRO_REVISION >= 3)

// Determines if the engine should use EGS features like achievements or not (must be rev02)
#define RETRO_VER_EGS (RETRO_REV02 && 0)

// Enables only EGS's ingame achievements popup without enabling anything else
#define RETRO_USE_DUMMY_ACHIEVEMENTS (RETRO_REV02 && 1)

// Forces all DLC flags to be disabled, this should be enabled in any public releases
#ifndef RSDK_AUTOBUILD
#define RSDK_AUTOBUILD (0)
#endif

// Enables the use of the mod loader
#ifndef RETRO_USE_MOD_LOADER
#define RETRO_USE_MOD_LOADER (!RETRO_USE_ORIGINAL_CODE && 1)
#endif

// Defines the version of the mod loader, this should be changed ONLY if the ModFunctionTable is updated in any way
#ifndef RETRO_MOD_LOADER_VER
#define RETRO_MOD_LOADER_VER (2)
#endif

// Disables the log, not recommended unless it impacts performance
#ifndef RETRO_DISABLE_LOG
#define RETRO_DISABLE_LOG (0)
#endif

// ============================
// PLATFORM INIT
// ============================

#if RETRO_PLATFORM == RETRO_WIN

#ifdef RSDK_USE_SDL2
#undef RETRO_RENDERDEVICE_SDL2
#define RETRO_RENDERDEVICE_SDL2 (1)

#undef RETRO_INPUTDEVICE_SDL2
#define RETRO_INPUTDEVICE_SDL2 (1)

#elif defined(RSDK_USE_DX9)
#undef RETRO_RENDERDEVICE_DIRECTX9
#define RETRO_RENDERDEVICE_DIRECTX9 (1)

#undef RETRO_INPUTDEVICE_XINPUT
#define RETRO_INPUTDEVICE_XINPUT (1)

#undef RETRO_INPUTDEVICE_RAWINPUT
#define RETRO_INPUTDEVICE_RAWINPUT (1)

#elif defined(RSDK_USE_DX11)
#undef RETRO_RENDERDEVICE_DIRECTX11
#define RETRO_RENDERDEVICE_DIRECTX11 (1)

#undef RETRO_INPUTDEVICE_XINPUT
#define RETRO_INPUTDEVICE_XINPUT (1)

#undef RETRO_INPUTDEVICE_RAWINPUT
#define RETRO_INPUTDEVICE_RAWINPUT (1)

#elif defined(RSDK_USE_OGL)
#undef RETRO_RENDERDEVICE_GLFW
#define RETRO_RENDERDEVICE_GLFW (1)

#undef RETRO_INPUTDEVICE_GLFW
#define RETRO_INPUTDEVICE_GLFW (1)

#elif defined(RSDK_USE_VK)
#undef RETRO_RENDERDEVICE_VK
#define RETRO_RENDERDEVICE_VK (1)

#if defined(VULKAN_USE_GLFW)
#undef RETRO_INPUTDEVICE_GLFW
#define RETRO_INPUTDEVICE_GLFW (1)
#endif

#else
#error One of RSDK_USE_DX9, RSDK_USE_DX11, RSDK_USE_SDL2, or RSDK_USE_OGL must be defined.
#endif

#if !RETRO_AUDIODEVICE_MINI
#if !RSDK_USE_SDL2
#undef RETRO_AUDIODEVICE_XAUDIO
#define RETRO_AUDIODEVICE_XAUDIO (1)
#else
#undef RETRO_AUDIODEVICE_SDL2
#define RETRO_AUDIODEVICE_SDL2 (1)
#endif
#endif

#elif RETRO_PLATFORM == RETRO_XB1

#undef RETRO_RENDERDEVICE_DIRECTX11
#define RETRO_RENDERDEVICE_DIRECTX11 (1)

#undef RETRO_AUDIODEVICE_XAUDIO
#define RETRO_AUDIODEVICE_XAUDIO (1)

#undef RETRO_INPUTDEVICE_XINPUT
#define RETRO_INPUTDEVICE_XINPUT (1)

#elif RETRO_PLATFORM == RETRO_LINUX

#if !RETRO_AUDIODEVICE_SDL2
#undef RETRO_AUDIODEVICE_MINI
#define RETRO_AUDIODEVICE_MINI (1)
#endif

#ifdef RSDK_USE_SDL2
#undef RETRO_RENDERDEVICE_SDL2
#define RETRO_RENDERDEVICE_SDL2 (1)
#undef RETRO_INPUTDEVICE_SDL2
#define RETRO_INPUTDEVICE_SDL2 (1)

#undef RETRO_AUDIODEVICE_MINI
#define RETRO_AUDIODEVICE_MINI (0)
#undef RETRO_AUDIODEVICE_SDL2
#define RETRO_AUDIODEVICE_SDL2 (1)

#elif defined(RSDK_USE_OGL)
#undef RETRO_RENDERDEVICE_GLFW
#define RETRO_RENDERDEVICE_GLFW (1)
#undef RETRO_INPUTDEVICE_GLFW
#define RETRO_INPUTDEVICE_GLFW (1)

#elif defined(RSDK_USE_VK)
#undef RETRO_RENDERDEVICE_VK
#define RETRO_RENDERDEVICE_VK (1)

#if defined(VULKAN_USE_GLFW)
#undef RETRO_INPUTDEVICE_GLFW
#define RETRO_INPUTDEVICE_GLFW (1)
#endif

#else
#error RSDK_USE_SDL2, RSDK_USE_OGL or RSDK_USE_VK must be defined.
#endif //! RSDK_USE_SDL2

#elif RETRO_PLATFORM == RETRO_SWITCH
// #undef RETRO_USERCORE_ID
// #define RETRO_USERCORE_ID (4)
// #define RETRO_USERCORE_ID (4 | 0x80)

#ifdef RSDK_USE_SDL2
#undef RETRO_RENDERDEVICE_SDL2
#define RETRO_RENDERDEVICE_SDL2 (1)
#undef RETRO_AUDIODEVICE_SDL2
#define RETRO_AUDIODEVICE_SDL2 (1)
#undef RETRO_INPUTDEVICE_SDL2
#define RETRO_INPUTDEVICE_SDL2 (1)

#elif defined(RSDK_USE_OGL)
#undef RETRO_RENDERDEVICE_EGL
#define RETRO_RENDERDEVICE_EGL (1)
#undef RETRO_INPUTDEVICE_NX
#define RETRO_INPUTDEVICE_NX (1)
#undef RETRO_AUDIODEVICE_SDL2
#define RETRO_AUDIODEVICE_SDL2 (1)

#else
#error RSDK_USE_SDL2 or RSDK_USE_OGL must be defined.
#endif //! RSDK_USE_SDL2

#undef RETRO_INPUTDEVICE_KEYBOARD
#define RETRO_INPUTDEVICE_KEYBOARD (0)
#undef RETRO_USING_MOUSE

#elif RETRO_PLATFORM == RETRO_ANDROID

#if defined RSDK_USE_OGL
#undef RETRO_RENDERDEVICE_EGL
#define RETRO_RENDERDEVICE_EGL (1)
#undef RETRO_INPUTDEVICE_PDBOAT
#define RETRO_INPUTDEVICE_PDBOAT (1)
#undef RETRO_AUDIODEVICE_OBOE
#define RETRO_AUDIODEVICE_OBOE (1)
#else
#error RSDK_USE_OGL must be defined.
#endif

#elif RETRO_PLATFORM == RETRO_PSP

#undef RETRO_RENDERDEVICE_PSP
#define RETRO_RENDERDEVICE_PSP (1)
#undef RETRO_AUDIODEVICE_PSP
#define RETRO_AUDIODEVICE_PSP (1)
#undef RETRO_INPUTDEVICE_PSP
#define RETRO_INPUTDEVICE_PSP (1)

#undef RETRO_INPUTDEVICE_KEYBOARD
#define RETRO_INPUTDEVICE_KEYBOARD (0)
#undef RETRO_USING_MOUSE

#elif RETRO_PLATFORM == RETRO_OSX || RETRO_PLATFORM == RETRO_iOS

#undef RETRO_RENDERDEVICE_SDL2
#define RETRO_RENDERDEVICE_SDL2 (1)

#undef RETRO_AUDIODEVICE_SDL2
#define RETRO_AUDIODEVICE_SDL2 (1)

#undef RETRO_INPUTDEVICE_SDL2
#define RETRO_INPUTDEVICE_SDL2 (1)

#endif

#if RETRO_PLATFORM == RETRO_WIN || RETRO_PLATFORM == RETRO_UWP

// All windows systems need windows API for LoadLibrary()
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#if RETRO_AUDIODEVICE_XAUDIO
#include <XAudio2.h>
#elif RETRO_AUDIODEVICE_PORT
#include <portaudio.h>
#elif RETRO_AUDIODEVICE_MINI
#define MA_NO_DECODING
#define MA_NO_ENCODING
#define MA_NO_RESOURCE_MANAGER 
#define MA_NO_ENGINE
#include <miniaudio/miniaudio.h>
#endif

#if RETRO_INPUTDEVICE_XINPUT
#include <Xinput.h>
#endif

#if RETRO_RENDERDEVICE_DIRECTX9 || RETRO_RENDERDEVICE_DIRECTX11
#include <timeapi.h>
#include <commctrl.h>
#include <dbt.h>

#include <string>

#if RETRO_RENDERDEVICE_DIRECTX9
#include <d3d9.h>
#elif RETRO_RENDERDEVICE_DIRECTX11
#include <d3d11_1.h>
#endif

#undef LoadImage
#elif RETRO_RENDERDEVICE_GLFW
#include <GL/glew.h>
#include <GLFW/glfw3.h>

#elif RETRO_RENDERDEVICE_VK

#ifdef VULKAN_USE_GLFW
#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
#endif

#endif

#endif // ! RETRO_WIN

#if RETRO_PLATFORM == RETRO_OSX

#include "cocoaHelpers.hpp"
#elif RETRO_PLATFORM == RETRO_iOS

#include "cocoaHelpers.hpp"
#elif RETRO_PLATFORM == RETRO_LINUX || RETRO_PLATFORM == RETRO_SWITCH

#if RETRO_AUDIODEVICE_PORT
#include <portaudio.h>
#elif RETRO_AUDIODEVICE_MINI
#define MA_NO_DECODING
#define MA_NO_ENCODING
#define MA_NO_RESOURCE_MANAGER 
#define MA_NO_ENGINE
#include <miniaudio/miniaudio.h>
#endif

#if RETRO_RENDERDEVICE_GLFW
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#elif RETRO_RENDERDEVICE_EGL
#include <glad/glad.h>
#include <EGL/egl.h>    // EGL library
#include <EGL/eglext.h> // EGL extensions

#elif RETRO_RENDERDEVICE_VK
#if RETRO_PLATFORM == RETRO_LINUX

#ifdef VULKAN_USE_GLFW
#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
#endif

#endif
#endif

#if RETRO_PLATFORM == RETRO_SWITCH
#define PrintConsole _PrintConsole
#include <switch.h>
extern "C" {
#include <dyn.h>
}
#undef PrintConsole
#endif

#elif RETRO_PLATFORM == RETRO_ANDROID

#if RETRO_RENDERDEVICE_EGL
#include <EGL/egl.h> // EGL library
#include <GLES2/gl2.h>
#endif

#include <androidHelpers.hpp>

#undef RETRO_USING_MOUSE
#endif

#if RETRO_RENDERDEVICE_SDL2 || RETRO_INPUTDEVICE_SDL2 || RETRO_AUDIODEVICE_SDL2
#if RETRO_PLATFORM == RETRO_OSX
// yeah, I dunno how you're meant to do the below with macOS frameworks so leaving this as is for rn :P
#include <SDL2/SDL.h>
#else
// This is the way of including SDL that is recommended by the devs themselves:
// https://wiki.libsdl.org/FAQDevelopment#do_i_include_sdl.h_or_sdlsdl.h
#include "SDL.h"
#endif
#endif

#if RETRO_PLATFORM == RETRO_PSP
#include <pspkernel.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <pspgu.h>
#include <pspgum.h>
#include <pspaudio.h>
#include <psppower.h>
#include <psputils.h>
#include <pspthreadman.h>
#include <psprtc.h>
#include "RSDK/Core/PSPStubs.hpp"
// Memory pools (KB). Measured peaks over every scene (PSP mem lines, 2026-10-07): stages 16.8MB (MSZ Encore), sound
// effects ~11.4MB (SSZ2), temporary ~1.3MB with the capped scene entity list (Scene.cpp), strings 49KB, music 8KB (the
// ATRAC3 tracks stream). The RAM for the bigger stage/sfx pools comes from strings/music and the screens' unused arrays.
#ifndef PSP_MEM_SAVING
#define PSP_MEM_SAVING (0)
#endif
// PSP_MEM_SAVING (make PSP_MEM_SAVING=1): the PSP-1000 build. It runs on every model: at boot InitStorage (Storage.cpp)
// measures the heap, and with the extra memory of the PSP-2000 and later it uses the pools below. With 24MB (PSP-1000,
// or a slim without the CFW's extra memory) it switches to its low-memory mode:
// - the stage pool gets what is left; the sound effect cache and the temporary pool move to the 4MB volatile partition;
// - sound effects stream from Data.psp into that cache instead of all being kept (Audio.cpp, the PSPSfx* functions): an
//   effect not in the cache starts once it has been read (~10ms);
// - stage sheets that don't fit in the stage pool borrow the top of the cache (Sprite.cpp, PSPAllocSheetPixels);
// - the small font keeps only its latin glyphs while the language uses them (Sprite.cpp);
// - sleep mode: the volatile partition is given back to the PSP and taken again on resume (PSPVolatileSafePoint).
// Also in this build, whatever the model (memory the low-memory mode needs; same behaviour):
// - the type groups are lists through one node pool instead of a full array each (Object.hpp: 1.2MB less);
// - the temporary replay buffers share the write/read ones, packing/unpacking in place (GameVariables.h: 2MB less);
// - the user databases are the two Mania uses (UserStorage.hpp).
#ifndef PSP_HEAP_SPARE_KB
#define PSP_HEAP_SPARE_KB (2048) // what the full pools must leave free (the engine's other allocations)
#endif
#ifndef PSP_LOW_STG_KB
#define PSP_LOW_STG_KB (12288) // (the heap keeps ~800KB free in stages on a PSP: the rotozoom scratch is freed between scenes)
#endif
#ifndef PSP_LOW_SFX_KB
#define PSP_LOW_SFX_KB (3008)
#endif
#ifndef PSP_STG_KB
#define PSP_STG_KB (17664)
#endif
#ifndef PSP_MUS_KB
// without ATRAC3 music, MUS holds a whole .ogg (zone tracks ~2MB, largest 3.7MB) + 512KB vorbis scratch
#define PSP_MUS_KB (5 * 1024)
#endif
#ifndef PSP_MUS_STREAM_KB
#define PSP_MUS_STREAM_KB (128) // with them (Data.psp or Music/)
#endif
#ifndef PSP_SFX_KB
#define PSP_SFX_KB (11776)
#endif
#ifndef PSP_STR_KB
#define PSP_STR_KB (128)
#endif
#ifndef PSP_TMP_KB
#define PSP_TMP_KB (2048)
#endif

// --- PSP profiler: microsecond accumulators dumped to the log every 120 frames ---
// AUDLOCK: time the game thread spent blocked on the audio lock (the mixer holds it while decoding music)
enum { PSPPROF_OBJUPDATE, PSPPROF_DRAW, PSPPROF_COPY, PSPPROF_GUWAIT, PSPPROF_VBLANK, PSPPROF_FRAME, PSPPROF_AUDIO, PSPPROF_AUDLOCK, PSPPROF_MAX };
extern unsigned long long pspProf[PSPPROF_MAX];
// waits for the GE to stop reading the engine framebuffers (PSPRenderDevice.cpp); call before drawing into them
void PSPWaitDisplayList();
// logs the top classes by update/draw time and the tile layer time since the last call (Object.cpp)
void PSPReportClassProfile(uint32 frames);
// 3D faces queued for the GE (PSPRenderDevice.cpp): every CPU draw into the framebuffer must flush them first
extern bool psp3DPending;
void PSPFlush3D();
#define PSP_FLUSH_3D()                                                                                                                         do {                                                                                                                                           if (psp3DPending)                                                                                                                              PSPFlush3D();                                                                                                                      } while (0)
// a CPU draw confined to [x1,x2)x[y1,y2) only has to wait for queued 3D that it overlaps
void PSPFlush3DRect(int x1, int y1, int x2, int y2);
#define PSP_FLUSH_3D_RECT(x1, y1, x2, y2)                                                                                                      do {                                                                                                                                           if (psp3DPending)                                                                                                                              PSPFlush3DRect(x1, y1, x2, y2);                                                                                                    } while (0)
extern unsigned int psp3DFlushes, psp3DTriangles; // since the last perf report
extern unsigned int pspGeLayerSprites;
extern unsigned int pspLayoutSerial; // changes with every tile set in a layer
extern unsigned long long pspGeRotoGenUS, pspGeRotoFlushUS, pspGeClutUS;
extern unsigned int pspRotoWalkRuns, pspGeClutCount;
// input recording/replay (PSPInputDevice.cpp)
enum { PSP_INPUT_RECORD = 1, PSP_INPUT_REPLAY = 2 };
extern int pspInputMode;
extern int pspReplayStopAt, pspReplayQuitAt;
extern int pspGeModels; // 3D models drawn whole by the GE (boot.txt "nogemodels" turns it off)
void PSPInputRecordingInit(int mode, const char *name);
void PSPSaveInputRecording();
extern int pspLogEveryReport; // write the log to the Memory Stick every perf report (boot.txt "logflush")
extern int pspFrameSkipMode, pspUpdatesPerDraw, pspFrameUpdates; // frame pacing (PSPRenderDevice.cpp)
extern unsigned long long pspExtraUpdateUS;
extern int pspFrameCheck;
extern int pspMusicTest; // boot.txt "framecheck": verifies what reaches the LCD
extern int pspGeSyncTest;
extern int pspGeSprites; // sprites drawn by the GE (boot.txt "nogesprites" turns it off)
extern unsigned int pspGeSpriteCount, pspSpriteCacheCopies, pspSpriteCacheResets;
extern int pspRotoSegment, pspRotoCheck, pspRotoStrips, pspRotoGeRun, pspEmuGeLayers, pspGeOverlap, pspRotoIndexRun;
extern unsigned int pspRotoIndexRows;
void PSPKick3DIfIdle(); // between objects' draws (PSPRenderDevice.cpp)
void PSPRotoFreeMaps(); // the rotozoom cell map, on scene loads (PSPRenderDevice.cpp)
// what the main thread is doing, for a freeze report (main.cpp): a constant string, set at the main steps
extern volatile const char *pspPhase;
extern int pspGeKickKB;
extern unsigned int pspGeIdleKicks, pspGeBusySkips; // rotozoom layers drawn from a whole-layer texture: pixels per line; self-check
extern int pspGeLayers; // tile layers drawn by the GE (boot.txt "nogelayers" turns it off)
// keeps the GE's copy of the tileset in step with tilesetPixels (PSPRenderDevice.cpp)
void PSPUpdateTileAtlas(int tile, int count);
extern unsigned long long psp3DFlushUS;
extern unsigned long long psp3DFlushParts[4];
extern unsigned int psp3DCopiedPixels;
// writes buffered log lines to the Memory Stick and enables log buffering (Debug.cpp)
void PSPFlushLog();
// writes achievements saved since the last call (UserCore.cpp)
void PSPFlushUserData();
static inline unsigned long long PSPProfNow()
{
    unsigned long long t;
    sceRtcGetCurrentTick(&t);
    return t;
}
// Per object / per 3D scene / per item timers: each clock read is a ~1us system call, a millisecond or more a frame in
// busy scenes, so they only run with boot.txt "prof" (they read 0 otherwise).
extern int pspProfDetail;
static inline unsigned long long PSPProfFine()
{
    if (!pspProfDetail)
        return 0;
    unsigned long long t;
    sceRtcGetCurrentTick(&t);
    return t;
}
#define PSP_PROF_BEGIN(id) unsigned long long _pspProfT##id = PSPProfNow()
#define PSP_PROF_END(id)   pspProf[id] += PSPProfNow() - _pspProfT##id

// --- scene load profile: time per asset kind during one scene load, logged with "PSP load" (RetroEngine.cpp) ---
// ANIM includes the sheets it loads; STATIC is the per-class static variable lookup; DEFRAG is pool compaction (any phase)
enum { PSPLOAD_SHEET, PSPLOAD_ANIM, PSPLOAD_SFX, PSPLOAD_MESH, PSPLOAD_STATIC, PSPLOAD_DEFRAG, PSPLOAD_MAX };
extern unsigned long long pspLoadProf[PSPLOAD_MAX];
extern unsigned long long pspLoadIO[PSPLOAD_MAX], pspLoadDecryptUS, pspLoadGifUS; // scene load: Memory Stick time per category, decrypting, GIF decoding
unsigned long long PSPPackIoUS();
struct PSPLoadTimer {
    int id;
    unsigned long long start, io;
    PSPLoadTimer(int id) : id(id), start(PSPProfNow()), io(PSPPackIoUS()) {}
    ~PSPLoadTimer()
    {
        pspLoadProf[id] += PSPProfNow() - start;
        pspLoadIO[id] += PSPPackIoUS() - io;
    }
};
#else
#include <theora/theoradec.h>
#endif

// ============================
// ENGINE INCLUDES
// ============================

#include "RSDK/Storage/Storage.hpp"
#include "RSDK/Core/Math.hpp"
#include "RSDK/Storage/Text.hpp"
#include "RSDK/Core/Reader.hpp"
#include "RSDK/Graphics/Animation.hpp"
#include "RSDK/Audio/Audio.hpp"
#include "RSDK/Input/Input.hpp"
#include "RSDK/Scene/Object.hpp"
#include "RSDK/Graphics/Palette.hpp"
#include "RSDK/Graphics/Drawing.hpp"
#include "RSDK/Graphics/Scene3D.hpp"
#include "RSDK/Scene/Scene.hpp"
#include "RSDK/Scene/Collision.hpp"
#include "RSDK/Graphics/Sprite.hpp"
#include "RSDK/Graphics/Video.hpp"
#include "RSDK/Dev/Debug.hpp"
#include "RSDK/User/Core/UserCore.hpp"
#include "RSDK/User/Core/UserAchievements.hpp"
#include "RSDK/User/Core/UserLeaderboards.hpp"
#include "RSDK/User/Core/UserStats.hpp"
#include "RSDK/User/Core/UserPresence.hpp"
#include "RSDK/User/Core/UserStorage.hpp"
#include "RSDK/Core/Link.hpp"
#if RETRO_USE_MOD_LOADER
#include "RSDK/Core/ModAPI.hpp"
#endif

// Default Objects
#include "RSDK/Scene/Objects/DefaultObject.hpp"
#if RETRO_REV02
#include "RSDK/Scene/Objects/DevOutput.hpp"
#endif

#if !RETRO_REV0U
#define ENGINE_VERSION (5)
#define ENGINE_V_NAME  "v5"
#else
#define ENGINE_VERSION (engine.version)
#define ENGINE_V_NAME  "v5U"
#endif

namespace RSDK
{

struct RetroEngine {
    RetroEngine() {}

#if RETRO_STANDALONE
    bool32 useExternalCode = true;
#else
    bool32 useExternalCode = false;
#endif

    bool32 devMenu        = false;
    bool32 consoleEnabled = false;

    bool32 confirmFlip = false; // swaps A/B, used for nintendo and etc controllers
    bool32 XYFlip      = false; // swaps X/Y, used for nintendo and etc controllers

    uint8 focusState = 0;
    uint8 inFocus    = 0;
#if !RETRO_USE_ORIGINAL_CODE
    uint8 focusPausedChannel[CHANNEL_COUNT];
#endif

    bool32 initialized = false;
    bool32 hardPause   = false;

#if RETRO_REV0U
    uint8 version = 5; // determines what RSDK version to use, default to RSDKv5 since thats the "core" version

    const char *gamePlatform;
    const char *gameRenderType;
    const char *gameHapticSetting;

#if !RETRO_USE_ORIGINAL_CODE
    int32 gameReleaseID     = 0;
    const char *releaseType = "USE_STANDALONE";
#endif
#endif

    int32 storedShaderID      = SHADER_NONE;
    int32 storedState         = ENGINESTATE_LOAD;
    int32 gameSpeed           = 1;
    int32 fastForwardSpeed    = 8;
    bool32 frameStep          = false;
    bool32 showPaletteOverlay = false;
    uint8 showUpdateRanges    = 0;
    uint8 showEntityInfo      = 0;
    bool32 drawGroupVisible[DRAWGROUP_COUNT];

    // Image/Video support
    double displayTime       = 0.0;
    double videoStartDelay   = 0.0;
    double imageFadeSpeed    = 0.0;
    bool32 (*skipCallback)() = NULL;

    bool32 streamsEnabled = true;
    float streamVolume    = 1.0f;
    float soundFXVolume   = 1.0f;
};

extern RetroEngine engine;

#if RETRO_REV02
typedef void (*LogicLinkHandle)(EngineInfo *info);
#else
typedef void (*LogicLinkHandle)(EngineInfo info);
#endif

extern LogicLinkHandle linkGameLogic;

// ============================
// CORE ENGINE FUNCTIONS
// ============================

int32 RunRetroEngine(int32 argc, char *argv[]);
void ProcessEngine();

void ParseArguments(int32 argc, char *argv[]);

void InitEngine();
void StartGameObjects();

#if RETRO_USE_MOD_LOADER
void LoadGameXML(bool pal = false);
void LoadXMLWindowText(const tinyxml2::XMLElement *gameElement);
void LoadXMLPalettes(const tinyxml2::XMLElement *gameElement);
void LoadXMLObjects(const tinyxml2::XMLElement* gameElement);
void LoadXMLSoundFX(const tinyxml2::XMLElement* gameElement);
void LoadXMLStages(const tinyxml2::XMLElement* gameElement);
#endif

void LoadGameConfig();
void InitGameLink();

void ProcessDebugCommands();

inline void SetEngineState(uint8 state)
{
    bool32 stepOver = (sceneInfo.state & ENGINESTATE_STEPOVER) == ENGINESTATE_STEPOVER;
    sceneInfo.state = state;
    if (stepOver)
        sceneInfo.state |= ENGINESTATE_STEPOVER;
}

#if RETRO_REV0U
inline void SetGameFinished() { sceneInfo.state = ENGINESTATE_GAME_FINISHED; }
#endif

extern int32 *globalVarsPtr;

#if RETRO_REV0U
extern void (*globalVarsInitCB)(void *globals);

inline void RegisterGlobalVariables(void **globals, int32 size, void (*initCB)(void *globals))
{
    AllocateStorage(globals, size, DATASET_STG, true);
    globalVarsPtr    = (int32 *)*globals;
    globalVarsInitCB = initCB;
}
#else
inline void RegisterGlobalVariables(void **globals, int32 size)
{
    AllocateStorage(globals, size, DATASET_STG, true);
    globalVarsPtr = (int32 *)*globals;
}
#endif

// Some misc API stuff that needs a home

// Used to Init API stuff that should be done regardless of Render/Audio/Input device APIs
void InitCoreAPI();
void ReleaseCoreAPI();

void InitConsole();
void ReleaseConsole();

void SendQuitMsg();

#if RETRO_REV0U
#include "Legacy/RetroEngineLegacy.hpp"
#endif

} // namespace RSDK

#include "Link.hpp"

#endif //! RETROENGINE_H
