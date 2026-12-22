<div align="center">
<img src="assets/icon.png" width="80" alt="LiteWall">

# LiteWall

**Play a local video behind your Windows desktop icons. Open a fullscreen game and LiteWall releases both video players.**

[**Download Windows installer**](https://github.com/CyberByteX-7/LiteWall/releases/latest/download/LiteWall-Setup.msi) · [Portable EXE](https://github.com/CyberByteX-7/LiteWall/releases/latest/download/LiteWall.exe) · [All downloads](https://github.com/CyberByteX-7/LiteWall/releases/latest)

Windows 10 / 11 x64 · Native C++ · No account required

<img src="assets/tide.webp" width="800" alt="Tide sample wallpaper with overlapping turquoise, blue and violet waves">

*Tide is an eight-second looping wallpaper. It's included in the installer.*

</div>

## Install LiteWall

**New here? Choose [LiteWall-Setup.msi](https://github.com/CyberByteX-7/LiteWall/releases/latest/download/LiteWall-Setup.msi).** It includes the app and sample video. You don't need the source ZIP, Visual Studio or FFmpeg.

1. Close any previous copy by right-clicking the LiteWall wave near the clock and choosing **Exit LiteWall**.
2. Double-click **LiteWall-Setup.msi** in Downloads. Choose **Next**, **Install**, then **Finish**.
3. Open **Start**, search for **LiteWall** and launch it. On a fresh install, Tide starts behind your desktop icons when playback is allowed.
4. Click **^** by the clock, right-click the blue wave and choose **Select Video Wallpaper…**. Pick a local MP4. Keep the file where it is so LiteWall can find it next time.

**No window appeared?** LiteWall lives in the system tray. Check the status at the top of its right-click menu. On a laptop, plug in the charger or uncheck **Pause on Battery**. Minimize fullscreen apps to resume playback.

**Prefer a portable app?** Save [LiteWall.exe](https://github.com/CyberByteX-7/LiteWall/releases/latest/download/LiteWall.exe) in its own writable folder. Run it to choose a local video. Optionally put [Tide.mp4](https://github.com/CyberByteX-7/LiteWall/releases/latest/download/Tide.mp4) beside it for sample playback. Use one edition at a time.

Both downloads are unsigned. [Verify a download, upgrade from 1.0 or uninstall](INSTALL.md).

## New in 1.1

| Tray command | What it does |
| --- | --- |
| **Start with Windows** | Launches LiteWall at sign-in after you confirm. Off by default. |
| **Play Tide sample** | Switches to the included wallpaper when Tide.mp4 is present. |
| **Show video in Explorer** | Opens the folder and selects the current file. |
| **Quick help** | Shows controls and tips even when you're offline. |

Double-click the tray icon to pause or resume. Run LiteWall again to open the file picker.


## What changes when you open a game?

LiteWall checks for fullscreen windows about once a second. When it detects one, it unloads the players and leaves the tray app running. Your ordinary wallpaper shows underneath. Playback restarts from the beginning when the fullscreen window closes or minimizes. A fullscreen app on another display can also keep playback stopped.

| If you want to… | In the tray menu |
| --- | --- |
| Play a windowed game or take a call | Enable **Pause for any foreground app** |
| Smooth out restarts | Leave **Preload next loop** on. The next player prepares the first frame while the current video plays. |
| Use one player | Disable preloading. Restarts may be more noticeable. |
| Save laptop power | Leave **Pause on Battery** on or enable **Stop after 5 minutes idle** |
| Avoid stretching | Keep the default fit or use **Fill screen** to crop from the center |
| Move the wallpaper | Choose one screen under **Display** |

Audio starts muted. LiteWall uses Win32 and MFPlay in one process, with no embedded browser or downloaded player. [Full guide and troubleshooting](GUIDE.md)

## Measurements from one Windows PC (v1.0)

With a 20-second 1080p30 clip and preloading on, the working set averaged **20.5 MiB** across 130 samples over 65 seconds and peaked at **75.5 MiB**. Private commit was about **191 MiB** at the end. LiteWall asks Windows to trim the working set during playback, which can cause pages to be read back later. These figures don't measure VRAM or guarantee a memory cap.

Three player handoffs measured 0–16 ms from the play request to its callback. That measures player events, not actual frame presentation. A separate fullscreen test window triggered player teardown and recovery. Game FPS, GPU power and anti-cheat compatibility haven't been benchmarked.

## Build locally

Install Visual Studio Build Tools with **Desktop development with C++** and the Windows SDK. From the repository root, run:

```powershell
.\build.bat
```

The build produces `LiteWall.exe` with the tray icon embedded. For optional video conversion, see [Optimize.ps1](GUIDE.md#optional-conversion). The [Tide generator](assets/tide.py) uses Python, NumPy and FFmpeg. These tools aren't needed to run LiteWall.

To build the MSI, put the [released Tide.mp4](https://github.com/CyberByteX-7/LiteWall/releases/download/v1.1.0/Tide.mp4) in `assets`, add WiX 3.14.1 binaries to PATH and run `.\package.bat`. It builds the EXE first and embeds both files in the installer.

## Help improve LiteWall

If LiteWall works well on your setup, **star the repo** to help other Windows users find it. If you hit a glitch, [open a playback report](https://github.com/CyberByteX-7/LiteWall/issues/new?template=playback.md) with your display setup and whether Tide reproduces it.
