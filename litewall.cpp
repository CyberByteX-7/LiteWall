// LiteWall | local Windows video wallpaper
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include <windows.h>
#include <shlobj.h>
#include <wtsapi32.h>
#include <dwmapi.h>
#pragma comment(lib,"dwmapi.lib")
#include <vector>
#pragma comment(lib,"wtsapi32.lib")
#pragma comment(lib,"uuid.lib")
#include <commdlg.h>
#include <shellapi.h>
#include <psapi.h>
#include <mfplay.h>
#include <mfapi.h>
#include <mferror.h>
#include <shlwapi.h>
#include <string>
#include <cwchar>

#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "mfplay.lib")
#pragma comment(lib, "mfplat.lib")
#pragma comment(lib, "psapi.lib")
#pragma comment(lib, "shlwapi.lib")

namespace {

constexpr UINT WM_TRAYICON       = WM_APP + 1;
constexpr UINT TIMER_MONITOR_ID  = 1;
constexpr UINT MONITOR_INTERVAL  = 1000; // 1 second polling (negligible CPU)

constexpr UINT IDM_OPEN          = 1001;
constexpr UINT IDM_PAUSE_RESUME  = 1002;
constexpr UINT IDM_MUTE          = 1003;
constexpr UINT IDM_AUTOPAUSE     = 1004;
constexpr UINT IDM_BATTERYPAUSE  = 1005;
constexpr UINT IDM_TRIM_RAM      = 1006;
constexpr UINT IDM_EXIT          = 1007;
constexpr UINT IDM_STATUS_INFO   = 1008;

const wchar_t* kAppClassName     = L"LiteWallHiddenTrayClass";
const wchar_t* kVideoClassName   = L"LiteWallVideoHostClass";
const wchar_t* kMutexName        = L"Local\\LiteWallSingleInstance";

struct AppState {
    HWND hwndTray        = nullptr;
    HWND hwndVideo       = nullptr;
    HWND hwndDesktopHost = nullptr;
    IMFPMediaPlayer* player = nullptr;
    NOTIFYICONDATAW nid  = {};

    std::wstring videoPath;
    std::wstring iniPath;

    bool userPaused      = false;
    bool autoPausedGame  = false;
    bool autoPausedBatt  = false;
    bool muted           = true;
    bool autoPauseGames  = true;
    bool pauseOnBattery  = true;
    bool mediaReady      = false;
};

AppState g_app;
bool smooth=true, fill=false, desktopOnly=false, idle=false;
bool pauseColor=false, advanced=false, quiet=true, lastMute=true;
bool ShouldMute(){
    if(g_app.muted || !quiet) return g_app.muted;
    HWND fg=GetForegroundWindow();
    wchar_t name[128]{};
    GetClassNameW(fg,name,128);
    return wcscmp(name,L"Progman") && wcscmp(name,L"WorkerW");
}
bool AdvancedColor(){
    UINT32 n=0,m=0;
    if(GetDisplayConfigBufferSizes(QDC_ONLY_ACTIVE_PATHS,&n,&m)!=ERROR_SUCCESS) return false;
    std::vector<DISPLAYCONFIG_PATH_INFO> paths(n);
    std::vector<DISPLAYCONFIG_MODE_INFO> modes(m);
    if(QueryDisplayConfig(QDC_ONLY_ACTIVE_PATHS,&n,paths.data(),&m,modes.data(),nullptr)!=ERROR_SUCCESS) return false;
    for(UINT32 i=0;i<n;++i){
        auto& t=paths[i].targetInfo;
        DISPLAYCONFIG_GET_ADVANCED_COLOR_INFO info{};
        info.header={DISPLAYCONFIG_DEVICE_INFO_GET_ADVANCED_COLOR_INFO,sizeof(info),t.adapterId,t.id};
        if(!DisplayConfigGetDeviceInfo(&info.header) && info.advancedColorEnabled) return true;
    }
    return false;
}
bool locked=false, sleeping=false, dark=false, away=false, broken=false;
int failures=0, stale=0, healthy=0;
ULONGLONG retryAt=0;
LONGLONG lastPos=-1;
UINT taskbar=0;
HPOWERNOTIFY power=nullptr;
std::wstring display;
RECT area{};
void Monitor();
void Drop();
void Refresh();
bool LocalVideo(const std::wstring& path){
    if(path.size()<4 || path[1]!=L':' || path[2]!=L'\\' || path.find(L':',2)!=path.npos) return false;
    auto ext=PathFindExtensionW(path.c_str());
    bool ok=false;
    for(auto x:{L".mp4",L".wmv",L".mkv",L".mov",L".avi",L".m4v"}) if(!_wcsicmp(ext,x)) ok=true;
    if(!ok || GetDriveTypeW(path.substr(0,3).c_str())==DRIVE_REMOTE) return false;
    DWORD a=GetFileAttributesW(path.c_str());
    return a!=INVALID_FILE_ATTRIBUTES && !(a&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_OFFLINE));
}
void Layout(IMFPMediaPlayer* p){
    p->SetAspectRatioMode(MFVideoARMode_PreservePicture);
    SIZE sz{},ar{};
    if(!fill || FAILED(p->GetNativeVideoSize(&sz,&ar))) return;
    if(!ar.cx||!ar.cy) ar=sz;
    if(!ar.cx||!ar.cy) return;
    float q=float(area.right-area.left)*ar.cy/(float(area.bottom-area.top)*ar.cx);
    float dx=q<1?(1-q)/2:0, dy=q>1?(1-1/q)/2:0;
    MFVideoNormalizedRect src{dx,dy,1-dx,1-dy};
    p->SetVideoSourceRect(&src);
    p->SetAspectRatioMode(MFVideoARMode_None);
}
HWND backWindow = nullptr;
IMFPMediaPlayer* standby = nullptr;
bool primed = false;
bool switching = false;

