# TikTok 3DS

A TikTok-style feed for the Nintendo 3DS. Written in C with libctru. No HTML, no web view, no video decoder.

The app opens on a spinning 3D TikTok note, then drops you into a feed you can scroll.

![boot screen](docs/01_boot.png)

## Warning

**Some videos in high quality may not be available.**

The feed changes quality on its own and buffers slowly. That is on purpose: this is a joke about slow connections, and the 3DS cannot decode real TikTok videos anyway.

## Install

Main build: **TikTok3DS.cia**

The QR code is on the project page: <https://wgsgmilo-bit.github.io/tiktok-3ds/>

1. Open FBI on the 3DS, then `Remote Install` -> `Scan QR Code`.
2. Scan the code on that page, or type this address:

   ```
   https://github.com/wsgmilo-bit/tiktok-3ds/releases/latest/download/TikTok3DS.cia
   ```

3. Pick `Install and delete CIA`.

Second build: **TikTok3DS.3dsx**

1. Download `TikTok3DS.3dsx` from the [releases page](https://github.com/wsgmilo-bit/tiktok-3ds/releases).
2. Copy it to `/3ds/` on the SD card.
3. Start it from the Homebrew Launcher.

The build is unsigned. Use a CFW that allows unsigned titles, such as Luma3DS.

## Controls

| Button | Action |
|---|---|
| Up / Down | previous / next video |
| A | comments (read only) |
| X | quality menu (240p, 144p, Auto) |
| Y | about |
| Left / Right | try to like or share: shows "view only" |
| B | back |
| Start | quit |

Likes, comments and shares are numbers on the screen. You cannot post, like or share. The build is a viewer, not a client.

One clip loads at a time. The screen shows "Loading video N of M" and starts when the clip is ready.

## What is inside

- `source/main.c`: libctru entry point, screen buffers, the sideways framebuffer copy, input, audio triggers.
- `source/app.c`: feed data, the simulated network, every screen.
- `source/draw.c`: software drawing (rects, circles, text, icons).
- `source/logo3d.c`: software 3D rasteriser for the extruded note, with a depth buffer.
- `source/sound.c`: small synthesiser. It builds the start-up chime and the click sounds at boot, so there are no audio files to load. Sound is skipped when the app has no audio service.
- `tools/gen_assets.py`: cuts the note outline, writes the icons, the banner image, the banner sound, the 3D mesh and the font table.
- `tools/make_rsf.sh`: writes the makerom description, including the audio service the app needs.
- `tools/preview.c`: runs the same app code on a PC and writes PPM frames. That is how the screenshots were made.

Video "playback" is a set of animated scenes drawn by the CPU, one per post. Real clips are not downloaded or decoded.

The simulated connection runs at about 205 kbps. A 240p stream needs 340 kbps, so the buffer drains. Auto quality drops to 144p to keep playing, then climbs back to 240p, then drops again.

If the app stops, it writes the last start-up step to `/3ds/TikTok3DS-log.txt` on the SD card.

## Build

You need devkitPro with devkitARM and libctru, plus `makerom`, `bannertool` and `smdhtool`.

```
export DEVKITPRO=/opt/devkitpro
export DEVKITARM=$DEVKITPRO/devkitARM
export PATH=$DEVKITARM/bin:$DEVKITPRO/tools/bin:$PATH
make            # TikTok3DS.3dsx and TikTok3DS.cia
make 3dsx       # Homebrew Launcher build only
make cia        # installable build only
```

The art is generated: `make` runs `tools/gen_assets.py` if `source/logo_mesh.h` is missing. That script needs Python 3 with `pillow`, `numpy`, `opencv-python-headless` and `mapbox_earcut`. It also needs network access the first time, to fetch the note outline and the 8x8 font.

GitHub Actions builds both files on every push and attaches them to the release.

Preview on a PC:

```
gcc -o build/preview tools/preview.c source/app.c source/draw.c source/logo3d.c -lm
./build/preview shots out/shots
```

## Credits

- **wsgmilo-bit** - app, design, build: <https://github.com/wsgmilo-bit>
- devkitPro and libctru - toolchain and 3DS library
- makerom by 3DSGuy, bannertool by Steveice10 (built from the carstene1ns CMake port), 3dstool by dnasdw
- font8x8 by Daniel Hepper / Marcel Sondaar, public domain
- TikTok note outline from simple-icons
- 3D app icon: the note shape is extruded from the same outline as the SMDH icon, and the CIA banner carries the start-up jingle

Not affiliated with TikTok or ByteDance. TikTok is a trademark of its owner. This is a fan project for homebrew hardware.
