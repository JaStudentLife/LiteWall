// =============================================================================
//  LiteWall - featherweight video wallpaper for Windows 10 / 11   (single file)
//
//  * Plays any video behind the desktop icons on the GPU's video decoder
//    (Media Foundation + D3D11 flip-model swap chains). No browser, no runtime.
//  * Goes idle whenever the desktop can't be seen: fullscreen or maximized apps,
//    locked PC, screen off, battery / energy saver. After 30 s idle it unloads
//    the decoder completely, so it holds almost no RAM or VRAM while you work.
//  * No window to keep open: it lives in the tray, starts with Windows, and
//    Explorer gets a right-click "Set as video wallpaper" on every video.
//  * Lock screen match: the lock screen and the normal Windows wallpaper get a
//    frame of the video. When you lock, the video parks on that same frame, so
//    unlocking looks like the lock screen coming to life.
//
//  Build, Visual Studio (x64 Native Tools prompt):  cl /O2 /EHsc /std:c++17 LiteWall.cpp
//  Build, MinGW-w64 / MSYS2 (one line):
//    g++ -O2 -std=c++17 -municode -mwindows -static LiteWall.cpp -o LiteWall.exe -ld3d11 -ldxgi -lmfplat -lole32 -loleaut32 -ldwmapi -lwtsapi32 -lcomdlg32 -lshell32 -luuid
// =============================================================================
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <string.h>
#include <stdlib.h>
#include <objbase.h>
#include <propidl.h>
#include <oleauto.h>
#include <shellapi.h>
#include <commdlg.h>
#include <dwmapi.h>
#include <wtsapi32.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <mfapi.h>
#include <mfidl.h>
#include <wincodec.h>

#ifdef _MSC_VER
#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "mfplat.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "oleaut32.lib")
#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "wtsapi32.lib")
#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "advapi32.lib")
#pragma comment(linker, "/SUBSYSTEM:WINDOWS")
#endif

// ---------------------------------------------------------------------------
//  Interfaces declared here (exact vtable order from mfmediaengine.idl and the
//  WinRT metadata) so the file builds without newer SDK headers.
// ---------------------------------------------------------------------------
struct LwNormRect { float left, top, right, bottom; };      // MFVideoNormalizedRect
struct LwARGB { BYTE b, g, r, a; };                         // MFARGB

struct LwMediaEngine : IUnknown {
    virtual HRESULT STDMETHODCALLTYPE GetError(IUnknown**) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetErrorCode(int) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetSourceElements(IUnknown*) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetSource(BSTR) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetCurrentSource(BSTR*) = 0;
    virtual USHORT  STDMETHODCALLTYPE GetNetworkState() = 0;
    virtual int     STDMETHODCALLTYPE GetPreload() = 0;
    virtual HRESULT STDMETHODCALLTYPE SetPreload(int) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetBuffered(IUnknown**) = 0;
    virtual HRESULT STDMETHODCALLTYPE Load() = 0;
    virtual HRESULT STDMETHODCALLTYPE CanPlayType(BSTR, int*) = 0;
    virtual USHORT  STDMETHODCALLTYPE GetReadyState() = 0;
    virtual BOOL    STDMETHODCALLTYPE IsSeeking() = 0;
    virtual double  STDMETHODCALLTYPE CurrentTime() = 0;     // GetCurrentTime
    virtual HRESULT STDMETHODCALLTYPE SetCurrentTime(double) = 0;
    virtual double  STDMETHODCALLTYPE GetStartTime() = 0;
    virtual double  STDMETHODCALLTYPE GetDuration() = 0;
    virtual BOOL    STDMETHODCALLTYPE IsPaused() = 0;
    virtual double  STDMETHODCALLTYPE GetDefaultPlaybackRate() = 0;
    virtual HRESULT STDMETHODCALLTYPE SetDefaultPlaybackRate(double) = 0;
    virtual double  STDMETHODCALLTYPE GetPlaybackRate() = 0;
    virtual HRESULT STDMETHODCALLTYPE SetPlaybackRate(double) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetPlayed(IUnknown**) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetSeekable(IUnknown**) = 0;
    virtual BOOL    STDMETHODCALLTYPE IsEnded() = 0;
    virtual BOOL    STDMETHODCALLTYPE GetAutoPlay() = 0;
    virtual HRESULT STDMETHODCALLTYPE SetAutoPlay(BOOL) = 0;
    virtual BOOL    STDMETHODCALLTYPE GetLoop() = 0;
    virtual HRESULT STDMETHODCALLTYPE SetLoop(BOOL) = 0;
    virtual HRESULT STDMETHODCALLTYPE Play() = 0;
    virtual HRESULT STDMETHODCALLTYPE Pause() = 0;
    virtual BOOL    STDMETHODCALLTYPE GetMuted() = 0;
    virtual HRESULT STDMETHODCALLTYPE SetMuted(BOOL) = 0;
    virtual double  STDMETHODCALLTYPE GetVolume() = 0;
    virtual HRESULT STDMETHODCALLTYPE SetVolume(double) = 0;
    virtual BOOL    STDMETHODCALLTYPE HasVideo() = 0;
    virtual BOOL    STDMETHODCALLTYPE HasAudio() = 0;
    virtual HRESULT STDMETHODCALLTYPE GetNativeVideoSize(DWORD*, DWORD*) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetVideoAspectRatio(DWORD*, DWORD*) = 0;
    virtual HRESULT STDMETHODCALLTYPE Shutdown() = 0;
    virtual HRESULT STDMETHODCALLTYPE TransferVideoFrame(IUnknown*, const LwNormRect*, const RECT*, const LwARGB*) = 0;
    virtual HRESULT STDMETHODCALLTYPE OnVideoStreamTick(LONGLONG*) = 0;
};
struct LwMediaEngineEx : LwMediaEngine {
    virtual HRESULT STDMETHODCALLTYPE SetSourceFromByteStream(IMFByteStream*, BSTR) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetStatistics(int, PROPVARIANT*) = 0;
    virtual HRESULT STDMETHODCALLTYPE UpdateVideoStream(const LwNormRect*, const RECT*, const LwARGB*) = 0;
    virtual double  STDMETHODCALLTYPE GetBalance() = 0;
    virtual HRESULT STDMETHODCALLTYPE SetBalance(double) = 0;
    virtual BOOL    STDMETHODCALLTYPE IsPlaybackRateSupported(double) = 0;
    virtual HRESULT STDMETHODCALLTYPE FrameStep(BOOL) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetResourceCharacteristics(DWORD*) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetPresentationAttribute(REFGUID, PROPVARIANT*) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetNumberOfStreams(DWORD*) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetStreamAttribute(DWORD, REFGUID, PROPVARIANT*) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetStreamSelection(DWORD, BOOL*) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetStreamSelection(DWORD, BOOL) = 0;
    virtual HRESULT STDMETHODCALLTYPE ApplyStreamSelections() = 0;
    virtual HRESULT STDMETHODCALLTYPE IsProtected(BOOL*) = 0;
    virtual HRESULT STDMETHODCALLTYPE InsertVideoEffect(IUnknown*, BOOL) = 0;
    virtual HRESULT STDMETHODCALLTYPE InsertAudioEffect(IUnknown*, BOOL) = 0;
    virtual HRESULT STDMETHODCALLTYPE RemoveAllEffects() = 0;
    virtual HRESULT STDMETHODCALLTYPE SetTimelineMarkerTimer(double) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetTimelineMarkerTimer(double*) = 0;
    virtual HRESULT STDMETHODCALLTYPE CancelTimelineMarkerTimer() = 0;
    virtual BOOL    STDMETHODCALLTYPE IsStereo3D() = 0;
    virtual HRESULT STDMETHODCALLTYPE GetStereo3DFramePackingMode(int*) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetStereo3DFramePackingMode(int) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetStereo3DRenderMode(int*) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetStereo3DRenderMode(int) = 0;
    virtual HRESULT STDMETHODCALLTYPE EnableWindowlessSwapchainMode(BOOL) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetVideoSwapchainHandle(HANDLE*) = 0;
    virtual HRESULT STDMETHODCALLTYPE EnableHorizontalMirrorMode(BOOL) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetAudioStreamCategory(UINT32*) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetAudioStreamCategory(UINT32) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetAudioEndpointRole(UINT32*) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetAudioEndpointRole(UINT32) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetRealTimeMode(BOOL*) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetRealTimeMode(BOOL) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetCurrentTimeEx(double, int) = 0;
    virtual HRESULT STDMETHODCALLTYPE EnableTimeUpdateTimer(BOOL) = 0;
};
struct LwMediaEngineFactory : IUnknown {
    virtual HRESULT STDMETHODCALLTYPE CreateInstance(DWORD, IMFAttributes*, LwMediaEngine**) = 0;
    virtual HRESULT STDMETHODCALLTYPE CreateTimeRange(IUnknown**) = 0;
    virtual HRESULT STDMETHODCALLTYPE CreateError(IUnknown**) = 0;
};
struct LwMediaEngineNotify : IUnknown {
    virtual HRESULT STDMETHODCALLTYPE EventNotify(DWORD, DWORD_PTR, DWORD) = 0;
};
struct LwMultithread : IUnknown {                           // ID3D10Multithread
    virtual void STDMETHODCALLTYPE Enter() = 0;
    virtual void STDMETHODCALLTYPE Leave() = 0;
    virtual BOOL STDMETHODCALLTYPE SetMultithreadProtected(BOOL) = 0;
    virtual BOOL STDMETHODCALLTYPE GetMultithreadProtected() = 0;
};
// WinRT, used only by the short-lived lock-screen helper process
typedef struct LwHStr__* LwHSTRING;
struct LwInspectable : IUnknown {
    virtual HRESULT STDMETHODCALLTYPE GetIids(ULONG*, IID**) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetRuntimeClassName(LwHSTRING*) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetTrustLevel(int*) = 0;
};
struct LwAsyncInfo : LwInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_Id(UINT32*) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_Status(int*) = 0;  // 0 started, 1 completed, 2 canceled, 3 error
    virtual HRESULT STDMETHODCALLTYPE get_ErrorCode(HRESULT*) = 0;
    virtual HRESULT STDMETHODCALLTYPE Cancel() = 0;
    virtual HRESULT STDMETHODCALLTYPE Close() = 0;
};
struct LwAsyncFileOp : LwInspectable {                      // IAsyncOperation<StorageFile>
    virtual HRESULT STDMETHODCALLTYPE put_Completed(IUnknown*) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_Completed(IUnknown**) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetResults(IUnknown**) = 0;
};
struct LwAsyncAction : LwInspectable {
    virtual HRESULT STDMETHODCALLTYPE put_Completed(IUnknown*) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_Completed(IUnknown**) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetResults() = 0;
};
struct LwStorageFileStatics : LwInspectable {
    virtual HRESULT STDMETHODCALLTYPE GetFileFromPathAsync(LwHSTRING, LwAsyncFileOp**) = 0;
};
struct LwLockScreenStatics : LwInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_OriginalImageFile(IUnknown**) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetImageStream(IUnknown**) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetImageFileAsync(IUnknown*, LwAsyncAction**) = 0;
};