HRESULT RewindPlayer(IMFPMediaPlayer* p) {
    PROPVARIANT pos{};
    pos.vt = VT_I8;
    return p->SetPosition(MFP_POSITIONTYPE_100NS, &pos);
}

void TrimWorkingSet() {
    SetProcessWorkingSetSize(GetCurrentProcess(), static_cast<SIZE_T>(-1), static_cast<SIZE_T>(-1));
}

double GetMemoryUsageMB() {
    PROCESS_MEMORY_COUNTERS pmc{};
    pmc.cb = sizeof(pmc);
    if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc))) {
        return static_cast<double>(pmc.WorkingSetSize) / (1024.0 * 1024.0);
    }
    return 0.0;
}

void ShowBalloon(const wchar_t* title, const wchar_t* message, DWORD infoFlags = NIIF_INFO) {
    if (!g_app.hwndTray) return;
    g_app.nid.uFlags = NIF_INFO;
    wcsncpy_s(g_app.nid.szInfoTitle, title, _TRUNCATE);
    wcsncpy_s(g_app.nid.szInfo, message, _TRUNCATE);
    g_app.nid.dwInfoFlags = infoFlags;
    Shell_NotifyIconW(NIM_MODIFY, &g_app.nid);
}

bool IsEffectivelyPaused() {
    return advanced || locked || sleeping || dark || away || g_app.userPaused || g_app.autoPausedGame || g_app.autoPausedBatt;
}

void SyncPlaybackState(){ Monitor(); }
void InitIniPath() {
    wchar_t exePath[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, exePath, MAX_PATH);
    PathRemoveFileSpecW(exePath);
    g_app.iniPath = std::wstring(exePath) + L"\\litewall.ini";
}

void LoadConfig() {
    wchar_t buf[MAX_PATH] = {};
    GetPrivateProfileStringW(L"LiteWall", L"VideoPath", L"", buf, MAX_PATH, g_app.iniPath.c_str());
    g_app.videoPath      = buf;
    auto read=[](LPCWSTR k,int d){return GetPrivateProfileIntW(L"LiteWall",k,d,g_app.iniPath.c_str())!=0;};
    pauseColor=read(L"PauseAdvancedColor",0); quiet=read(L"Quiet",1);
    smooth=read(L"Smooth",1); fill=read(L"Fill",0); idle=read(L"Idle",0); desktopOnly=read(L"DesktopOnly",0);
    GetPrivateProfileStringW(L"LiteWall",L"Display",L"",buf,MAX_PATH,g_app.iniPath.c_str());
    display=buf;
    g_app.muted          = GetPrivateProfileIntW(L"LiteWall", L"Muted", 1, g_app.iniPath.c_str()) != 0;
    g_app.autoPauseGames = GetPrivateProfileIntW(L"LiteWall", L"AutoPauseGames", 1, g_app.iniPath.c_str()) != 0;
    g_app.pauseOnBattery = GetPrivateProfileIntW(L"LiteWall", L"PauseOnBattery", 1, g_app.iniPath.c_str()) != 0;
}

void SaveConfig() {
    auto save=[](LPCWSTR k,bool v){WritePrivateProfileStringW(L"LiteWall",k,v?L"1":L"0",g_app.iniPath.c_str());};
    save(L"PauseAdvancedColor",pauseColor); save(L"Quiet",quiet);
    save(L"Smooth",smooth); save(L"Fill",fill); save(L"Idle",idle); save(L"DesktopOnly",desktopOnly);
    WritePrivateProfileStringW(L"LiteWall",L"Display",display.c_str(),g_app.iniPath.c_str());
    WritePrivateProfileStringW(L"LiteWall", L"VideoPath", g_app.videoPath.c_str(), g_app.iniPath.c_str());
    WritePrivateProfileStringW(L"LiteWall", L"Muted", g_app.muted ? L"1" : L"0", g_app.iniPath.c_str());
    WritePrivateProfileStringW(L"LiteWall", L"AutoPauseGames", g_app.autoPauseGames ? L"1" : L"0", g_app.iniPath.c_str());
    WritePrivateProfileStringW(L"LiteWall", L"PauseOnBattery", g_app.pauseOnBattery ? L"1" : L"0", g_app.iniPath.c_str());
}

// Finds the desktop WorkerW host behind icons (compatible with Windows 10 & Windows 11 24H2).
HWND FindDesktopWorkerW() {
    HWND progman = FindWindowW(L"Progman", nullptr);
    if (!progman) return nullptr;

    DWORD_PTR result = 0;
    SendMessageTimeoutW(progman, 0x052C, 0xD, 0x1, SMTO_NORMAL, 1000, &result);

    struct SearchCtx {
        HWND workerW = nullptr;
    } ctx;

    // Classic Windows 10 / early Windows 11: WorkerW is a top-level sibling after SHELLDLL_DefView's parent.
    EnumWindows([](HWND hwnd, LPARAM lParam) -> BOOL {
        HWND defView = FindWindowExW(hwnd, nullptr, L"SHELLDLL_DefView", nullptr);
        if (defView) {
            auto* c = reinterpret_cast<SearchCtx*>(lParam);
            c->workerW = FindWindowExW(nullptr, hwnd, L"WorkerW", nullptr);
            return FALSE;
        }
        return TRUE;
    }, reinterpret_cast<LPARAM>(&ctx));

    if (ctx.workerW) return ctx.workerW;

    // Windows 11 24H2+: WorkerW may be a child directly inside Progman.
    HWND childWorker = FindWindowExW(progman, nullptr, L"WorkerW", nullptr);
    if (childWorker) return childWorker;

    return nullptr;
}

