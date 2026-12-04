# Philly Arcade for 3DS

Flappy Philly, Philly Stack and Philly Sweeper rebuilt natively for the New 3DS: real 3D on the top screen
(stereoscopic with the 3D slider), touch controls on the bottom screen, tilt-to-look camera, C-stick look,
chiptune menu music, and full settings for every game. Written in C on citro3d.

## Get the game (GitHub builds it for you)
1. Make a new repository on GitHub (private is fine).
2. Upload everything in this folder, **including the `.github` folder** (it holds the build instructions).
   If the upload skips `.github`, use **Add file > Create new file**, name it `.github/workflows/build.yml`
   and paste in the contents of that file.
3. Open the **Actions** tab. The build takes about two minutes.
4. When it's done, open **Releases** on the repo page. Download `PhillyArcade.cia` (and `PhillyArcade.3dsx`).

Every push builds a new release.

## Install
- **.cia (Home Menu icon):** copy it to the SD card, then install it with FBI (SD > pick the file > Install CIA).
  FBI can also install it straight from the release link: Remote Install > Scan QR code.
- **.3dsx:** copy it to `SD:/3ds/` and open it from the Homebrew Launcher.

Sound needs the DSP firmware dumped once (run DSP1). Saves go to `SD:/3ds/PhillyArcade/save.ini`.

## Controls
- Menus: D-pad or touch, A to pick, B to go back. ZL/ZR change the color theme anywhere.
- Flappy Philly: A, B, X, Up or tap to flap. L/R change color.
- Philly Stack: A, B, X, Down or tap to drop.
- Philly Sweeper: tap a square (or D-pad + A). Y or X marks an X; hold L/R while tapping, or use the FLAG button, to mark by touch.
- START pauses (resume, restart, settings, quit). SELECT goes back to the menu.
- Tilt the 3DS or use the C-stick to look around. Raise the 3D slider for depth.

## Settings
- System: color theme, sound volume, music volume, 3D depth, tilt camera (off / on / inverted), C-stick look, screen shake, callouts.
- Flappy: game speed, power-ups, X columns, moving columns, upside-down sections, close calls, speed-up.
- Stack: block speed, bonus rows, trick blocks, ghost rows, grow back, tower camera (still / sway / orbit).
- Sweeper: board size, number of X's, stars, flags, quick clear, level up.
- Plus reset best scores and reset settings.

## Building yourself
Install devkitPro with the `3ds-dev` group, then `make` (and `make cia` with makerom and bannertool on your PATH).

`pc/platform_pc.c` is a test harness that runs the same game code on a PC and renders screenshots:
`gcc -O2 -o arcade source/*.c pc/platform_pc.c -lm`.