static const GUID kCLSID_MEFactory    = {0xb44392da,0x499b,0x446b,{0xa4,0xcb,0x00,0x5f,0xea,0xd0,0xe6,0xd5}};
static const IID  kIID_MEFactory      = {0x4d645ace,0x26aa,0x4688,{0x9b,0xe1,0xdf,0x35,0x16,0x99,0x0b,0x93}};
static const IID  kIID_MEEx           = {0x83015ead,0xb1e6,0x40d0,{0xa9,0x8a,0x37,0x14,0x5f,0xfe,0x1a,0xd1}};
static const IID  kIID_MENotify       = {0xfee7c112,0xe776,0x42b5,{0x9b,0xbf,0x00,0x48,0x52,0x4e,0x2b,0xd5}};
static const GUID kME_CALLBACK        = {0xc60381b8,0x83a4,0x41f8,{0xa3,0xd0,0xde,0x05,0x07,0x68,0x49,0xa9}};
static const GUID kME_DXGI_MANAGER    = {0x065702da,0x1094,0x486d,{0x86,0x17,0xee,0x7c,0xc4,0xee,0x46,0x48}};
static const GUID kME_OUTPUT_FORMAT   = {0x5066893c,0x8cf9,0x42bc,{0x8b,0x8a,0x47,0x22,0x12,0xe5,0x27,0x26}};
static const GUID kMT_MAJOR_TYPE      = {0x48eba18e,0xf8c9,0x4687,{0xbf,0x11,0x0a,0x74,0xc9,0xf9,0x6a,0x8f}};
static const GUID kMediaType_Audio    = {0x73647561,0x0000,0x0010,{0x80,0x00,0x00,0xaa,0x00,0x38,0x9b,0x71}};
static const IID  kIID_Multithread    = {0x9b7e4e00,0x342c,0x4106,{0xa1,0x9f,0x4f,0x27,0x04,0xf6,0x89,0xf0}};
static const GUID kPWR_DISPLAY        = {0x6fe69556,0x704a,0x47a0,{0x8f,0x24,0xc2,0x8d,0x93,0x6f,0xda,0x47}};
static const GUID kPWR_ACDC           = {0x5d3e9a59,0xe9d5,0x4b00,{0xa6,0xbd,0xff,0x34,0xff,0x51,0x65,0x48}};
static const GUID kPWR_SAVER          = {0xe00958c0,0xc213,0x4ace,{0xac,0x77,0xfe,0xcc,0xed,0x2e,0xee,0xa5}};
static const GUID kPWR_ENERGY_SAVER   = {0x550e8400,0xe29b,0x41d4,{0xa7,0x16,0x44,0x66,0x55,0x44,0x00,0x00}};
static const GUID kCLSID_WIC          = {0xcacaf262,0x9370,0x4615,{0xa1,0x3b,0x9f,0x55,0x39,0xda,0x4c,0x0a}};
static const GUID kWIC_Jpeg           = {0x19e4a5aa,0x5662,0x4fc5,{0xa0,0xc0,0x17,0x58,0x02,0x8e,0x10,0x57}};
static const GUID kWIC_24bppBGR       = {0x6fddc324,0x4e03,0x4bfe,{0xb1,0x85,0x3d,0x77,0x76,0x8d,0xc9,0x0c}};
static const IID  kIID_FileStatics    = {0x5984c710,0xdaf2,0x43c8,{0x8b,0xb4,0xa4,0xd3,0xea,0xcf,0xd0,0x3f}};
static const IID  kIID_LockStatics    = {0x3ee9d3ad,0xb607,0x40ae,{0xb4,0x26,0x76,0x31,0xd9,0x82,0x12,0x69}};
static const IID  kIID_AsyncInfo      = {0x00000036,0x0000,0x0000,{0xc0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}};

// ---------------------------------------------------------------------------
//  State
// ---------------------------------------------------------------------------
enum { WM_APP_TRAY = WM_APP + 1, WM_APP_MEDIA, WM_APP_FRAME, WM_APP_REATTACH, WM_APP_SETVIDEO };
enum { TID_POLL = 1, TID_SOON, TID_UNLOAD, TID_RETRY, TID_DISPLAY, TID_TRIM, TID_SYNC };
enum { ID_CHOOSE = 100, ID_PAUSE, ID_FILL, ID_FIT, ID_STRETCH, ID_PCOVER, ID_PBATT, ID_ECO,
       ID_AUTOSTART, ID_SHELLMENU, ID_MATCHLOCK, ID_USEFRAME, ID_EXIT, ID_RECENT = 200 };
enum { P_USER = 1, P_COVERED = 2, P_POWER = 4, P_LOCKED = 8, P_DISPLAY = 16 };   // pause reasons
enum { FIT_FILL, FIT_FIT, FIT_STRETCH };
enum { ME_ERROR = 5, ME_LOADEDMETADATA = 10, ME_LOADEDDATA = 11, ME_SEEKED = 17, ME_ENDED = 19,
       ME_FORMATCHANGE = 1000, ME_FIRSTFRAMEREADY = 1009, ME_RESOURCELOST = 1012 };
static const DWORD CMD_PLAY = 0x4C57;
static const wchar_t kMainClass[] = L"LiteWall.Main", kHostClass[] = L"LiteWall.Host", kOutClass[] = L"LiteWall.Out";
static const wchar_t kRunKey[]  = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
static const wchar_t kVerbKey[] = L"Software\\Classes\\SystemFileAssociations\\video\\shell\\LiteWall";
static const LwARGB kBlack = { 0, 0, 0, 255 };

struct Output { HWND wnd; RECT mon, work; IDXGISwapChain1* sc; LwNormRect src; UINT sw, sh; bool covered; };

static HINSTANCE g_inst;
static HWND g_main, g_host, g_parent, g_wall, g_defview;    // our windows + Explorer's desktop windows
static bool g_raised, g_hostShown, g_killingHost, g_attachWarned;
static POINT g_origin;                                      // virtual-screen top-left (host's 0,0)
static Output g_out[8]; static int g_nOut;
static UINT g_msgTaskbarCreated;
static wchar_t g_exe[MAX_PATH], g_dir[MAX_PATH], g_ini[MAX_PATH], g_video[MAX_PATH], g_pending[MAX_PATH];
static int  g_fit = FIT_FILL, g_anchorMs = -1;              // anchor = lock-screen frame time
static bool g_pauseCovered = true, g_pauseBattery = true, g_eco = true, g_matchLock = true, g_firstRun;

static ID3D11Device* g_dev; static ID3D11DeviceContext* g_ctx;
static IDXGIFactory2* g_factory; static IMFDXGIDeviceManager* g_mgr;
static LwMediaEngine* g_eng; static LwMediaEngineEx* g_engEx;
static WORD g_gen; static volatile LONG g_lastErr;
static bool g_meta, g_frameReady, g_captureOnFirstFrame; static UINT g_vw, g_vh; static double g_resumeAt;

static DWORD g_reasons; static bool g_onBattery, g_saver, g_energySaver;
static HANDLE g_evRun, g_evQuit, g_vbThread, g_syncProc;
static volatile LONG g_framePending, g_vbRefresh = 1;
static HPOWERNOTIFY g_pwr[4]; static HWINEVENTHOOK g_hooks[4];
static NOTIFYICONDATAW g_nid; static HICON g_icon; static const wchar_t* g_lastTip;
static DWORD g_last052C, g_lastReset; static int g_resets;

template <class T> static void SafeRelease(T*& p) { if (p) { p->Release(); p = nullptr; } }
static double Min(double a, double b) { return a < b ? a : b; }
static UINT   Rnd(double v) { return v < 2 ? 2u : (UINT)(v + 0.5); }
static const wchar_t* FileName(const wchar_t* p) { const wchar_t* s = p; for (; *p; ++p) if (*p == L'\\' || *p == L'/') s = p + 1; return s; }

// ---------------------------------------------------------------------------
//  Settings (UTF-16 INI in %LOCALAPPDATA%\LiteWall)
// ---------------------------------------------------------------------------
static int  IniInt(const wchar_t* k, int d) { return (int)GetPrivateProfileIntW(L"LiteWall", k, d, g_ini); }
static void IniSetInt(const wchar_t* k, int v) { wchar_t b[16]; wsprintfW(b, L"%d", v); WritePrivateProfileStringW(L"LiteWall", k, b, g_ini); }
static void IniStr(const wchar_t* k, wchar_t* out, DWORD n) { GetPrivateProfileStringW(L"LiteWall", k, L"", out, n, g_ini); }
static void IniSetStr(const wchar_t* k, const wchar_t* v) { WritePrivateProfileStringW(L"LiteWall", k, v, g_ini); }

static void InitPaths() {
    GetModuleFileNameW(nullptr, g_exe, MAX_PATH);
    DWORD n = GetEnvironmentVariableW(L"LOCALAPPDATA", g_dir, MAX_PATH - 16);
    if (!n || n >= MAX_PATH - 16) { lstrcpynW(g_dir, g_exe, MAX_PATH); *(wchar_t*)FileName(g_dir) = 0; }
    lstrcatW(g_dir, L"\\LiteWall");
    CreateDirectoryW(g_dir, nullptr);
    wsprintfW(g_ini, L"%s\\LiteWall.ini", g_dir);
    HANDLE f = CreateFileW(g_ini, GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f != INVALID_HANDLE_VALUE) {                         // new file: BOM makes Windows write it as Unicode
        WORD bom = 0xFEFF; DWORD wr; WriteFile(f, &bom, 2, &wr, nullptr); CloseHandle(f); g_firstRun = true;
    }
}
static void LoadSettings() {
    g_fit = IniInt(L"Fit", FIT_FILL); if (g_fit < 0 || g_fit > 2) g_fit = FIT_FILL;
    g_pauseCovered = IniInt(L"PauseCovered", 1) != 0;
    g_pauseBattery = IniInt(L"PauseBattery", 1) != 0;
    g_eco          = IniInt(L"Efficiency", 1) != 0;
    g_matchLock    = IniInt(L"MatchLockScreen", 1) != 0;
    IniStr(L"Video", g_video, MAX_PATH);
    wchar_t forVid[MAX_PATH]; IniStr(L"AnchorFor", forVid, MAX_PATH);
    g_anchorMs = (g_video[0] && !lstrcmpiW(forVid, g_video)) ? IniInt(L"AnchorMs", -1) : -1;
}
static void AddRecent(const wchar_t* p) {
    wchar_t list[8][MAX_PATH], key[16]; int n = 0;
    lstrcpynW(list[n++], p, MAX_PATH);
    for (int i = 0; i < 8 && n < 8; ++i) {
        wsprintfW(key, L"Recent%d", i); IniStr(key, list[n], MAX_PATH);
        if (list[n][0] && lstrcmpiW(list[n], p)) ++n;
    }
    for (int i = 0; i < 8; ++i) { wsprintfW(key, L"Recent%d", i); IniSetStr(key, i < n ? list[i] : nullptr); }
}