bool CoversScreen(HWND fg,bool foreground){
    if(!fg || !IsWindowVisible(fg) || IsIconic(fg) || fg==g_app.hwndTray) return false;
    if(!foreground && (GetWindowLongPtrW(fg,GWL_EXSTYLE)&(WS_EX_TRANSPARENT|WS_EX_NOACTIVATE))) return false;
    wchar_t cls[128] = {};
    GetClassNameW(fg, cls, 128);
    if (wcscmp(cls, L"Progman") == 0 ||
        wcscmp(cls, L"WorkerW") == 0 ||
        wcscmp(cls, L"Shell_TrayWnd") == 0 ||
        wcscmp(cls, L"Shell_SecondaryTrayWnd") == 0) {
        return false;
    }

    if (foreground && desktopOnly && IsWindowVisible(fg)) return true;

    RECT fgRect{};
    if (!GetWindowRect(fg, &fgRect)) return false;

    if(fgRect.right-fgRect.left<320 || fgRect.bottom-fgRect.top<200) return false;
    DWORD cloaked=0;
    if(SUCCEEDED(DwmGetWindowAttribute(fg,DWMWA_CLOAKED,&cloaked,sizeof(cloaked))) && cloaked) return false;
    HMONITOR mon = MonitorFromWindow(fg, MONITOR_DEFAULTTOPRIMARY);
    MONITORINFO mi{};
    mi.cbSize = sizeof(mi);
    if (!GetMonitorInfoW(mon, &mi)) return false;

    const RECT& m = mi.rcMonitor;
    return (fgRect.left <= m.left+6 &&
            fgRect.top <= m.top+6 &&
            fgRect.right >= m.right-6 &&
            fgRect.bottom >= m.bottom-6);
}

bool IsFullscreenGameActive() {
    // Fast native Windows check for exclusive fullscreen D3D/game apps.
    QUERY_USER_NOTIFICATION_STATE quns = QUNS_ACCEPTS_NOTIFICATIONS;
    if (SUCCEEDED(SHQueryUserNotificationState(&quns))) {
        if (quns == QUNS_RUNNING_D3D_FULL_SCREEN || quns == QUNS_BUSY) {
            return true;
        }
    }

    if(CoversScreen(GetForegroundWindow(),true)) return true;
    if(!g_app.autoPauseGames || sleeping || locked || dark) return false;
    bool found=false;
    EnumWindows([](HWND w,LPARAM data)->BOOL{
        if(!CoversScreen(w,false)) return TRUE;
        *reinterpret_cast<bool*>(data)=true;
        return FALSE;
    },reinterpret_cast<LPARAM>(&found));
    return found;
}

bool IsOnBatteryPower() {
    SYSTEM_POWER_STATUS sps{};
    if (GetSystemPowerStatus(&sps)) {
        return sps.ACLineStatus == 0;
    }
    return false;
}

// Media Foundation Player callback for seamless looping and async setup.
class PlayerCallback final : public IMFPMediaPlayerCallback {
public:
    PlayerCallback() = default;

    STDMETHODIMP QueryInterface(REFIID riid, void** ppv) override {
        if (!ppv) return E_POINTER;
        if (riid == __uuidof(IUnknown) || riid == __uuidof(IMFPMediaPlayerCallback)) {
            *ppv = static_cast<IMFPMediaPlayerCallback*>(this);
            AddRef();
            return S_OK;
        }
        *ppv = nullptr;
        return E_NOINTERFACE;
    }

    STDMETHODIMP_(ULONG) AddRef() override {
        return static_cast<ULONG>(InterlockedIncrement(&m_refCount));
    }

    STDMETHODIMP_(ULONG) Release() override {
        ULONG c = static_cast<ULONG>(InterlockedDecrement(&m_refCount));
        if (c == 0) delete this;
        return c;
    }

