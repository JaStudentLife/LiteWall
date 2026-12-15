# LiteWall for macOS

Run `./build-mac.sh` with the Xcode command line tools installed on macOS 13 or later. The script builds and ad hoc signs the app for your Mac’s architecture. Run `open build/LiteWall.app` or move the app to Applications before enabling Open at Login.

Choose a local movie (try H.264 MP4), or use Finder’s Open With menu. The play icon in the menu bar controls muted playback on all displays. The last video, eight recent paths, scaling and power preferences persist between launches.

On battery or in Low Power Mode, turn off **Pause on Battery or Low Power Mode** to play. Automatic coverage detection uses AppKit window visibility and can vary with Spaces and overlapping windows. Playback pauses during display sleep and inactive sessions. After 30 seconds paused, LiteWall releases the player item and reveals your existing desktop. It leaves the system wallpaper and lock screen unchanged.

The original Windows files remain in the project root.