// ---------------------------------------------------------------------------
//  Registry toggles: autostart and Explorer's right-click verb
// ---------------------------------------------------------------------------
static bool KeyHasValue(const wchar_t* key, const wchar_t* val) {
    HKEY k; if (RegOpenKeyExW(HKEY_CURRENT_USER, key, 0, KEY_QUERY_VALUE, &k)) return false;
    bool ok = RegQueryValueExW(k, val, nullptr, nullptr, nullptr, nullptr) == ERROR_SUCCESS; RegCloseKey(k); return ok;
}
static void SetRegStr(const wchar_t* key, const wchar_t* name, const wchar_t* val) {
    HKEY k; if (RegCreateKeyExW(HKEY_CURRENT_USER, key, 0, nullptr, 0, KEY_SET_VALUE, nullptr, &k, nullptr)) return;
    RegSetValueExW(k, name, 0, REG_SZ, (const BYTE*)val, (DWORD)(lstrlenW(val) + 1) * sizeof(wchar_t)); RegCloseKey(k);
}
static bool AutostartOn() { return KeyHasValue(kRunKey, L"LiteWall"); }
static void SetAutostart(bool on) {
    if (on) { wchar_t c[MAX_PATH + 4]; wsprintfW(c, L"\"%s\"", g_exe); SetRegStr(kRunKey, L"LiteWall", c); return; }
    HKEY k; if (!RegOpenKeyExW(HKEY_CURRENT_USER, kRunKey, 0, KEY_SET_VALUE, &k)) { RegDeleteValueW(k, L"LiteWall"); RegCloseKey(k); }
}
static bool ShellMenuOn() { return KeyHasValue(kVerbKey, nullptr); }
static void SetShellMenu(bool on) {
    if (!on) { RegDeleteTreeW(HKEY_CURRENT_USER, kVerbKey); return; }
    wchar_t v[MAX_PATH + 16], sub[160];
    SetRegStr(kVerbKey, nullptr, L"Set as video wallpaper");
    wsprintfW(v, L"\"%s\",0", g_exe); SetRegStr(kVerbKey, L"Icon", v);
    wsprintfW(sub, L"%s\\command", kVerbKey); wsprintfW(v, L"\"%s\" \"%%1\"", g_exe); SetRegStr(sub, nullptr, v);
}

// ---------------------------------------------------------------------------
//  Tray icon (drawn at runtime, so no resource file is needed)
// ---------------------------------------------------------------------------
static float Edge(float ax, float ay, float bx, float by, float px, float py) { return (bx - ax) * (py - ay) - (by - ay) * (px - ax); }
static HICON MakeIcon(int s) {
    s = s < 16 ? 16 : (s > 64 ? 64 : s);
    BITMAPV5HEADER bi = {}; bi.bV5Size = sizeof bi; bi.bV5Width = s; bi.bV5Height = -s; bi.bV5Planes = 1;
    bi.bV5BitCount = 32; bi.bV5Compression = BI_BITFIELDS;
    bi.bV5RedMask = 0x00FF0000; bi.bV5GreenMask = 0x0000FF00; bi.bV5BlueMask = 0x000000FF; bi.bV5AlphaMask = 0xFF000000;
    void* bits = nullptr; HDC dc = GetDC(nullptr);
    HBITMAP color = CreateDIBSection(dc, (BITMAPINFO*)&bi, DIB_RGB_COLORS, &bits, nullptr, 0); ReleaseDC(nullptr, dc);
    if (!color) return LoadIconW(nullptr, IDI_APPLICATION);
    DWORD* px = (DWORD*)bits; const int SS = 4; float r = s * 0.24f, m = 0.5f;
    float ax = s * 0.39f, ay = s * 0.29f, by = s * 0.71f, cx = s * 0.75f, cy = s * 0.5f;
    for (int y = 0; y < s; ++y) for (int x = 0; x < s; ++x) {
        int box = 0, tri = 0;
        for (int j = 0; j < SS; ++j) for (int i = 0; i < SS; ++i) {
            float fx = x + (i + 0.5f) / SS, fy = y + (j + 0.5f) / SS;
            if (fx < m || fy < m || fx > s - m || fy > s - m) continue;
            float qx = fx < m + r ? m + r : (fx > s - m - r ? s - m - r : fx);
            float qy = fy < m + r ? m + r : (fy > s - m - r ? s - m - r : fy);
            if ((fx - qx) * (fx - qx) + (fy - qy) * (fy - qy) > r * r) continue;
            ++box;
            float e1 = Edge(ax, ay, ax, by, fx, fy), e2 = Edge(ax, by, cx, cy, fx, fy), e3 = Edge(cx, cy, ax, ay, fx, fy);
            if ((e1 >= 0 && e2 >= 0 && e3 >= 0) || (e1 <= 0 && e2 <= 0 && e3 <= 0)) ++tri;
        }
        if (!box) { px[y * s + x] = 0; continue; }
        float t = (float)y / s;                                     // teal -> indigo gradient
        int br = (int)(0x14 + (0x63 - 0x14) * t), bg = (int)(0xB8 + (0x66 - 0xB8) * t), bb = (int)(0xA6 + (0xF1 - 0xA6) * t);
        int R = (tri * 255 + (box - tri) * br) / box, G = (tri * 255 + (box - tri) * bg) / box, B = (tri * 255 + (box - tri) * bb) / box;
        px[y * s + x] = ((DWORD)(box * 255 / (SS * SS)) << 24) | (R << 16) | (G << 8) | B;
    }
    BYTE zeros[64 * 8] = {};
    HBITMAP mask = CreateBitmap(s, s, 1, 1, zeros);
    ICONINFO ii = { TRUE, 0, 0, mask, color };
    HICON ic = CreateIconIndirect(&ii);
    DeleteObject(mask); DeleteObject(color);
    return ic ? ic : LoadIconW(nullptr, IDI_APPLICATION);
}
static void TrayAdd() {
    ZeroMemory(&g_nid, sizeof g_nid);
    g_nid.cbSize = sizeof g_nid; g_nid.hWnd = g_main; g_nid.uID = 1; g_nid.hIcon = g_icon;
    g_nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP | NIF_SHOWTIP; g_nid.uCallbackMessage = WM_APP_TRAY;
    lstrcpynW(g_nid.szTip, L"LiteWall", ARRAYSIZE(g_nid.szTip));
    Shell_NotifyIconW(NIM_ADD, &g_nid);
    g_nid.uVersion = NOTIFYICON_VERSION_4; Shell_NotifyIconW(NIM_SETVERSION, &g_nid);
    g_lastTip = nullptr;
}
static void Balloon(const wchar_t* title, const wchar_t* msg) {
    g_nid.uFlags = NIF_INFO; g_nid.dwInfoFlags = NIIF_INFO | NIIF_NOSOUND;
    lstrcpynW(g_nid.szInfoTitle, title, ARRAYSIZE(g_nid.szInfoTitle)); lstrcpynW(g_nid.szInfo, msg, ARRAYSIZE(g_nid.szInfo));
    Shell_NotifyIconW(NIM_MODIFY, &g_nid);
}
static const wchar_t* StatusText() {
    if (!g_video[0])            return L"No video chosen";
    if (g_reasons & P_USER)     return L"Paused";
    if (g_reasons & P_LOCKED)   return L"Paused while locked";
    if (g_reasons & P_DISPLAY)  return L"Paused, screen is off";
    if (g_reasons & P_POWER)    return L"Paused to save battery";
    if (g_reasons & P_COVERED)  return L"Paused, desktop is hidden";
    return L"Playing";
}
static void UpdateTip() {
    const wchar_t* st = StatusText(); if (st == g_lastTip) return; g_lastTip = st;
    wchar_t t[128]; wsprintfW(t, L"LiteWall: %s", st);
    g_nid.uFlags = NIF_TIP | NIF_SHOWTIP; lstrcpynW(g_nid.szTip, t, ARRAYSIZE(g_nid.szTip));
    Shell_NotifyIconW(NIM_MODIFY, &g_nid);
}

// ---------------------------------------------------------------------------
//  Low-power process settings
// ---------------------------------------------------------------------------
static void ApplyEco() {
    SetPriorityClass(GetCurrentProcess(), g_eco ? BELOW_NORMAL_PRIORITY_CLASS : NORMAL_PRIORITY_CLASS);
    typedef BOOL (WINAPI* SPI)(HANDLE, int, LPVOID, DWORD);
    SPI spi = (SPI)(void*)GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "SetProcessInformation");
    if (!spi) return;
    struct { ULONG Version, ControlMask, StateMask; } thr = { 1, 1, g_eco ? 1u : 0u };   // EcoQoS = "Efficiency mode"
    spi(GetCurrentProcess(), 4 /*ProcessPowerThrottling*/, &thr, sizeof thr);
    ULONG memPrio = g_eco ? 2u /*low*/ : 5u /*normal*/;                                  // our pages get trimmed first
    spi(GetCurrentProcess(), 0 /*ProcessMemoryPriority*/, &memPrio, sizeof memPrio);
}
static void TrimMemory() { SetProcessWorkingSetSize(GetCurrentProcess(), (SIZE_T)-1, (SIZE_T)-1); }