    void STDMETHODCALLTYPE OnMediaPlayerEvent(MFP_EVENT_HEADER* pEventHeader) override {
        if (!pEventHeader || !g_app.player) return;
        auto* source = pEventHeader->pMediaPlayer;
        if (source == standby && standby) {
            if (FAILED(pEventHeader->hrEvent)) { primed = false; return; }
            switch (pEventHeader->eEventType) {
            case MFP_EVENT_TYPE_MEDIAITEM_SET:
                Layout(standby);
                standby->SetMute(TRUE);
                standby->Play();
                break;
            case MFP_EVENT_TYPE_PLAY:
                standby->Pause();
                break;
            case MFP_EVENT_TYPE_PAUSE:
                RewindPlayer(standby);
                break;
            case MFP_EVENT_TYPE_POSITION_SET:
                primed = true;
                break;
            default: break;
            }
            return;
        }
        if (source != g_app.player) return;
        if(FAILED(pEventHeader->hrEvent)||pEventHeader->eEventType==MFP_EVENT_TYPE_ERROR){
            broken=true; return;
        }

        switch (pEventHeader->eEventType) {
        case MFP_EVENT_TYPE_MEDIAITEM_CREATED: {
            auto* ev = MFP_GET_MEDIAITEM_CREATED_EVENT(pEventHeader);
            if (ev && ev->pMediaItem && SUCCEEDED(pEventHeader->hrEvent)) {
                g_app.player->SetMediaItem(ev->pMediaItem);
            }
            break;
        }
        case MFP_EVENT_TYPE_MEDIAITEM_SET: {
            if (SUCCEEDED(pEventHeader->hrEvent)) {
                g_app.mediaReady = true;
                Layout(g_app.player);
                g_app.player->SetMute(lastMute=ShouldMute());
                g_app.player->UpdateVideo();
                if (!IsEffectivelyPaused()) {
                    g_app.player->Play();
                }
                if(!standby) TrimWorkingSet();
            }
            break;
        }
        case MFP_EVENT_TYPE_PLAYBACK_ENDED: {
            stale=0;
            if (primed && standby && !IsEffectivelyPaused()) {
                standby->SetMute(lastMute=ShouldMute());
                if (SUCCEEDED(standby->Play())) {
                    std::swap(standby, g_app.player);
                    std::swap(backWindow, g_app.hwndVideo);
                    primed = false;
                    switching = true;
                    SetPropW(g_app.hwndTray,L"LoopRequest",(HANDLE)(ULONG_PTR)GetTickCount());
                    break;
                }
            }
            RewindPlayer(g_app.player);
            if (!IsEffectivelyPaused()) g_app.player->Play();
            break;
        }
        case MFP_EVENT_TYPE_PLAY: {
            ShowWindow(g_app.hwndVideo,SW_SHOWNOACTIVATE);
            if (switching) {
                switching = false;
                SetWindowPos(g_app.hwndVideo, HWND_TOP, 0,0,0,0,
                    SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
                g_app.player->UpdateVideo();
                SetPropW(g_app.hwndTray,L"LoopStart",(HANDLE)(ULONG_PTR)GetTickCount());
                standby->SetMute(TRUE);
                RewindPlayer(standby);
                standby->Play();
            }
            break;
        }
        case MFP_EVENT_TYPE_ERROR: {
            ShowBalloon(L"LiteWall Error", L"Could not play the selected video format.", NIIF_ERROR);
            break;
        }
        default:
            break;
        }
    }

private:
    LONG m_refCount = 1;
};

void ShutdownPlayer() {
    primed = switching = false;
    if (standby) {
        standby->Shutdown();
        standby->Release();
        standby = nullptr;
    }
    if (backWindow && GetWindowThreadProcessId(backWindow,nullptr)==GetCurrentThreadId()) ShowWindow(backWindow, SW_HIDE);
    g_app.mediaReady = false;
    if (g_app.player) {
        g_app.player->Shutdown();
        g_app.player->Release();
        g_app.player = nullptr;
    }
}

bool LoadWallpaperVideo(const std::wstring& path) {
    if (path.empty() || !PathFileExistsW(path.c_str())) {
        return false;
    }

    ShutdownPlayer();

    auto* cb = new PlayerCallback();
    // Serialize both callbacks on the window thread.
    HRESULT hr = MFPCreateMediaPlayer(
        path.c_str(),
        FALSE, // Wait for MEDIAITEM_SET so we can honor mute/pause state immediately
        MFP_OPTION_NONE,
        cb,
        g_app.hwndVideo,
        &g_app.player
    );
    if (smooth && SUCCEEDED(hr) && backWindow) {
        SetWindowPos(backWindow, g_app.hwndVideo,0,0,0,0,
            SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        MFPCreateMediaPlayer(path.c_str(), FALSE, MFP_OPTION_NONE, cb, backWindow, &standby);
    }
    cb->Release();

    if (FAILED(hr)) {
        ShowBalloon(L"LiteWall", L"Failed to initialize Media Foundation player.", NIIF_ERROR);
        return false;
    }

    return true;
}

std::wstring PromptForVideoFile(HWND owner) {
    wchar_t fileBuf[MAX_PATH] = {};
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner   = owner;
    ofn.lpstrFilter = L"Video Files (*.mp4;*.wmv;*.mkv;*.mov;*.avi)\0*.mp4;*.wmv;*.mkv;*.mov;*.avi;*.m4v\0";
    ofn.lpstrFile   = fileBuf;
    ofn.nMaxFile    = MAX_PATH;
    ofn.Flags       = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    ofn.lpstrTitle  = L"Select Live Wallpaper Video";

    if (GetOpenFileNameW(&ofn)) {
        return std::wstring(fileBuf);
    }
    return L"";
}

std::vector<MONITORINFOEXW> choices;
std::vector<MONITORINFOEXW> Screens(){
    std::vector<MONITORINFOEXW> list;
    EnumDisplayMonitors(nullptr,nullptr,[](HMONITOR h,HDC,LPRECT,LPARAM data)->BOOL{
        MONITORINFOEXW info{}; info.cbSize=sizeof(info);
        if(GetMonitorInfoW(h,&info)) reinterpret_cast<std::vector<MONITORINFOEXW>*>(data)->push_back(info);
        return TRUE;
    },(LPARAM)&list);
    return list;
}
void Drop(){
    ShutdownPlayer();
    for(auto h:{backWindow,g_app.hwndVideo}){
        if(h && GetWindowThreadProcessId(h,nullptr)==GetCurrentThreadId()) DestroyWindow(h);
    }
    backWindow=g_app.hwndVideo=g_app.hwndDesktopHost=nullptr;
    RemovePropW(g_app.hwndTray,L"Players");
    stale=healthy=0; lastPos=-1; broken=false;
}
void Refresh(){
    Drop(); failures=0; retryAt=GetTickCount64()+700;
}
bool Attach(){
    auto screens=Screens();
    if(screens.empty()) return false;
    area=screens.front().rcMonitor;
    for(auto& m:screens) if(m.dwFlags&MONITORINFOF_PRIMARY) area=m.rcMonitor;
    for(auto& m:screens) if(display==m.szDevice) area=m.rcMonitor;
    auto host=FindDesktopWorkerW();
    if(!host) return false;
    g_app.hwndDesktopHost=host;
    POINT pt{area.left,area.top};
    ScreenToClient(host,&pt);
    auto make=[&](LPCWSTR name){
        return CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,kVideoClassName,name,
            WS_CHILD|WS_CLIPSIBLINGS,pt.x,pt.y,area.right-area.left,area.bottom-area.top,
            host,nullptr,GetModuleHandleW(nullptr),nullptr);
    };
    g_app.hwndVideo=make(L"LiteWallVideo");
    if(!g_app.hwndVideo) return false;
    if(smooth) backWindow=make(L"LiteWallBuffer");
    return true;
}
void Monitor(){
    static ULONGLONG colorCheck=0;
    if(!pauseColor){advanced=false; colorCheck=0;}
    else if(GetTickCount64()>=colorCheck){
        advanced=AdvancedColor(); colorCheck=GetTickCount64()+3000;
    }
    BOOL saver=FALSE;
    SystemParametersInfoW(SPI_GETSCREENSAVERRUNNING,0,&saver,0);
    LASTINPUTINFO input{sizeof(input)};
    away=saver || (idle && GetLastInputInfo(&input) && GetTickCount()-input.dwTime>=300000);
    g_app.autoPausedGame=(desktopOnly || g_app.autoPauseGames) && IsFullscreenGameActive();
    g_app.autoPausedBatt=g_app.pauseOnBattery && IsOnBatteryPower();
    auto now=GetTickCount64();
    if(IsEffectivelyPaused() || g_app.videoPath.empty()){
        if(g_app.player || g_app.hwndVideo){Drop(); TrimWorkingSet();}
        return;
    }
    if(g_app.player){
        if(!IsWindow(g_app.hwndDesktopHost)||!IsWindow(g_app.hwndVideo)||(standby && !IsWindow(backWindow))||
           GetParent(g_app.hwndVideo)!=g_app.hwndDesktopHost){Refresh(); return;}
        if(g_app.mediaReady && ShouldMute()!=lastMute) g_app.player->SetMute(lastMute=ShouldMute());
        PROPVARIANT pos{};
        if(g_app.mediaReady && SUCCEEDED(g_app.player->GetPosition(MFP_POSITIONTYPE_100NS,&pos))
            && pos.hVal.QuadPart!=lastPos){
            lastPos=pos.hVal.QuadPart; stale=0;
            if(++healthy>=10) failures=0;

            // Reclaim cold setup pages only after both players have settled.
            // Never impose a hard cap or trim near the handoff.
            static ULONGLONG nextTrim=0;
            constexpr LONGLONG second=10000000;
            if(primed && standby && !switching && !broken && now>=nextTrim &&
               (pos.vt==VT_I8 || pos.vt==VT_UI8) && lastPos>=2*second && lastPos<6*second &&
               GetMemoryUsageMB()>30.0){
                PROPVARIANT duration{};
                if(SUCCEEDED(g_app.player->GetDuration(MFP_POSITIONTYPE_100NS,&duration)) &&
                   (duration.vt==VT_I8 || duration.vt==VT_UI8) && duration.hVal.QuadPart-lastPos>6*second){
                    TrimWorkingSet();
                    nextTrim=now+15000;
                }
                PropVariantClear(&duration);
            }
        }else ++stale;
        PropVariantClear(&pos);
        if(!broken && stale<10) return;
    }else{
        if(now<retryAt || failures>=3) return;
        if(!Attach()){Drop(); retryAt=now+5000; return;}
        if(LocalVideo(g_app.videoPath) && LoadWallpaperVideo(g_app.videoPath)){
            SetPropW(g_app.hwndTray,L"Players",(HANDLE)(ULONG_PTR)(standby?2:1));
            return;
        }
    }
    Drop();
    retryAt=now+3000*++failures;
    if(failures>=3) ShowBalloon(L"LiteWall",L"Playback stopped. Select another video or choose Reload wallpaper.",NIIF_WARNING);
}

std::wstring BesideApp(LPCWSTR name) {
    return g_app.iniPath.substr(0,g_app.iniPath.find_last_of(L"\\")+1)+name;
}

std::wstring StartupLink() {
    wchar_t folder[MAX_PATH]{};
    if (FAILED(SHGetFolderPathW(nullptr,CSIDL_STARTUP,nullptr,SHGFP_TYPE_CURRENT,folder))) return {};
    return std::wstring(folder)+L"\\LiteWall - CyberByteX-7.lnk";
}

// Run only after a user explicitly selects the sign-in menu item.
void ToggleStartup() {
    auto path=StartupLink();
    if (path.empty()) return;
    bool enabled=PathFileExistsW(path.c_str())!=FALSE;
    if (MessageBoxW(nullptr,enabled ? L"Remove the LiteWall sign-in shortcut?" :
        L"Start this copy of LiteWall each time you sign in to Windows?",
        L"LiteWall",MB_YESNO|MB_DEFBUTTON2)!=IDYES) return;
    if (enabled) {
        if (!DeleteFileW(path.c_str())) ShowBalloon(L"LiteWall",L"Unable to remove the shortcut.",NIIF_WARNING);
        return;
    }
    IShellLinkW* link=nullptr;
    IPersistFile* file=nullptr;
    wchar_t exe[MAX_PATH]{};
    HRESULT hr=CoCreateInstance(CLSID_ShellLink,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&link));
    if (SUCCEEDED(hr)) {
        DWORD len=GetModuleFileNameW(nullptr,exe,MAX_PATH);
        hr=len && len<MAX_PATH ? link->SetPath(exe) : E_FAIL;
        if (SUCCEEDED(hr)) hr=link->SetArguments(L"--startup");
        if (SUCCEEDED(hr)) hr=link->QueryInterface(IID_PPV_ARGS(&file));
        if (SUCCEEDED(hr)) hr=file->Save(path.c_str(),TRUE);
    }
    if (file) file->Release();
    if (link) link->Release();
    if (FAILED(hr)) ShowBalloon(L"LiteWall",L"Unable to create a sign-in shortcut.",NIIF_WARNING);
}

