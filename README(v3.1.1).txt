====================================================================
SUPERSHOW v3.1.1 STABLE - CHRONOLOGICAL MEDIA SLIDESHOW FOR WINDOWS
====================================================================

OVERVIEW
SuperShow scans a selected master folder and its subfolders, sorts
photos and videos by capture/encoded date when available, and falls
back to each file's last-write time. Audio files are collected into a
separate background-music playlist.

INSTALLATION & QUICK START
1. Run the SuperShow installer and follow the on-screen prompts.
2. Launch SuperShow from your Desktop shortcut or Start Menu.
3. On the main screen, select Choose Media Folder (or press [O]).
   SuperShow does not remember the selected folder between launches.
4. Supported media is scanned and chronological playback begins.

CONTROLS
Use the Tools dropdown at the top of the window to access the controls.
Keyboard shortcuts remain available:
[O]           Select a Master Media Folder
[Space]       Pause or resume playback
[Right Arrow] Next item
[Left Arrow]  Previous item
[B]           Toggle background music
[G]           Jump to a year
[R]           Toggle reverse chronological order
[S]           Toggle shuffle mode
[+] / [-]     Change photo duration by one second
[I]           Show or hide seasonal lights and overlays
[W]           Toggle Party Mode uploads
[U]           Check the published version and open Releases if newer
[F11]         Toggle fullscreen
[Esc]         Exit SuperShow

PLAYBACK DISPLAY
- The bottom information strip shows the media's extracted date and
  its position in the scanned photo/video playlist (current / total).
- Photos are displayed slightly inset with high-quality scaling and
  phone-photo orientation correction. Changes use a smooth left-to-right
  wipe.
- The slideshow count covers photos and videos; audio is tracked
  separately as background music.

PARTY MODE
1. Press [W] to start the local upload server.
2. Scan the displayed QR code from a device on the same Wi-Fi network.
3. Upload supported photos or videos, optionally with a caption.
4. New media is queued after the currently displayed item. Uploads are
   stored in a SuperShow_PartyUploads folder in the selected master
   folder.

SUPPORTED FILE FORMATS
Photos: .JPG, .JPEG, .PNG, .BMP, .HEIC, .HEIF, .WEBP, .GIF
Videos: .MP4, .MOV, .AVI, .MKV, .WMV
Audio:  .MP3, .WAV, .M4A
HEIC, HEIF, and WEBP photos are converted through bundled FFmpeg.

UPDATES
Press [U] to check the published version.txt file. If a newer version
has a direct HTTPS installer URL, SuperShow asks before downloading,
then launches the installer after safely closing and relaunches the app.
If no direct installer URL is published, SuperShow offers to open the
GitHub Releases page instead.

The metadata accepts a version=3.2.0.0 line and an optional
url=https://.../SuperShow-Setup.exe line. The URL must point directly to
an HTTPS .exe installer.

SYSTEM REQUIREMENTS & NOTES
- Windows 10 or Windows 11 (64-bit).
- Network access is needed for update checks and Party Mode uploads.
- FFmpeg and FFplay are bundled components required for image
  conversion and video playback. Do not remove them from the install
  directory.
- Screen sleep is prevented while the slideshow is playing.
- To uninstall, open Windows Settings > Apps > Installed apps, find
  SuperShow, and select Uninstall.

LICENSE
By installing or running SuperShow, you agree to the terms in
License.txt.