// ---------------------------------------------------------------------------
//  Attaching behind the desktop icons
//    Classic (Win10, Win11 <= 23H2): icons live in a top-level WorkerW; the
//      wallpaper WorkerW is the next top-level window below it. We go inside it.
//    Raised desktop (Win11 24H2+): Progman holds both the icons (SHELLDLL_DefView)
//      and the wallpaper WorkerW. We become an opaque layered child of Progman
//      wedged between them: [icons, LiteWall, system wallpaper].
// ---------------------------------------------------------------------------
static bool BigEnough(HWND w) {
    RECT r; if (!GetWindowRect(w, &r)) return false;
    return (LONGLONG)(r.right - r.left) * (r.bottom - r.top) >= (LONGLONG)GetSystemMetrics(SM_CXSCREEN) * GetSystemMetrics(SM_CYSCREEN) / 2;
}
static HWND BigWorkerWChild(HWND progman) {
    for (HWND w = FindWindowExW(progman, nullptr, L"WorkerW", nullptr); w; w = FindWindowExW(progman, w, L"WorkerW", nullptr))
        if (BigEnough(w)) return w;                         // skips Explorer's tiny helper WorkerWs
    return nullptr;
}
static BOOL CALLBACK FindIconHost(HWND h, LPARAM p) {
    if (FindWindowExW(h, nullptr, L"SHELLDLL_DefView", nullptr)) { *(HWND*)p = h; return FALSE; }
    return TRUE;
}
static bool FindDesktopLayer(HWND progman) {
    HWND dv = FindWindowExW(progman, nullptr, L"SHELLDLL_DefView", nullptr);
    bool noRedir = (GetWindowLongPtrW(progman, GWL_EXSTYLE) & WS_EX_NOREDIRECTIONBITMAP) != 0;
    if (dv) {
        if (HWND ww = BigWorkerWChild(progman)) { g_raised = true; g_parent = progman; g_defview = dv; g_wall = ww; return true; }
    }
    if (noRedir) return false;                               // raised layout, wallpaper layer not split off yet
    HWND icons = nullptr; EnumWindows(FindIconHost, (LPARAM)&icons);
    if (icons && icons != progman) {
        HWND ww = FindWindowExW(nullptr, icons, L"WorkerW", nullptr);
        if (ww && BigEnough(ww)) { g_raised = false; g_parent = ww; g_defview = nullptr; g_wall = ww; return true; }
    }
    return false;
}
static void Send052C(HWND progman, WPARAM w, LPARAM l) {     // undocumented: "split the wallpaper into its own layer"
    DWORD_PTR r; SendMessageTimeoutW(progman, 0x052C, w, l, SMTO_NORMAL, 1000, &r); g_last052C = GetTickCount();
}
static bool AttachHost() {
    HWND progman = FindWindowW(L"Progman", nullptr);
    if (!progman) return false;
    if (!FindDesktopLayer(progman)) {
        Send052C(progman, 0xD, 0x1);
        if (!FindDesktopLayer(progman)) { Send052C(progman, 0, 0); if (!FindDesktopLayer(progman)) return false; }
    }
    // Created as a hidden popup first: the raised desktop only composites a child that is
    // already layered + opaque before it is re-parented.
    DWORD ex = WS_EX_NOPARENTNOTIFY | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW | (g_raised ? WS_EX_LAYERED : 0);
    g_host = CreateWindowExW(ex, kHostClass, L"", WS_POPUP | WS_DISABLED, 0, 0, 1, 1, nullptr, nullptr, g_inst, nullptr);
    if (!g_host) return false;
    if (g_raised) SetLayeredWindowAttributes(g_host, 0, 255, LWA_ALPHA);
    SetWindowLongPtrW(g_host, GWL_STYLE, WS_CHILD | WS_CLIPCHILDREN | WS_CLIPSIBLINGS | WS_DISABLED);
    SetParent(g_host, g_parent);
    g_origin.x = GetSystemMetrics(SM_XVIRTUALSCREEN); g_origin.y = GetSystemMetrics(SM_YVIRTUALSCREEN);
    POINT p = g_origin; ScreenToClient(g_parent, &p);
    SetWindowPos(g_host, g_raised ? g_defview : HWND_TOP, p.x, p.y,
                 GetSystemMetrics(SM_CXVIRTUALSCREEN), GetSystemMetrics(SM_CYVIRTUALSCREEN), SWP_NOACTIVATE | SWP_FRAMECHANGED);
    g_hostShown = false;                                     // shown once the first video frame is ready
    g_nOut = 0;
    struct MonEnum { static BOOL CALLBACK Mon(HMONITOR hm, HDC, LPRECT, LPARAM) {
        if (g_nOut >= 8) return FALSE;
        MONITORINFO mi = { sizeof mi };
        if (GetMonitorInfoW(hm, &mi)) { Output& o = g_out[g_nOut++]; ZeroMemory(&o, sizeof o); o.mon = mi.rcMonitor; o.work = mi.rcWork; }
        return TRUE; } };
    EnumDisplayMonitors(nullptr, nullptr, MonEnum::Mon, 0);
    for (int i = 0; i < g_nOut; ++i) {
        Output& o = g_out[i];
        o.wnd = CreateWindowExW(WS_EX_NOPARENTNOTIFY | WS_EX_NOACTIVATE, kOutClass, L"", WS_CHILD | WS_VISIBLE | WS_DISABLED,
                                o.mon.left - g_origin.x, o.mon.top - g_origin.y,
                                o.mon.right - o.mon.left, o.mon.bottom - o.mon.top, g_host, nullptr, g_inst, nullptr);
    }
    if (g_raised) SetWindowPos(g_host, g_defview, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    return true;
}
static void DetachHost() {
    for (int i = 0; i < g_nOut; ++i) SafeRelease(g_out[i].sc);   // swap chains go before their windows
    if (g_host && IsWindow(g_host)) { g_killingHost = true; DestroyWindow(g_host); g_killingHost = false; }
    g_host = nullptr; g_nOut = 0; g_hostShown = false;
}

// ---------------------------------------------------------------------------
//  GPU + Media Foundation
// ---------------------------------------------------------------------------
static void ReleaseDevice() { SafeRelease(g_mgr); SafeRelease(g_factory); SafeRelease(g_ctx); SafeRelease(g_dev); }
static bool EnsureDevice() {
    if (g_dev) return true;
    D3D_FEATURE_LEVEL fl[] = { D3D_FEATURE_LEVEL_11_1, D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_1, D3D_FEATURE_LEVEL_10_0, D3D_FEATURE_LEVEL_9_3 };
    UINT flags = D3D11_CREATE_DEVICE_BGRA_SUPPORT | D3D11_CREATE_DEVICE_VIDEO_SUPPORT;   // video = hardware decode
    HRESULT hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, flags, fl, 5, D3D11_SDK_VERSION, &g_dev, nullptr, &g_ctx);
    if (hr == E_INVALIDARG) hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, flags, fl + 1, 4, D3D11_SDK_VERSION, &g_dev, nullptr, &g_ctx);
    if (FAILED(hr)) hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT, fl + 1, 4, D3D11_SDK_VERSION, &g_dev, nullptr, &g_ctx);
    if (FAILED(hr)) return false;
    LwMultithread* mt = nullptr;                             // the decoder shares this device from its own threads
    if (SUCCEEDED(g_dev->QueryInterface(kIID_Multithread, (void**)&mt))) { mt->SetMultithreadProtected(TRUE); mt->Release(); }
    IDXGIDevice1* dd = nullptr; IDXGIAdapter* ad = nullptr;
    if (SUCCEEDED(g_dev->QueryInterface(__uuidof(IDXGIDevice1), (void**)&dd))) {
        dd->SetMaximumFrameLatency(1);
        if (SUCCEEDED(dd->GetAdapter(&ad))) { ad->GetParent(__uuidof(IDXGIFactory2), (void**)&g_factory); ad->Release(); }
        dd->Release();
    }
    UINT token = 0;
    if (!g_factory || FAILED(MFCreateDXGIDeviceManager(&token, &g_mgr)) || FAILED(g_mgr->ResetDevice(g_dev, token))) { ReleaseDevice(); return false; }
    return true;
}

struct EngineNotify final : LwMediaEngineNotify {              // called on Media Foundation threads
    LONG ref = 1; WORD gen;
    explicit EngineNotify(WORD g) : gen(g) {}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppv) override {
        if (IsEqualIID(riid, __uuidof(IUnknown)) || IsEqualIID(riid, kIID_MENotify)) { *ppv = this; AddRef(); return S_OK; }
        *ppv = nullptr; return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return (ULONG)InterlockedIncrement(&ref); }
    ULONG STDMETHODCALLTYPE Release() override { LONG r = InterlockedDecrement(&ref); if (!r) delete this; return (ULONG)r; }
    HRESULT STDMETHODCALLTYPE EventNotify(DWORD ev, DWORD_PTR p1, DWORD p2) override {
        switch (ev) {                                        // only events we use cross into the UI thread
        case ME_ERROR: InterlockedExchange(&g_lastErr, (LONG)p2); [[fallthrough]];
        case ME_LOADEDMETADATA: case ME_LOADEDDATA: case ME_SEEKED: case ME_ENDED:
        case ME_FORMATCHANGE: case ME_FIRSTFRAMEREADY: case ME_RESOURCELOST:
            PostMessageW(g_main, WM_APP_MEDIA, MAKEWPARAM(ev, gen), (LPARAM)p1);
        }
        return S_OK;
    }
};

static void UnloadEngine() {
    ResetEvent(g_evRun);
    if (g_eng) g_eng->Shutdown();
    SafeRelease(g_engEx); SafeRelease(g_eng);
    g_meta = g_frameReady = false;
}
static void ShowError(HRESULT hr, UINT code) {
    wchar_t m[200];
    if (hr == REGDB_E_CLASSNOTREG)                           // Windows "N" editions ship without Media Foundation
        wsprintfW(m, L"Windows' media components are missing. Install the Media Feature Pack, then try again.");
    else if (code == 4 || hr == (HRESULT)0xC00D36C4 || hr == (HRESULT)0xC00D5212)   // not supported / codec missing
        wsprintfW(m, L"Windows can't decode %s. An MP4 with H.264 video always works (0x%08X).", FileName(g_video), (UINT)hr);
    else wsprintfW(m, L"Couldn't play %s (error 0x%08X).", FileName(g_video), (UINT)hr);
    Balloon(L"LiteWall", m);
}
static bool LoadEngine(double startAt) {
    if (g_eng) return true;
    if (!g_video[0]) return false;
    if (!EnsureDevice()) { Balloon(L"LiteWall", L"Couldn't start the GPU video decoder. Is the graphics driver installed?"); return false; }
    LwMediaEngineFactory* f = nullptr; IMFAttributes* a = nullptr; IMFByteStream* bs = nullptr;
    EngineNotify* n = new EngineNotify(++g_gen);
    HRESULT hr = CoCreateInstance(kCLSID_MEFactory, nullptr, CLSCTX_INPROC_SERVER, kIID_MEFactory, (void**)&f);
    if (SUCCEEDED(hr)) hr = MFCreateAttributes(&a, 3);
    if (SUCCEEDED(hr)) {
        a->SetUnknown(kME_CALLBACK, n);
        a->SetUnknown(kME_DXGI_MANAGER, g_mgr);              // frame-server mode on our D3D device
        a->SetUINT32(kME_OUTPUT_FORMAT, DXGI_FORMAT_B8G8R8A8_UNORM);
        hr = f->CreateInstance(0, a, &g_eng);
    }
    if (SUCCEEDED(hr)) hr = g_eng->QueryInterface(kIID_MEEx, (void**)&g_engEx);
    if (SUCCEEDED(hr)) {
        g_engEx->EnableTimeUpdateTimer(FALSE);               // no 4x/second progress timer
        g_eng->SetMuted(TRUE); g_eng->SetLoop(TRUE); g_eng->SetAutoPlay(FALSE); g_eng->SetPreload(4);
        hr = MFCreateFile(MF_ACCESSMODE_READ, MF_OPENMODE_FAIL_IF_NOT_EXIST, MF_FILEFLAGS_NONE, g_video, &bs);
    }
    if (SUCCEEDED(hr)) { BSTR url = SysAllocString(g_video); hr = g_engEx->SetSourceFromByteStream(bs, url); SysFreeString(url); }
    SafeRelease(bs); SafeRelease(a); SafeRelease(f); n->Release();
    if (FAILED(hr)) { UnloadEngine(); ShowError(hr, 0); return false; }
    g_meta = g_frameReady = false; g_resumeAt = startAt;
    return true;
}

