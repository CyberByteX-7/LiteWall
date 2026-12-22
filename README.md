<div align="center">
<img src="assets/icon.png" width="80" alt="LiteWall">

# LiteWall

**Play a local video behind your Windows desktop icons. Open a fullscreen game and LiteWall releases both video players.**

[**Download LiteWall.exe**](https://github.com/CyberByteX-7/LiteWall/releases/latest/download/LiteWall.exe) · [Sample wallpaper](https://github.com/CyberByteX-7/LiteWall/releases/latest/download/Tide.mp4) · [Release notes and checksums](https://github.com/CyberByteX-7/LiteWall/releases/latest)

Windows 10 / 11 x64 · Portable · Native C++ · No account or installer

<img src="assets/tide.webp" width="800" alt="Tide sample wallpaper with overlapping turquoise, blue and violet waves">

*Tide, an eight-second loop included in the release. Preview shows the video alone.*

</div>

## Try it in a minute

1. Save **LiteWall.exe** in a writable folder. For a first test, download **Tide.mp4** above.
2. Run LiteWall and choose the video. Windows Media Foundation handles playback. H.264 MP4 is a good starting point.
3. Find the blue wave icon in the system tray, including the hidden icons menu. **Right-click** for settings or **double-click** to pause and resume. Run the EXE again to choose another video.

The executable is unsigned. Check its [SHA-256](https://github.com/CyberByteX-7/LiteWall/releases/latest/download/SHA256SUMS.txt) with `Get-FileHash .\LiteWall.exe` or build from source. Settings live in `litewall.ini` beside the EXE.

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

## Measurements from one Windows PC

With a 20-second 1080p30 clip and preloading on, the working set averaged **20.5 MiB** across 130 samples over 65 seconds and peaked at **75.5 MiB**. Private commit was about **191 MiB** at the end. LiteWall asks Windows to trim the working set during playback, which can cause pages to be read back later. These figures don't measure VRAM or guarantee a memory cap.

Three player handoffs measured 0–16 ms from the play request to its callback. That measures player events, not actual frame presentation. A separate fullscreen test window triggered player teardown and recovery. Game FPS, GPU power and anti-cheat compatibility haven't been benchmarked.

## Build locally

Install Visual Studio Build Tools with **Desktop development with C++** and the Windows SDK. From the repository root, run:

```powershell
.\build.bat
```

The build produces `LiteWall.exe` with the tray icon embedded. For optional video conversion, see [Optimize.ps1](GUIDE.md#optional-conversion). The [Tide generator](assets/tide.py) uses Python, NumPy and FFmpeg. These tools aren't needed to run LiteWall.

## Help improve LiteWall

If LiteWall works well on your setup, **star the repo** to help other Windows users find it. If you hit a glitch, [open a playback report](https://github.com/CyberByteX-7/LiteWall/issues/new?template=playback.md) with your display setup and whether Tide reproduces it.