void ShowTrayMenu(HWND hwnd) {
    HMENU menu = CreatePopupMenu();
    if (!menu) return;

    wchar_t statusText[128] = {};
    const wchar_t* stateLabel = L"Playing";
    if (g_app.videoPath.empty()) stateLabel=L"No video selected";
    else if(advanced) stateLabel=L"Advanced color active";
    else if (away||dark||locked||sleeping) stateLabel=L"Energy saving";
    else if (g_app.userPaused)     stateLabel = L"Paused";
    else if (g_app.autoPausedGame) stateLabel = L"Paused (foreground app)";
    else if (g_app.autoPausedBatt) stateLabel = L"Paused (On Battery)";

    else if (!g_app.mediaReady) stateLabel=failures>=3?L"Check video or retry":L"Waiting for playback";
    swprintf_s(statusText, L"LiteWall  |  %s  |  %.1f MB RAM", stateLabel, GetMemoryUsageMB());
    AppendMenuW(menu, MF_STRING | MF_DISABLED | MF_GRAYED, IDM_STATUS_INFO, statusText);
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);

    AppendMenuW(menu, MF_STRING, IDM_OPEN, L"Select Video Wallpaper...");
    if(LocalVideo(BesideApp(L"Tide.mp4"))) AppendMenuW(menu,MF_STRING,1020,L"Play Tide sample");
    AppendMenuW(menu,MF_STRING|(g_app.videoPath.empty()?MF_GRAYED:0),1021,L"Show video in Explorer");
    AppendMenuW(menu, MF_STRING, IDM_PAUSE_RESUME, g_app.userPaused ? L"Resume" : L"Pause");
    AppendMenuW(menu, MF_STRING | (g_app.muted ? MF_CHECKED : 0), IDM_MUTE, L"Mute Audio");
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);

    AppendMenuW(menu, MF_STRING | (g_app.autoPauseGames ? MF_CHECKED : 0), IDM_AUTOPAUSE, L"Auto-Pause in Games");
    AppendMenuW(menu, MF_STRING | (g_app.pauseOnBattery ? MF_CHECKED : 0), IDM_BATTERYPAUSE, L"Pause on Battery");
    auto toggle=[&](int id,bool on,LPCWSTR name){AppendMenuW(menu,MF_STRING|(on?MF_CHECKED:0),id,name);};
    toggle(1016,quiet,L"Mute when another app has focus");
    toggle(1017,pauseColor,L"Stop on HDR or advanced color displays");
    toggle(1010,desktopOnly,L"Pause for any foreground app");
    toggle(1011,idle,L"Stop after 5 minutes idle");
    toggle(1012,smooth,L"Preload next loop (uses more memory)");
    toggle(1013,fill,L"Fill screen (center crop)");
    HMENU screens=CreatePopupMenu();
    AppendMenuW(screens,MF_STRING|(display.empty()?MF_CHECKED:0),1100,L"Follow primary screen");
    choices=Screens();
    int k=1101;
    for(auto& m:choices) AppendMenuW(screens,MF_STRING|(display==m.szDevice?MF_CHECKED:0),k++,m.szDevice);
    AppendMenuW(menu,MF_POPUP,(UINT_PTR)screens,L"Display");
    AppendMenuW(menu,MF_STRING,1014,L"Reload wallpaper");
    toggle(1022,PathFileExistsW(StartupLink().c_str())!=FALSE,L"Start with Windows");
    AppendMenuW(menu,MF_STRING,1023,L"Quick help");
    AppendMenuW(menu,MF_STRING,1015,L"Reset preferences...");
    AppendMenuW(menu, MF_STRING, IDM_TRIM_RAM, L"Trim RAM Now");
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);

    AppendMenuW(menu, MF_STRING, IDM_EXIT, L"Exit LiteWall");

    POINT pt{};
    GetCursorPos(&pt);
    SetForegroundWindow(hwnd);
    TrackPopupMenu(menu, TPM_RIGHTBUTTON | TPM_BOTTOMALIGN, pt.x, pt.y, 0, hwnd, nullptr);
    DestroyMenu(menu);
}