// Swap chain size = the video pixels actually shown (never upscaled; DWM stretches it
// to the monitor for free). Fill crops on even pixel boundaries so the GPU's video
// processor never adds a 1 px letterbox line.
static UINT EvenCut(UINT full, double keep) { double c = full - keep; if (c <= 0) return 0; UINT k = (UINT)(c / 4.0 + 0.5) * 4; return k + 2 > full ? 0 : k; }
static float Norm(UINT px, UINT full) { return px >= full ? 1.0f : (float)((px + 0.25) / full); }
static void KeepAspect(double w, double h, double s, UINT* ow, UINT* oh) {
    if (w >= h) { *oh = Rnd(h * s); *ow = Rnd(*oh * w / h); } else { *ow = Rnd(w * s); *oh = Rnd(*ow * h / w); }
}
static void LayoutOutput(Output& o) {
    double mw = o.mon.right - o.mon.left, mh = o.mon.bottom - o.mon.top, vw = g_vw, vh = g_vh;
    UINT cx = 0, cy = 0, cw = g_vw, ch = g_vh;
    if (g_fit == FIT_FILL) {
        if (vw / vh > mw / mh) { UINT c = EvenCut(g_vw, vh * mw / mh); cx = c / 2; cw = g_vw - c; }
        else                   { UINT c = EvenCut(g_vh, vw * mh / mw); cy = c / 2; ch = g_vh - c; }
        KeepAspect(cw, ch, Min(1.0, Min(mw / cw, mh / ch)), &o.sw, &o.sh);
    } else if (g_fit == FIT_FIT) {                           // monitor-shaped target; the engine letterboxes in black
        double k = Min(mw / vw, mh / vh);
        KeepAspect(mw, mh, k > 1 ? 1 / k : 1.0, &o.sw, &o.sh);
    } else {                                                 // stretch: video-shaped target, DWM stretches it
        KeepAspect(vw, vh, Min(1.0, Min(mw / vw, mh / vh)), &o.sw, &o.sh);
    }
    o.src.left = Norm(cx, g_vw); o.src.top = Norm(cy, g_vh);
    o.src.right = Norm(cx + cw, g_vw); o.src.bottom = Norm(cy + ch, g_vh);
}
static void EnsureSwapChain(Output& o) {
    if (!o.wnd || !g_factory) return;
    if (o.sc) {
        DXGI_SWAP_CHAIN_DESC1 d; o.sc->GetDesc1(&d);
        if (d.Width == o.sw && d.Height == o.sh) return;
        if (SUCCEEDED(o.sc->ResizeBuffers(0, o.sw, o.sh, DXGI_FORMAT_UNKNOWN, 0))) return;
        SafeRelease(o.sc);
    }
    DXGI_SWAP_CHAIN_DESC1 d = {};
    d.Width = o.sw; d.Height = o.sh; d.Format = DXGI_FORMAT_B8G8R8A8_UNORM; d.SampleDesc.Count = 1;
    d.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT; d.BufferCount = 2; d.Scaling = DXGI_SCALING_STRETCH;
    d.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD; d.AlphaMode = DXGI_ALPHA_MODE_IGNORE;
    HRESULT hr = g_factory->CreateSwapChainForHwnd(g_dev, o.wnd, &d, nullptr, nullptr, &o.sc);
    if (FAILED(hr)) { d.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL; hr = g_factory->CreateSwapChainForHwnd(g_dev, o.wnd, &d, nullptr, nullptr, &o.sc); }
    if (FAILED(hr)) { d.SwapEffect = DXGI_SWAP_EFFECT_DISCARD; d.BufferCount = 1; hr = g_factory->CreateSwapChainForHwnd(g_dev, o.wnd, &d, nullptr, nullptr, &o.sc); }
    if (SUCCEEDED(hr)) g_factory->MakeWindowAssociation(o.wnd, DXGI_MWA_NO_ALT_ENTER | DXGI_MWA_NO_WINDOW_CHANGES);
}
static void RenderFrame(bool force) {
    if (!g_eng || !g_meta || !g_host) return;
    LONGLONG pts = 0;
    bool fresh = g_eng->OnVideoStreamTick(&pts) == S_OK;
    if (fresh) g_frameReady = true;
    if (!fresh && !(force && g_frameReady)) return;          // no new frame due: do nothing at all
    for (int i = 0; i < g_nOut; ++i) {
        Output& o = g_out[i];
        if (!o.sc || (o.covered && !force)) continue;        // skip monitors whose desktop is hidden
        ID3D11Texture2D* bb = nullptr;
        if (FAILED(o.sc->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&bb))) continue;
        RECT dst = { 0, 0, (LONG)o.sw, (LONG)o.sh };
        HRESULT hr = g_eng->TransferVideoFrame(bb, &o.src, &dst, &kBlack);   // GPU blit + colour convert
        bb->Release();
        if (FAILED(hr)) continue;
        if (!g_hostShown) { ShowWindow(g_host, SW_SHOWNA); g_hostShown = true; SetTimer(g_main, TID_TRIM, 8000, nullptr); }
        hr = o.sc->Present(0, 0);
        if (hr == DXGI_ERROR_DEVICE_REMOVED || hr == DXGI_ERROR_DEVICE_RESET) { PostMessageW(g_main, WM_APP_REATTACH, 1, 0); return; }
    }
}
static bool SyncLockScreen();
static void MaybeCapture() { if (g_captureOnFirstFrame && g_hostShown && SyncLockScreen()) g_captureOnFirstFrame = false; }
static void LayoutAll() {
    if (!g_eng || !g_meta || !g_vw || !g_vh || !g_dev) return;   // nothing decoded: leave the last frame alone
    for (int i = 0; i < g_nOut; ++i) { LayoutOutput(g_out[i]); EnsureSwapChain(g_out[i]); }
    RenderFrame(true);
    MaybeCapture();
}

// Paces frames to the display's vblank. Sleeps on an event (zero wake-ups) while paused.
static IDXGIOutput* PrimaryOutput() {
    IDXGIFactory1* f = nullptr; IDXGIOutput* found = nullptr;
    if (FAILED(CreateDXGIFactory1(__uuidof(IDXGIFactory1), (void**)&f))) return nullptr;
    HMONITOR prim = MonitorFromWindow(nullptr, MONITOR_DEFAULTTOPRIMARY);
    IDXGIAdapter1* a = nullptr;
    for (UINT i = 0; !found && f->EnumAdapters1(i, &a) != DXGI_ERROR_NOT_FOUND; ++i) {
        IDXGIOutput* o = nullptr;
        for (UINT j = 0; !found && a->EnumOutputs(j, &o) != DXGI_ERROR_NOT_FOUND; ++j) {
            DXGI_OUTPUT_DESC d; if (SUCCEEDED(o->GetDesc(&d)) && d.Monitor == prim) found = o; else o->Release();
        }
        a->Release();
    }
    f->Release();
    return found;
}
static DWORD WINAPI VBlankThread(void*) {
    IDXGIOutput* out = nullptr; HANDLE w[2] = { g_evQuit, g_evRun };
    LARGE_INTEGER fq, t0, t1; QueryPerformanceFrequency(&fq);
    for (;;) {
        if (WaitForMultipleObjects(2, w, FALSE, INFINITE) == WAIT_OBJECT_0) break;
        if (InterlockedExchange(&g_vbRefresh, 0)) { SafeRelease(out); out = PrimaryOutput(); }
        QueryPerformanceCounter(&t0);
        if (!out || FAILED(out->WaitForVBlank())) Sleep(15);
        QueryPerformanceCounter(&t1);
        if ((t1.QuadPart - t0.QuadPart) * 1000 < fq.QuadPart) Sleep(4);       // never spin
        if (InterlockedCompareExchange(&g_framePending, 1, 0) == 0) PostMessageW(g_main, WM_APP_FRAME, 0, 0);
    }
    SafeRelease(out);
    return 0;
}

