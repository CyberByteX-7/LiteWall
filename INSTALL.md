# Installing LiteWall on Windows

LiteWall runs on 64-bit Windows 10 and 11 with Windows media components. The MSI installs for your Windows account. The portable version runs directly from a folder you choose.

## 1. Pick one download

| [Release file](https://github.com/CyberByteX-7/LiteWall/releases/latest) | Choose it for |
| --- | --- |
| [LiteWall-Setup.msi](https://github.com/CyberByteX-7/LiteWall/releases/latest/download/LiteWall-Setup.msi) | Start menu entry, sample video and removal through Windows Settings |
| [LiteWall.exe](https://github.com/CyberByteX-7/LiteWall/releases/latest/download/LiteWall.exe) | Portable use with your own video |
| [Tide.mp4](https://github.com/CyberByteX-7/LiteWall/releases/latest/download/Tide.mp4) | Optional sample for the portable edition |

The source archives are for developers. The installer already contains the EXE and Tide.

## 2. Check the file

The installer and EXE are unsigned. Windows may show a warning. Confirm the download came from the CyberByteX-7/LiteWall release. To check the file, open PowerShell in its folder and run the matching command.

```powershell
Get-FileHash .\LiteWall-Setup.msi -Algorithm SHA256
Get-FileHash .\LiteWall.exe -Algorithm SHA256
```

Compare the entire hash with the matching filename in [SHA256SUMS.txt](https://github.com/CyberByteX-7/LiteWall/releases/latest/download/SHA256SUMS.txt) for the same release. A match checks the file against the published copy. It does not verify publisher identity. If the hash differs, stop. Do not disable Windows security protections.

## 3. Install and launch

First exit any running copy from its tray menu. For the MSI, open **LiteWall-Setup.msi**, then select **Next → Install → Finish**. Open **Start → LiteWall**. Files are under `%LOCALAPPDATA%\LiteWall`. A fresh installation uses Tide automatically.

For portable use, save the EXE in a writable folder, then double-click it. Select an MP4, or place Tide.mp4 beside the EXE before launching to start with the sample.

## 4. Find the controls

<img src="assets/icon.png" width="48" alt="LiteWall blue wave icon">

Look near the Windows clock. Expand **^** if the icon is hidden. Right-click the wave to open the menu.

- **Select Video Wallpaper…** remembers the file path. Moving the video means you need to select it again.
- **Start with Windows** asks before adding a shortcut in your personal Startup folder. Select it again to remove the shortcut. Only one sign-in shortcut is shared between LiteWall copies.
- **Quick help** explains the controls. The status at the top tells you when playback is paused.
- **Exit LiteWall** closes the tray app and restores your usual desktop.

## Upgrading or switching editions

Exit the old copy first. For a portable update, replace only the EXE in its existing folder. Preserve `litewall.ini` to keep preferences. When switching to the installer, turn off any previous startup shortcut first. Install and select your video again. The MSI doesn't migrate portable preferences. If you manually created a startup shortcut in an older version, remove that shortcut before enabling the new option.

## Troubleshooting

| Symptom | What to try |
| --- | --- |
| Nothing moves | Check for battery, idle and fullscreen pauses. Minimize fullscreen windows on other screens too. |
| Only one video fails | Try **Play Tide sample** and a local 1080p H.264 MP4. Format support depends on Windows codecs. |
| Video appears on the wrong screen | Choose **Display** and then **Reload wallpaper**. |
| No tray icon | Open Start and launch LiteWall, then expand the hidden icons. If startup is blocked by your organization, contact your administrator. |
| Need a fresh start | Exit, rename `litewall.ini` to `litewall.ini.bak` beside the EXE, then launch again. |

## Uninstall

Disable **Start with Windows** if enabled and choose **Exit LiteWall**. For the MSI, open **Settings → Apps → Installed apps** (Windows 10 uses **Apps & features**), search for LiteWall and choose **Uninstall**. The installer removes the bundled Tide file. Keep your own videos outside the installation folder. Preferences may remain beside the former EXE.

For portable use, remove the EXE and its INI if you no longer want the preferences. Keep any videos you still need.

[Playback guide](GUIDE.md) · [Report an issue](https://github.com/CyberByteX-7/LiteWall/issues/new?template=playback.md)