LRESULT CALLBACK VideoWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_PAINT: {
        PAINTSTRUCT ps{};
        HDC hdc = BeginPaint(hwnd, &ps);
        if (hwnd == backWindow && standby) {
            standby->UpdateVideo();
        } else if (g_app.player && g_app.mediaReady) {
            g_app.player->UpdateVideo();
        } else {
            HBRUSH black = static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
            FillRect(hdc, &ps.rcPaint, black);
        }
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_SIZE:
        if (g_app.player) {
            g_app.player->UpdateVideo();
        }
        return 0;
    case WM_ERASEBKGND:
        return 1;
    default:
        return DefWindowProcW(hwnd, msg, wParam, lParam);
    }
}

LRESULT CALLBACK TrayWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if(taskbar && msg==taskbar){
        g_app.nid.uFlags=NIF_ICON|NIF_MESSAGE|NIF_TIP;
        Shell_NotifyIconW(NIM_ADD,&g_app.nid);
        Refresh(); return 0;
    }
    switch (msg) {
    case WM_TIMER:
        if(wParam==TIMER_MONITOR_ID) Monitor();
        return 0;
    case WM_WTSSESSION_CHANGE:
        if(wParam==WTS_SESSION_LOCK || wParam==WTS_SESSION_UNLOCK){
            locked=wParam==WTS_SESSION_LOCK; Refresh();
        }
        return 0;
    case WM_POWERBROADCAST:
        if(wParam==PBT_APMSUSPEND) sleeping=true;
        if(wParam==PBT_APMRESUMEAUTOMATIC || wParam==PBT_APMRESUMESUSPEND) sleeping=dark=false;
        if(wParam==PBT_POWERSETTINGCHANGE && lParam){
            auto p=(POWERBROADCAST_SETTING*)lParam;
            if(p->PowerSetting==GUID_CONSOLE_DISPLAY_STATE && p->DataLength>=4) dark=p->Data[0]==0;
        }
        if(wParam==PBT_APMPOWERSTATUSCHANGE) Monitor(); else Refresh();
        return TRUE;
    case WM_TRAYICON:
        if (lParam == WM_RBUTTONUP || lParam == WM_CONTEXTMENU) {
            ShowTrayMenu(hwnd);
        } else if (lParam == WM_LBUTTONDBLCLK) {
            g_app.userPaused = !g_app.userPaused;
            SyncPlaybackState();
        }
        return 0;

    case WM_COMMAND:
        if(LOWORD(wParam)>=1100 && LOWORD(wParam)<=1100+choices.size()){
            display=LOWORD(wParam)==1100?L"":choices[LOWORD(wParam)-1101].szDevice;
            SaveConfig(); Refresh(); return 0;
        }
        switch (LOWORD(wParam)) {
        case 1020: {
            auto sample=BesideApp(L"Tide.mp4");
            if(LocalVideo(sample)){
                g_app.videoPath=sample; g_app.userPaused=false;
                SaveConfig(); Refresh();
            }
            break;
        }
        case 1021: {
            auto id=ILCreateFromPathW(g_app.videoPath.c_str());
            if(id){SHOpenFolderAndSelectItems(id,0,nullptr,0); ILFree(id);}
            else ShowBalloon(L"LiteWall",L"File missing. Select another video.",NIIF_WARNING);
            break;
        }
        case 1022: ToggleStartup(); break;
        case 1023:
            MessageBoxW(nullptr,L"Right-click the wave icon to choose a video or change settings.\n"
                L"Double-click it to pause or resume. Use a local H.264 MP4 for best compatibility.\n\n"
                L"If the desktop looks still, check the status at the top of the menu. Battery power or a fullscreen app can stop playback.\n\n"
                L"Choose Exit LiteWall before updating or uninstalling.",
                L"LiteWall 1.1 | Quick help",MB_OK|MB_ICONINFORMATION);
            break;
        case 1016: quiet=!quiet; SaveConfig(); Monitor(); break;
        case 1017: pauseColor=!pauseColor; SaveConfig(); Monitor(); break;
        case 1010: desktopOnly=!desktopOnly; SaveConfig(); Monitor(); break;
        case 1011: idle=!idle; SaveConfig(); Monitor(); break;
        case 1012: smooth=!smooth; SaveConfig(); Refresh(); break;
        case 1013: fill=!fill; SaveConfig(); Refresh(); break;
        case 1014: Refresh(); break;
        case 1015:
            if(MessageBoxW(nullptr,L"Restore default options and keep your video?",L"LiteWall",MB_YESNO|MB_DEFBUTTON2)==IDYES){
                smooth=g_app.muted=g_app.autoPauseGames=g_app.pauseOnBattery=true;
                quiet=true; pauseColor=idle=desktopOnly=fill=g_app.userPaused=false; display.clear();
                SaveConfig(); Refresh();
            }
            break;
        case IDM_OPEN: {
            static bool selecting = false;
            if (selecting) {
                HWND picker = FindWindowW(L"#32770", L"Select Live Wallpaper Video");
                if (picker) {
                    ShowWindow(picker, SW_RESTORE);
                    SetForegroundWindow(picker);
                }
                return 0;
            }
            selecting = true;
            std::wstring chosen = PromptForVideoFile(nullptr);
            selecting = false;
            if (!chosen.empty()) {
                g_app.userPaused = false;
                if(LocalVideo(chosen)){g_app.videoPath=chosen; SaveConfig(); Refresh();}
                else ShowBalloon(L"LiteWall",L"Select a local video file.",NIIF_WARNING);
            }
            break;
        }
        case IDM_PAUSE_RESUME:
            g_app.userPaused = !g_app.userPaused;
            SyncPlaybackState();
            break;
        case IDM_MUTE:
            g_app.muted = !g_app.muted;
            if (g_app.player) g_app.player->SetMute(lastMute=ShouldMute());
            SaveConfig();
            break;
        case IDM_AUTOPAUSE:
            g_app.autoPauseGames = !g_app.autoPauseGames;
            SaveConfig();
            break;
        case IDM_BATTERYPAUSE:
            g_app.pauseOnBattery = !g_app.pauseOnBattery;
            SaveConfig();
            break;
        case IDM_TRIM_RAM:
            TrimWorkingSet();
            break;
        case IDM_EXIT:
            DestroyWindow(hwnd);
            break;
        }
        return 0;

    case WM_DISPLAYCHANGE:
        Refresh(); return 0;
    case WM_DESTROY:
        KillTimer(hwnd, TIMER_MONITOR_ID);
        WTSUnRegisterSessionNotification(hwnd);
        if(power) UnregisterPowerSettingNotification(power);
        RemovePropW(hwnd,L"LoopRequest");
        RemovePropW(hwnd,L"LoopStart");
        Shell_NotifyIconW(NIM_DELETE, &g_app.nid);
        ShutdownPlayer();
        if (backWindow) DestroyWindow(backWindow);
        if (g_app.hwndVideo) {
            DestroyWindow(g_app.hwndVideo);
            g_app.hwndVideo = nullptr;
        }
        PostQuitMessage(0);
        return 0;

    default:
        return DefWindowProcW(hwnd, msg, wParam, lParam);
    }
}

} // namespace

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR lpCmdLine, int) {
    SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_SYSTEM32);
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    const bool startup=lpCmdLine && !wcscmp(lpCmdLine,L"--startup");
    HANDLE mutex = CreateMutexW(nullptr, TRUE, kMutexName);
    if (!mutex) return 1;
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        HWND existing = FindWindowW(kAppClassName, L"LiteWall");
        if (existing && !startup) {
            DWORD pid = 0;
            GetWindowThreadProcessId(existing, &pid);
            AllowSetForegroundWindow(pid);
            PostMessageW(existing, WM_COMMAND, IDM_OPEN, 0);
        }
        if (mutex) CloseHandle(mutex);
        return 0;
    }

    if (FAILED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE))) {
        if (mutex) CloseHandle(mutex);
        return 1;
    }

    InitIniPath();
    LoadConfig();
    if(g_app.videoPath.empty() && LocalVideo(BesideApp(L"Tide.mp4")))
        g_app.videoPath=BesideApp(L"Tide.mp4");

    // Support command-line video path: litewall.exe "C:\path\to\loop.mp4"
    int argc = 0;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (argv && argc >= 2 && LocalVideo(argv[1])) {
        g_app.videoPath = argv[1];
    }
    if (argv) LocalFree(argv);

    WNDCLASSEXW wcTray{};
    wcTray.cbSize        = sizeof(wcTray);
    wcTray.hIcon = LoadIconW(hInstance, MAKEINTRESOURCEW(101));
    wcTray.lpfnWndProc   = TrayWndProc;
    wcTray.hInstance     = hInstance;
    wcTray.lpszClassName = kAppClassName;
    RegisterClassExW(&wcTray);

    WNDCLASSEXW wcVid{};
    wcVid.cbSize        = sizeof(wcVid);
    wcVid.lpfnWndProc   = VideoWndProc;
    wcVid.hInstance     = hInstance;
    wcVid.lpszClassName = kVideoClassName;
    wcVid.hbrBackground = static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
    RegisterClassExW(&wcVid);

    g_app.hwndTray = CreateWindowExW(
        0, kAppClassName, L"LiteWall", 0,
        0, 0, 0, 0, nullptr, nullptr, hInstance, nullptr
    );
    if (!g_app.hwndTray) {
        CoUninitialize();
        if (mutex) CloseHandle(mutex);
        return 1;
    }

    taskbar=RegisterWindowMessageW(L"TaskbarCreated");
    WTSRegisterSessionNotification(g_app.hwndTray,NOTIFY_FOR_THIS_SESSION);
    power=RegisterPowerSettingNotification(g_app.hwndTray,&GUID_CONSOLE_DISPLAY_STATE,DEVICE_NOTIFY_WINDOW_HANDLE);
    // Add system tray icon
    g_app.nid.cbSize           = sizeof(g_app.nid);
    g_app.nid.hWnd             = g_app.hwndTray;
    g_app.nid.uID              = 1;
    g_app.nid.uFlags           = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    g_app.nid.uCallbackMessage = WM_TRAYICON;
    g_app.nid.hIcon            = static_cast<HICON>(LoadImageW(hInstance, MAKEINTRESOURCEW(101), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_SHARED));
    wcsncpy_s(g_app.nid.szTip, L"LiteWall - Low-RAM Live Wallpaper", _TRUNCATE);
    Shell_NotifyIconW(NIM_ADD, &g_app.nid);

    // Start auto-pause monitor (gaming / battery)
    SetTimer(g_app.hwndTray, TIMER_MONITOR_ID, MONITOR_INTERVAL, nullptr);

    if (LocalVideo(g_app.videoPath)) {
        SaveConfig(); Monitor();
    } else {
        g_app.videoPath.clear();
        if(!startup) PostMessageW(g_app.hwndTray, WM_COMMAND, IDM_OPEN, 0);
    }

    TrimWorkingSet();

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    CoUninitialize();
    if (mutex) CloseHandle(mutex);
    return static_cast<int>(msg.wParam);
}