// ---------------------------------------------------------------------------
//  Lock screen + Windows wallpaper matching
// ---------------------------------------------------------------------------
static bool SaveFrameBmp(const wchar_t* path) {            // current frame -> 32-bit BMP (encoded later, off-process)
    if (!g_eng || !g_meta || !g_vw || !g_dev) return false;
    D3D11_TEXTURE2D_DESC td = {}; td.Width = g_vw; td.Height = g_vh; td.MipLevels = 1; td.ArraySize = 1;
    td.Format = DXGI_FORMAT_B8G8R8A8_UNORM; td.SampleDesc.Count = 1; td.Usage = D3D11_USAGE_DEFAULT; td.BindFlags = D3D11_BIND_RENDER_TARGET;
    ID3D11Texture2D *rt = nullptr, *st = nullptr; bool ok = false;
    if (FAILED(g_dev->CreateTexture2D(&td, nullptr, &rt))) return false;
    td.Usage = D3D11_USAGE_STAGING; td.BindFlags = 0; td.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    LwNormRect full = { 0, 0, 1, 1 }; RECT dst = { 0, 0, (LONG)g_vw, (LONG)g_vh };
    if (SUCCEEDED(g_dev->CreateTexture2D(&td, nullptr, &st)) && SUCCEEDED(g_eng->TransferVideoFrame(rt, &full, &dst, &kBlack))) {
        g_ctx->CopyResource(st, rt);
        D3D11_MAPPED_SUBRESOURCE m;
        if (SUCCEEDED(g_ctx->Map(st, 0, D3D11_MAP_READ, 0, &m))) {
            HANDLE f = CreateFileW(path, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_TEMPORARY, nullptr);
            if (f != INVALID_HANDLE_VALUE) {
                DWORD row = g_vw * 4, img = row * g_vh, wr;
                BITMAPFILEHEADER fh = {}; BITMAPINFOHEADER ih = {};
                fh.bfType = 0x4D42; fh.bfOffBits = sizeof fh + sizeof ih; fh.bfSize = fh.bfOffBits + img;
                ih.biSize = sizeof ih; ih.biWidth = (LONG)g_vw; ih.biHeight = -(LONG)g_vh; ih.biPlanes = 1; ih.biBitCount = 32; ih.biCompression = BI_RGB;
                ok = WriteFile(f, &fh, sizeof fh, &wr, nullptr) && WriteFile(f, &ih, sizeof ih, &wr, nullptr);
                for (UINT y = 0; ok && y < g_vh; ++y) ok = WriteFile(f, (BYTE*)m.pData + (SIZE_T)y * m.RowPitch, row, &wr, nullptr) != 0;
                CloseHandle(f);
            }
            g_ctx->Unmap(st, 0);
        }
    }
    SafeRelease(st); SafeRelease(rt);
    return ok;
}
static HANDLE Spawn(const wchar_t* args, bool keep) {
    wchar_t cmd[1024]; wsprintfW(cmd, L"\"%s\" %s", g_exe, args);
    STARTUPINFOW si = { sizeof si }; PROCESS_INFORMATION pi = {};
    if (!CreateProcessW(g_exe, cmd, nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) return nullptr;
    CloseHandle(pi.hThread);
    if (!keep) { CloseHandle(pi.hProcess); return (HANDLE)1; }
    return pi.hProcess;
}
// The frame on screen right now becomes the "anchor": lock screen + wallpaper image, and the
// spot the video parks on whenever you lock the PC.
static bool SyncLockScreen() {
    if (!g_matchLock || g_syncProc || !g_eng || !g_meta || !g_frameReady) return false;
    wchar_t bmp[MAX_PATH], args[MAX_PATH + 32];
    wsprintfW(bmp, L"%s\\frame.bmp", g_dir);
    double t = g_eng->CurrentTime();
    if (!SaveFrameBmp(bmp)) return false;
    g_anchorMs = (int)(t * 1000 + 0.5); IniSetInt(L"AnchorMs", g_anchorMs); IniSetStr(L"AnchorFor", g_video);
    wsprintfW(args, L"--sync \"%s\" %d", bmp, g_fit);
    g_syncProc = Spawn(args, true);
    if (g_syncProc) SetTimer(g_main, TID_SYNC, 500, nullptr);
    return g_syncProc != nullptr;
}

// ---------------------------------------------------------------------------
//  Play / pause logic
// ---------------------------------------------------------------------------
static void UpdatePlayState() {
    bool want = g_video[0] && g_reasons == 0;
    if (want) {
        KillTimer(g_main, TID_UNLOAD);
        if (!g_eng && !LoadEngine(g_resumeAt)) { g_video[0] = 0; UpdateTip(); return; }
        if (g_meta) { g_eng->Play(); SetEvent(g_evRun); }   // otherwise Play() happens once metadata arrives
    } else {
        ResetEvent(g_evRun);
        if (g_eng) { if (g_meta) g_eng->Pause(); SetTimer(g_main, TID_UNLOAD, 30000, nullptr); }
    }
    UpdateTip();
}
static void SetReason(DWORD bit, bool on) {
    DWORD old = g_reasons;
    g_reasons = on ? (g_reasons | bit) : (g_reasons & ~bit);
    if (g_reasons == old) return;
    if (g_reasons & (P_LOCKED | P_DISPLAY)) KillTimer(g_main, TID_POLL); else SetTimer(g_main, TID_POLL, 1000, nullptr);
    UpdatePlayState();
}
static void UpdatePowerReason() { SetReason(P_POWER, g_pauseBattery && (g_onBattery || g_saver || g_energySaver)); }

static void OnMetadata() {
    DWORD w = 0, h = 0;
    if (FAILED(g_eng->GetNativeVideoSize(&w, &h)) || !w || !h) { Balloon(L"LiteWall", L"That file has no video track."); UnloadEngine(); return; }
    g_vw = w; g_vh = h; g_meta = true;
    DWORD n = 0; bool changed = false;                       // drop audio: nothing decoded, sound card stays idle, sleep still works
    if (SUCCEEDED(g_engEx->GetNumberOfStreams(&n))) for (DWORD i = 0; i < n; ++i) {
        PROPVARIANT pv; ZeroMemory(&pv, sizeof pv);
        if (SUCCEEDED(g_engEx->GetStreamAttribute(i, kMT_MAJOR_TYPE, &pv)) && pv.vt == VT_CLSID && pv.puuid && IsEqualGUID(*pv.puuid, kMediaType_Audio)) {
            g_engEx->SetStreamSelection(i, FALSE); changed = true;
        }
        PropVariantClear(&pv);
    }
    if (changed) g_engEx->ApplyStreamSelections();
    if (g_resumeAt > 0.04) g_eng->SetCurrentTime(g_resumeAt);
    g_resumeAt = 0;
    LayoutAll();
    UpdatePlayState();
}
static void OnMediaEvent(UINT ev, WORD gen, UINT code) {
    if (!g_eng || gen != g_gen) return;                      // stale event from an engine we already replaced
    switch (ev) {
    case ME_LOADEDMETADATA: OnMetadata(); break;
    case ME_FORMATCHANGE: { DWORD w = 0, h = 0; if (g_meta && SUCCEEDED(g_eng->GetNativeVideoSize(&w, &h)) && w && h) { g_vw = w; g_vh = h; LayoutAll(); } break; }
    case ME_LOADEDDATA: case ME_FIRSTFRAMEREADY: case ME_SEEKED:     // the engine now holds a decoded frame
        g_frameReady = true; RenderFrame(true); MaybeCapture();
        break;
    case ME_ENDED: g_eng->SetCurrentTime(0); if (!g_reasons) g_eng->Play(); break;
    case ME_ERROR: { HRESULT hr = (HRESULT)g_lastErr; UnloadEngine(); ShowError(hr, code); g_video[0] = 0; UpdateTip(); break; }
    case ME_RESOURCELOST: PostMessageW(g_main, WM_APP_REATTACH, 1, 0); break;
    }
}
static void SetVideo(const wchar_t* in) {
    wchar_t p[MAX_PATH];
    if (!GetFullPathNameW(in, MAX_PATH, p, nullptr) || GetFileAttributesW(p) == INVALID_FILE_ATTRIBUTES) { Balloon(L"File not found", in); return; }
    bool same = !lstrcmpiW(p, g_video) && g_eng;
    lstrcpynW(g_video, p, MAX_PATH); IniSetStr(L"Video", g_video); AddRecent(g_video);
    g_reasons &= ~P_USER;
    if (same) { UpdatePlayState(); return; }
    UnloadEngine();
    g_anchorMs = -1; g_captureOnFirstFrame = g_matchLock;    // new video: new lock-screen frame
    if (!LoadEngine(0)) { g_video[0] = 0; UpdateTip(); return; }   // loads even while paused, so you see the first frame
    UpdatePlayState();
}

// ---------------------------------------------------------------------------
//  Is the desktop visible? (cheap: runs once a second plus on window events)
// ---------------------------------------------------------------------------
struct CoverCtx { HRGN rgn[8]; int left; };
static BOOL CALLBACK CoverProc(HWND h, LPARAM lp) {
    CoverCtx* c = (CoverCtx*)lp;
    if (!IsWindowVisible(h) || IsIconic(h)) return TRUE;
    if (GetWindowLongPtrW(h, GWL_EXSTYLE) & (WS_EX_TRANSPARENT | WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE)) return TRUE;
    RECT r; if (!GetWindowRect(h, &r) || r.right - r.left < 320 || r.bottom - r.top < 240) return TRUE;
    wchar_t cls[32]; GetClassNameW(h, cls, 32);
    if (!lstrcmpW(cls, L"Progman") || !lstrcmpW(cls, L"WorkerW") || !lstrcmpW(cls, L"Shell_TrayWnd") || !lstrcmpW(cls, L"Shell_SecondaryTrayWnd")) return TRUE;
    DWORD cloaked = 0;                                       // other virtual desktops, suspended apps
    if (SUCCEEDED(DwmGetWindowAttribute(h, DWMWA_CLOAKED, &cloaked, sizeof cloaked)) && cloaked) return TRUE;
    DwmGetWindowAttribute(h, DWMWA_EXTENDED_FRAME_BOUNDS, &r, sizeof r);
    HRGN wr = CreateRectRgnIndirect(&r);
    for (int i = 0; i < g_nOut; ++i)
        if (c->rgn[i] && CombineRgn(c->rgn[i], c->rgn[i], wr, RGN_DIFF) == NULLREGION) { DeleteObject(c->rgn[i]); c->rgn[i] = nullptr; --c->left; }
    DeleteObject(wr);
    return c->left > 0;
}
static void CheckCoverage() {
    if (!g_pauseCovered || !g_nOut) { for (int i = 0; i < g_nOut; ++i) g_out[i].covered = false; SetReason(P_COVERED, false); return; }
    QUERY_USER_NOTIFICATION_STATE q;
    bool full = SUCCEEDED(SHQueryUserNotificationState(&q)) && (q == QUNS_BUSY || q == QUNS_RUNNING_D3D_FULL_SCREEN || q == QUNS_PRESENTATION_MODE);
    CoverCtx c = {};
    if (!full) { for (int i = 0; i < g_nOut; ++i) { c.rgn[i] = CreateRectRgnIndirect(&g_out[i].work); ++c.left; } EnumWindows(CoverProc, (LPARAM)&c); }
    bool all = true;
    for (int i = 0; i < g_nOut; ++i) {
        g_out[i].covered = full || !c.rgn[i];
        if (!g_out[i].covered) all = false;
        if (c.rgn[i]) DeleteObject(c.rgn[i]);
    }
    SetReason(P_COVERED, all);
}
static void Reattach(bool deviceLost);
static void HealthCheck() {                                  // Explorer rebuilds its desktop now and then; follow it
    if (!g_host) return;
    if (!IsWindow(g_host) || !IsWindow(g_parent) || GetParent(g_host) != g_parent) { Reattach(false); return; }
    if (!g_raised) return;
    HWND dv = FindWindowExW(g_parent, nullptr, L"SHELLDLL_DefView", nullptr);
    if (!dv) { Reattach(false); return; }
    g_defview = dv;
    if (!BigWorkerWChild(g_parent) && GetTickCount() - g_last052C > 10000) Send052C(g_parent, 0xD, 0x1);
    if (GetWindow(dv, GW_HWNDNEXT) != g_host) SetWindowPos(g_host, dv, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
}
static void Reattach(bool deviceLost) {
    if (deviceLost) {
        DWORD now = GetTickCount();
        if (now - g_lastReset < 60000) { if (++g_resets > 3) { Balloon(L"LiteWall", L"The graphics driver keeps resetting; video paused."); g_reasons |= P_USER; UnloadEngine(); UpdateTip(); return; } }
        else g_resets = 0;
        g_lastReset = now;
        if (g_eng && g_meta) g_resumeAt = g_eng->CurrentTime();
        UnloadEngine();
    }
    ResetEvent(g_evRun);
    DetachHost();
    if (deviceLost) ReleaseDevice();
    InterlockedExchange(&g_vbRefresh, 1);
    if (!AttachHost()) {
        SetTimer(g_main, TID_RETRY, 2000, nullptr);
        if (!g_attachWarned) { g_attachWarned = true; Balloon(L"LiteWall", L"Waiting for the desktop to be ready..."); }
        return;
    }
    KillTimer(g_main, TID_RETRY);
    LayoutAll();
    CheckCoverage();
    UpdatePlayState();
}

// ---------------------------------------------------------------------------
//  Windows
// ---------------------------------------------------------------------------
static LRESULT CALLBACK HostProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_NCHITTEST: return HTTRANSPARENT;
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: {                                         // classic desktop: paint nothing, so the real wallpaper
        PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps);         // pixels stay underneath and reappear on exit
        if (g_raised) FillRect(dc, &ps.rcPaint, (HBRUSH)GetStockObject(BLACK_BRUSH));
        EndPaint(h, &ps); return 0; }
    case WM_DESTROY:
        if (h == g_host && !g_killingHost) { g_host = nullptr; PostMessageW(g_main, WM_APP_REATTACH, 0, 0); }   // Explorer restarted
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}
static LRESULT CALLBACK OutProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_NCHITTEST: return HTTRANSPARENT;
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: ValidateRect(h, nullptr); return 0;
    }
    return DefWindowProcW(h, m, w, l);
}
static void ShowMenu() {
    HMENU m = CreatePopupMenu(), rec = CreatePopupMenu();
    wchar_t title[MAX_PATH + 16], key[16], p[MAX_PATH];
    wsprintfW(title, L"%s", g_video[0] ? FileName(g_video) : L"LiteWall");
    AppendMenuW(m, MF_STRING | MF_DISABLED, 1, title);
    AppendMenuW(m, MF_STRING | MF_DISABLED, 2, StatusText());
    AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(m, MF_STRING, ID_CHOOSE, L"Choose video\u2026");
    int n = 0;
    for (int i = 0; i < 8; ++i) { wsprintfW(key, L"Recent%d", i); IniStr(key, p, MAX_PATH); if (p[0]) { AppendMenuW(rec, MF_STRING | (lstrcmpiW(p, g_video) ? 0 : MF_CHECKED), ID_RECENT + i, FileName(p)); ++n; } }
    AppendMenuW(m, MF_POPUP | (n ? 0 : MF_GRAYED), (UINT_PTR)rec, L"Recent videos");
    AppendMenuW(m, MF_STRING | ((g_reasons & P_USER) ? MF_CHECKED : 0) | (g_video[0] ? 0 : MF_GRAYED), ID_PAUSE, L"Pause");
    AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(m, MF_STRING, ID_FILL, L"Fill screen (crop)");
    AppendMenuW(m, MF_STRING, ID_FIT, L"Fit (black bars)");
    AppendMenuW(m, MF_STRING, ID_STRETCH, L"Stretch");
    CheckMenuRadioItem(m, ID_FILL, ID_STRETCH, ID_FILL + g_fit, MF_BYCOMMAND);
    AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(m, MF_STRING | (g_matchLock ? MF_CHECKED : 0), ID_MATCHLOCK, L"Match lock screen && Windows wallpaper");
    AppendMenuW(m, MF_STRING | (g_matchLock && g_eng && g_meta ? 0 : MF_GRAYED), ID_USEFRAME, L"Use the current frame for the lock screen");
    AppendMenuW(m, MF_STRING | (g_pauseCovered ? MF_CHECKED : 0), ID_PCOVER, L"Pause when apps cover the desktop");
    AppendMenuW(m, MF_STRING | (g_pauseBattery ? MF_CHECKED : 0), ID_PBATT, L"Pause on battery / energy saver");
    AppendMenuW(m, MF_STRING | (g_eco ? MF_CHECKED : 0), ID_ECO, L"Efficiency mode");
    AppendMenuW(m, MF_STRING | (AutostartOn() ? MF_CHECKED : 0), ID_AUTOSTART, L"Start with Windows");
    AppendMenuW(m, MF_STRING | (ShellMenuOn() ? MF_CHECKED : 0), ID_SHELLMENU, L"\"Set as video wallpaper\" in right-click menu");
    AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(m, MF_STRING, ID_EXIT, L"Exit");
    POINT pt; GetCursorPos(&pt);
    SetForegroundWindow(g_main);
    UINT cmd = (UINT)TrackPopupMenuEx(m, TPM_RETURNCMD | TPM_NONOTIFY | TPM_RIGHTBUTTON, pt.x, pt.y, g_main, nullptr);
    PostMessageW(g_main, WM_NULL, 0, 0);
    DestroyMenu(m);
    switch (cmd) {
    case 0: break;
    case ID_CHOOSE: AllowSetForegroundWindow(ASFW_ANY); Spawn(L"--pick", false); break;
    case ID_PAUSE: SetReason(P_USER, !(g_reasons & P_USER)); break;
    case ID_FILL: case ID_FIT: case ID_STRETCH:
        g_fit = (int)(cmd - ID_FILL); IniSetInt(L"Fit", g_fit);
        if (g_eng) LayoutAll(); else if (g_video[0] && LoadEngine(g_resumeAt)) UpdatePlayState();
        break;
    case ID_MATCHLOCK: g_matchLock = !g_matchLock; IniSetInt(L"MatchLockScreen", g_matchLock); if (g_matchLock && !SyncLockScreen()) g_captureOnFirstFrame = true; break;
    case ID_USEFRAME: SyncLockScreen(); break;
    case ID_PCOVER: g_pauseCovered = !g_pauseCovered; IniSetInt(L"PauseCovered", g_pauseCovered); CheckCoverage(); break;
    case ID_PBATT: g_pauseBattery = !g_pauseBattery; IniSetInt(L"PauseBattery", g_pauseBattery); UpdatePowerReason(); break;
    case ID_ECO: g_eco = !g_eco; IniSetInt(L"Efficiency", g_eco); ApplyEco(); break;
    case ID_AUTOSTART: SetAutostart(!AutostartOn()); break;
    case ID_SHELLMENU: SetShellMenu(!ShellMenuOn()); break;
    case ID_EXIT: DestroyWindow(g_main); break;
    default:
        if (cmd >= ID_RECENT && cmd < ID_RECENT + 8) { wsprintfW(key, L"Recent%u", cmd - ID_RECENT); IniStr(key, p, MAX_PATH); if (p[0]) SetVideo(p); }
    }
}
static void Cleanup() {
    for (UINT t = TID_POLL; t <= TID_SYNC; ++t) KillTimer(g_main, t);
    for (HWINEVENTHOOK& hk : g_hooks) if (hk) { UnhookWinEvent(hk); hk = nullptr; }
    for (HPOWERNOTIFY& pn : g_pwr) if (pn) { UnregisterPowerSettingNotification(pn); pn = nullptr; }
    WTSUnRegisterSessionNotification(g_main);
    SetEvent(g_evQuit); if (g_vbThread) { WaitForSingleObject(g_vbThread, 2000); CloseHandle(g_vbThread); g_vbThread = nullptr; }
    UnloadEngine();
    HWND wall = g_wall; bool classic = !g_raised;
    DetachHost();
    if (classic && wall && IsWindow(wall)) RedrawWindow(wall, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_UPDATENOW);
    ReleaseDevice();
    Shell_NotifyIconW(NIM_DELETE, &g_nid);
    if (g_syncProc) { CloseHandle(g_syncProc); g_syncProc = nullptr; }
}
static LRESULT CALLBACK MainProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == g_msgTaskbarCreated && m) { TrayAdd(); Reattach(false); return 0; }   // Explorer restarted
    switch (m) {
    case WM_APP_FRAME: InterlockedExchange(&g_framePending, 0); RenderFrame(false); return 0;
    case WM_APP_TRAY:
        switch (LOWORD(l)) { case WM_CONTEXTMENU: case NIN_SELECT: case NIN_KEYSELECT: ShowMenu(); }
        return 0;
    case WM_APP_MEDIA: OnMediaEvent(LOWORD(w), HIWORD(w), (UINT)l); return 0;
    case WM_APP_REATTACH: Reattach(w != 0); return 0;
    case WM_APP_SETVIDEO: SetVideo(g_pending); return 0;
    case WM_COPYDATA: {
        COPYDATASTRUCT* cd = (COPYDATASTRUCT*)l;
        if (cd->dwData != CMD_PLAY || cd->cbData < 4 || cd->cbData > sizeof g_pending) return FALSE;
        CopyMemory(g_pending, cd->lpData, cd->cbData); g_pending[cd->cbData / sizeof(wchar_t) - 1] = 0;
        PostMessageW(h, WM_APP_SETVIDEO, 0, 0); return TRUE; }
    case WM_TIMER:
        switch (w) {
        case TID_POLL: CheckCoverage(); HealthCheck(); break;
        case TID_SOON: KillTimer(h, TID_SOON); CheckCoverage(); HealthCheck(); break;
        case TID_UNLOAD: KillTimer(h, TID_UNLOAD);           // still paused 30 s later: free the decoder entirely
            if (g_reasons && g_eng) { if (g_meta) g_resumeAt = g_eng->CurrentTime(); UnloadEngine(); TrimMemory(); }
            break;
        case TID_RETRY: KillTimer(h, TID_RETRY); Reattach(false); break;
        case TID_DISPLAY: KillTimer(h, TID_DISPLAY); Reattach(false); break;
        case TID_TRIM: KillTimer(h, TID_TRIM); TrimMemory(); break;
        case TID_SYNC: {
            DWORD code = STILL_ACTIVE;
            if (g_syncProc && GetExitCodeProcess(g_syncProc, &code) && code == STILL_ACTIVE) break;
            KillTimer(h, TID_SYNC); if (g_syncProc) { CloseHandle(g_syncProc); g_syncProc = nullptr; }
            if (code != 0) Balloon(L"LiteWall", L"Windows didn't accept the lock screen image (is it locked by a policy?).");
            MaybeCapture();
            break; }
        }
        return 0;
    case WM_POWERBROADCAST:
        if (w == PBT_POWERSETTINGCHANGE) {
            POWERBROADCAST_SETTING* s = (POWERBROADCAST_SETTING*)l;
            DWORD v = s->DataLength >= sizeof(DWORD) ? *(DWORD*)s->Data : 0;
            if (IsEqualGUID(s->PowerSetting, kPWR_DISPLAY)) SetReason(P_DISPLAY, v == 0);
            else if (IsEqualGUID(s->PowerSetting, kPWR_ACDC)) { g_onBattery = v != 0; UpdatePowerReason(); }
            else if (IsEqualGUID(s->PowerSetting, kPWR_SAVER)) { g_saver = v != 0; UpdatePowerReason(); }
            else if (IsEqualGUID(s->PowerSetting, kPWR_ENERGY_SAVER)) { g_energySaver = v != 0; UpdatePowerReason(); }
        } else if (w == PBT_APMRESUMEAUTOMATIC) SetTimer(h, TID_SOON, 1500, nullptr);
        return TRUE;
    case WM_WTSSESSION_CHANGE:
        if (w == WTS_SESSION_LOCK || w == WTS_CONSOLE_DISCONNECT || w == WTS_REMOTE_DISCONNECT) {
            SetReason(P_LOCKED, true);
            if (g_matchLock && g_anchorMs >= 0 && g_video[0]) {   // park on the lock-screen frame so unlock is seamless
                double t = g_anchorMs / 1000.0; g_resumeAt = t;
                if (g_eng && g_meta) g_eng->SetCurrentTime(t); else if (!g_eng) LoadEngine(t);
            }
        } else if (w == WTS_SESSION_UNLOCK || w == WTS_CONSOLE_CONNECT || w == WTS_REMOTE_CONNECT) SetReason(P_LOCKED, false);
        return 0;
    case WM_DISPLAYCHANGE: InterlockedExchange(&g_vbRefresh, 1); SetTimer(h, TID_DISPLAY, 600, nullptr); return 0;
    case WM_SETTINGCHANGE:
        if (w == SPI_SETWORKAREA) for (int i = 0; i < g_nOut; ++i) {
            MONITORINFO mi = { sizeof mi };
            if (GetMonitorInfoW(MonitorFromRect(&g_out[i].mon, MONITOR_DEFAULTTONEAREST), &mi)) g_out[i].work = mi.rcWork;
        }
        SetTimer(h, TID_SOON, 300, nullptr); return 0;
    case WM_THEMECHANGED: case WM_SYSCOLORCHANGE: SetTimer(h, TID_SOON, 300, nullptr); return 0;
    case WM_DESTROY: Cleanup(); PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(h, m, w, l);
}
static void CALLBACK WinEventProc(HWINEVENTHOOK, DWORD, HWND, LONG idObject, LONG idChild, DWORD, DWORD) {
    if (idObject == OBJID_WINDOW && idChild == CHILDID_SELF) SetTimer(g_main, TID_SOON, 150, nullptr);
}

