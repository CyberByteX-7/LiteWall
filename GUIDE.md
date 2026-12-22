# LiteWall for Windows x64

[Install or upgrade LiteWall](INSTALL.md). Start the app from the Start menu or run your portable EXE. If Tide.mp4 is present, a fresh copy opens with the sample. The tray icon has a white play symbol over a blue wave. Right-click for options, double-click to stop or restart playback. Launch again to open the picker. Exit from the tray before replacing the EXE.

## Performance and playback

* Keep Auto-Pause in Games and Pause on Battery enabled. Once per second LiteWall checks Windows notification state and visible windows against their monitor bounds. A fullscreen app left open behind other windows can keep playback stopped until minimized. Some overlays and smaller windows can escape detection. Try **Pause for any foreground app** for windowed games, calls and work. Manual Pause works independently.
* Stopping releases both players and restores the ordinary Windows wallpaper. Resuming starts at the beginning. The tray process stays alive. Trim RAM Now requests working set eviction and can increase paging. It does not free GPU resources.
* Preload next loop keeps a second, paused player in the same process. Disable it to save resources at the cost of a possible restart hitch. Source clips still need matching endpoints.
* Playback stops for screen off, lock, sleep and detected screen savers. Optionally stop after five minutes idle. A static Windows background may still show, so use a dark background and display sleep for OLED.
* Audio starts muted. If you unmute it, the extra focus rule mutes it again while another app has focus. Detection can take a second. Leave Mute Audio on for silence during background calls.
* Display selects one screen. If unavailable, LiteWall falls back to primary. Windows can renumber devices after docking. Default fit preserves the whole image. Fill crops centrally. Advanced color stop is optional and applies if any active output reports advanced color. It does not tone-map or control VRR.
* Reload wallpaper rebuilds the playback windows. A progress check retries stalled media up to three times. Explorer restart, power and display notifications trigger reattachment. If the desktop host is unavailable the app waits. Reset preferences keeps the selected path. For a clean start exit and rename litewall.ini.

## Optional conversion

Optimize.ps1 requires FFmpeg on PATH. Run the following from PowerShell in the source directory using an SDR video. It creates a separate silent H.264 file capped at 1920 by 1080 and 30 fps. It refuses to overwrite existing files. Choose the new file in LiteWall. Do not use this helper to convert HDR footage.

    .\Optimize.ps1 -Video "C:\Videos\loop.mp4"

## Sharing and building

Only LiteWall.exe is required on compatible Windows 10/11 x64 PCs with Windows media components. The EXE contains the icon. Do not distribute personal videos or the INI with the program. There is no browser, updater, account, ad service or external player. Use trusted local video files. Extension filtering does not validate content. The binary is unsigned.

Build with build.bat and MSVC x64 plus Windows SDK. Run from an x64 Native Tools prompt if automatic detection fails. To roll back, exit the tray app and restore the saved EXE and INI together. Desktop embedding depends on Explorer behavior and can change after Windows updates.

Smooth mode targets a working set near 30 MiB by trimming only when the next player is ready and the transition is more than six seconds away. Startup, private commit and GPU usage can exceed this target.