// ---------------------------------------------------------------------------
//  Helper processes: the file picker and the lock-screen setter run in their own
//  short-lived process, so the shell/WinRT DLLs they load never stay in memory.
// ---------------------------------------------------------------------------
static bool SendToMain(const wchar_t* path) {
    HWND w = FindWindowW(kMainClass, nullptr); if (!w) return false;
    COPYDATASTRUCT cd = { CMD_PLAY, (DWORD)((lstrlenW(path) + 1) * sizeof(wchar_t)), (void*)path };
    DWORD_PTR r = 0;
    return SendMessageTimeoutW(w, WM_COPYDATA, 0, (LPARAM)&cd, SMTO_ABORTIFHUNG, 5000, &r) && r;
}
static int RunPicker() {
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    wchar_t file[MAX_PATH] = L"";
    OPENFILENAMEW ofn = {}; ofn.lStructSize = sizeof ofn;
    ofn.lpstrFilter = L"Videos\0*.mp4;*.m4v;*.mov;*.mkv;*.webm;*.wmv;*.avi;*.mpg;*.mpeg;*.ts;*.m2ts;*.3gp\0All files\0*.*\0";
    ofn.lpstrFile = file; ofn.nMaxFile = MAX_PATH; ofn.lpstrTitle = L"Choose a video for your wallpaper";
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_EXPLORER | OFN_NOCHANGEDIR | OFN_DONTADDTORECENT;
    int rc = 0;
    if (GetOpenFileNameW(&ofn) && !SendToMain(file)) {        // main not running: start it with the file
        wchar_t args[MAX_PATH + 4]; wsprintfW(args, L"\"%s\"", file); rc = Spawn(args, false) ? 0 : 1;
    }
    CoUninitialize();
    return rc;
}
static bool BmpToJpeg(const wchar_t* bmp, const wchar_t* jpg) {
    IWICImagingFactory* f = nullptr; IWICBitmapDecoder* dec = nullptr; IWICBitmapFrameDecode* fr = nullptr;
    IWICFormatConverter* cv = nullptr; IWICStream* st = nullptr; IWICBitmapEncoder* enc = nullptr;
    IWICBitmapFrameEncode* fe = nullptr; IPropertyBag2* bag = nullptr;
    HRESULT hr = CoCreateInstance(kCLSID_WIC, nullptr, CLSCTX_INPROC_SERVER, __uuidof(IWICImagingFactory), (void**)&f);
    if (SUCCEEDED(hr)) hr = f->CreateDecoderFromFilename(bmp, nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &dec);
    if (SUCCEEDED(hr)) hr = dec->GetFrame(0, &fr);
    if (SUCCEEDED(hr)) hr = f->CreateFormatConverter(&cv);
    if (SUCCEEDED(hr)) hr = cv->Initialize(fr, kWIC_24bppBGR, WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom);
    if (SUCCEEDED(hr)) hr = f->CreateStream(&st);
    if (SUCCEEDED(hr)) hr = st->InitializeFromFilename(jpg, GENERIC_WRITE);
    if (SUCCEEDED(hr)) hr = f->CreateEncoder(kWIC_Jpeg, nullptr, &enc);
    if (SUCCEEDED(hr)) hr = enc->Initialize(st, WICBitmapEncoderNoCache);
    if (SUCCEEDED(hr)) hr = enc->CreateNewFrame(&fe, &bag);
    if (SUCCEEDED(hr)) {
        PROPBAG2 opt = {}; opt.pstrName = (LPOLESTR)L"ImageQuality";
        VARIANT v; VariantInit(&v); v.vt = VT_R4; v.fltVal = 0.92f; bag->Write(1, &opt, &v);
        hr = fe->Initialize(bag);
    }
    if (SUCCEEDED(hr)) hr = fe->WriteSource(cv, nullptr);
    if (SUCCEEDED(hr)) hr = fe->Commit();
    if (SUCCEEDED(hr)) hr = enc->Commit();
    SafeRelease(bag); SafeRelease(fe); SafeRelease(enc); SafeRelease(st); SafeRelease(cv); SafeRelease(fr); SafeRelease(dec); SafeRelease(f);
    return SUCCEEDED(hr);
}
static HRESULT WaitAsync(IUnknown* op) {
    LwAsyncInfo* info = nullptr;
    HRESULT hr = op->QueryInterface(kIID_AsyncInfo, (void**)&info);
    if (FAILED(hr)) return hr;
    int status = 0;
    for (int i = 0; i < 2000 && SUCCEEDED(info->get_Status(&status)) && status == 0; ++i) Sleep(10);
    if (status == 1) hr = S_OK; else { HRESULT e = E_FAIL; info->get_ErrorCode(&e); hr = FAILED(e) ? e : E_FAIL; }
    info->Release();
    return hr;
}
static bool SetLockScreenImage(const wchar_t* jpg) {        // Windows.System.UserProfile.LockScreen.SetImageFileAsync
    HMODULE cb = LoadLibraryW(L"combase.dll"); if (!cb) return false;
    typedef HRESULT (WINAPI* PCreate)(const wchar_t*, UINT32, LwHSTRING*);
    typedef HRESULT (WINAPI* PDelete)(LwHSTRING);
    typedef HRESULT (WINAPI* PFactory)(LwHSTRING, REFIID, void**);
    PCreate  mk = (PCreate)(void*)GetProcAddress(cb, "WindowsCreateString");
    PDelete  rm = (PDelete)(void*)GetProcAddress(cb, "WindowsDeleteString");
    PFactory af = (PFactory)(void*)GetProcAddress(cb, "RoGetActivationFactory");
    if (!mk || !rm || !af) return false;
    static const wchar_t kFile[] = L"Windows.Storage.StorageFile", kLock[] = L"Windows.System.UserProfile.LockScreen";
    LwHSTRING s1 = nullptr, s2 = nullptr, sp = nullptr;
    LwStorageFileStatics* files = nullptr; LwLockScreenStatics* lock = nullptr;
    LwAsyncFileOp* op = nullptr; IUnknown* file = nullptr; LwAsyncAction* act = nullptr;
    HRESULT hr = mk(kFile, (UINT32)(ARRAYSIZE(kFile) - 1), &s1);
    if (SUCCEEDED(hr)) hr = af(s1, kIID_FileStatics, (void**)&files);
    if (SUCCEEDED(hr)) hr = mk(jpg, (UINT32)lstrlenW(jpg), &sp);
    if (SUCCEEDED(hr)) hr = files->GetFileFromPathAsync(sp, &op);
    if (SUCCEEDED(hr)) hr = WaitAsync(op);
    if (SUCCEEDED(hr)) hr = op->GetResults(&file);
    if (SUCCEEDED(hr)) hr = mk(kLock, (UINT32)(ARRAYSIZE(kLock) - 1), &s2);
    if (SUCCEEDED(hr)) hr = af(s2, kIID_LockStatics, (void**)&lock);
    if (SUCCEEDED(hr)) hr = lock->SetImageFileAsync(file, &act);
    if (SUCCEEDED(hr)) hr = WaitAsync(act);
    if (SUCCEEDED(hr)) hr = act->GetResults();
    SafeRelease(act); SafeRelease(lock); SafeRelease(file); SafeRelease(op); SafeRelease(files);
    if (sp) rm(sp);
    if (s2) rm(s2);
    if (s1) rm(s1);
    return SUCCEEDED(hr);
}
static int RunSync(const wchar_t* bmp, int fit) {
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    InitPaths();
    wchar_t jpg[MAX_PATH]; wsprintfW(jpg, L"%s\\LiteWall-frame.jpg", g_dir);
    bool ok = BmpToJpeg(bmp, jpg);
    DeleteFileW(bmp);
    if (ok) {                                                // Windows wallpaper = same frame (seamless boot + exit)
        HKEY k;
        if (!RegOpenKeyExW(HKEY_CURRENT_USER, L"Control Panel\\Desktop", 0, KEY_SET_VALUE, &k)) {
            const wchar_t* style = fit == FIT_FIT ? L"6" : fit == FIT_STRETCH ? L"2" : L"10";
            RegSetValueExW(k, L"WallpaperStyle", 0, REG_SZ, (const BYTE*)style, (DWORD)(lstrlenW(style) + 1) * sizeof(wchar_t));
            RegSetValueExW(k, L"TileWallpaper", 0, REG_SZ, (const BYTE*)L"0", 2 * sizeof(wchar_t));
            RegCloseKey(k);
        }
        SystemParametersInfoW(SPI_SETDESKWALLPAPER, 0, (PVOID)jpg, SPIF_UPDATEINIFILE | SPIF_SENDCHANGE);
        ok = SetLockScreenImage(jpg);
    }
    CoUninitialize();
    return ok ? 0 : 1;
}

// ---------------------------------------------------------------------------
//  Entry point
// ---------------------------------------------------------------------------
int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, PWSTR, int) {
    g_inst = inst;
    typedef BOOL (WINAPI* SDAC)(HANDLE);                     // per-monitor DPI aware: real pixel coordinates
    SDAC sdac = (SDAC)(void*)GetProcAddress(GetModuleHandleW(L"user32.dll"), "SetProcessDpiAwarenessContext");
    if (!sdac || !sdac((HANDLE)-4)) SetProcessDPIAware();
    GetModuleFileNameW(nullptr, g_exe, MAX_PATH);
    int argc = 0; LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    const wchar_t* arg = argc > 1 ? argv[1] : nullptr;
    if (arg && !lstrcmpiW(arg, L"--pick")) return RunPicker();
    if (arg && !lstrcmpiW(arg, L"--sync")) return argc > 3 ? RunSync(argv[2], _wtoi(argv[3])) : 1;

    HANDLE mutex = CreateMutexW(nullptr, FALSE, L"Local\\LiteWall.SingleInstance");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {            // already running: hand it the file, or pick one
        wchar_t full[MAX_PATH];
        int rc = arg ? ((GetFullPathNameW(arg, MAX_PATH, full, nullptr) && SendToMain(full)) ? 0 : 1) : RunPicker();
        LocalFree(argv); return rc;
    }
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    MFStartup(MF_VERSION, MFSTARTUP_LITE);
    InitPaths(); LoadSettings();
    if (g_firstRun) { SetAutostart(true); SetShellMenu(true); }
    else { if (AutostartOn()) SetAutostart(true); if (ShellMenuOn()) SetShellMenu(true); }   // keep paths current

    WNDCLASSEXW wc = { sizeof wc };
    wc.hInstance = inst; wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpfnWndProc = MainProc; wc.lpszClassName = kMainClass; RegisterClassExW(&wc);
    wc.lpfnWndProc = HostProc; wc.lpszClassName = kHostClass; RegisterClassExW(&wc);
    wc.lpfnWndProc = OutProc;  wc.lpszClassName = kOutClass;  RegisterClassExW(&wc);
    g_main = CreateWindowExW(WS_EX_TOOLWINDOW, kMainClass, L"LiteWall", WS_POPUP, 0, 0, 0, 0, nullptr, nullptr, inst, nullptr);
    if (!g_main) return 1;
    g_msgTaskbarCreated = RegisterWindowMessageW(L"TaskbarCreated");
    ChangeWindowMessageFilterEx(g_main, g_msgTaskbarCreated, MSGFLT_ALLOW, nullptr);
    g_icon = MakeIcon(GetSystemMetrics(SM_CXSMICON));
    TrayAdd();
    ApplyEco();

    g_evRun = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    g_evQuit = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    g_vbThread = CreateThread(nullptr, 0, VBlankThread, nullptr, 0, nullptr);
    SYSTEM_POWER_STATUS ps;
    if (GetSystemPowerStatus(&ps)) { g_onBattery = ps.ACLineStatus == 0; g_saver = ps.SystemStatusFlag == 1; }
    if (g_onBattery || g_saver) g_reasons |= g_pauseBattery ? P_POWER : 0;
    const GUID* pg[4] = { &kPWR_DISPLAY, &kPWR_ACDC, &kPWR_SAVER, &kPWR_ENERGY_SAVER };
    for (int i = 0; i < 4; ++i) g_pwr[i] = RegisterPowerSettingNotification(g_main, pg[i], DEVICE_NOTIFY_WINDOW_HANDLE);
    WTSRegisterSessionNotification(g_main, NOTIFY_FOR_THIS_SESSION);
    const DWORD ev[4][2] = { { EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND }, { EVENT_SYSTEM_MOVESIZEEND, EVENT_SYSTEM_MOVESIZEEND },
                             { EVENT_SYSTEM_MINIMIZESTART, EVENT_SYSTEM_MINIMIZEEND }, { EVENT_OBJECT_CLOAKED, EVENT_OBJECT_UNCLOAKED } };
    for (int i = 0; i < 4; ++i) g_hooks[i] = SetWinEventHook(ev[i][0], ev[i][1], nullptr, WinEventProc, 0, 0, WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS);

    if (!AttachHost()) SetTimer(g_main, TID_RETRY, 2000, nullptr);
    SetTimer(g_main, TID_POLL, 1000, nullptr);
    CheckCoverage();
    if (arg) SetVideo(arg);
    else if (g_video[0] && GetFileAttributesW(g_video) != INVALID_FILE_ATTRIBUTES) {
        if (g_matchLock && g_anchorMs >= 0) g_resumeAt = g_anchorMs / 1000.0;   // start where the lock screen left off
        else g_captureOnFirstFrame = g_matchLock;
        UpdatePlayState();
    } else {
        g_video[0] = 0;
        Balloon(L"LiteWall is running", L"Pick a video. Right-click the tray icon any time for options.");
        AllowSetForegroundWindow(ASFW_ANY); Spawn(L"--pick", false);
        UpdateTip();
    }
    LocalFree(argv);

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    MFShutdown(); CoUninitialize();
    if (mutex) CloseHandle(mutex);
    return 0;
}