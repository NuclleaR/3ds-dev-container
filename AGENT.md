# AGENT.md

Instructions for coding agents, both in this repo and in 3DS projects that use it.
`CLAUDE.md` is a link to this file.

## What this repo is

A container image for Nintendo 3DS homebrew, for podman and docker. It holds the whole toolchain and an
emulator, so building and checking a 3DS app needs nothing installed on the machine apart from the
container engine, and needs no monitor.

- `container/Containerfile`: the image. The toolchain comes from the official devkitPro image (devkitARM,
  libctru, citro2d/3d, portlibs). makerom and Azahar are downloaded with pinned versions and SHA-256
  sums. Debian trixie, because Debian 12 in the devkitPro image is too old for makerom and Azahar.
- `container/3ds-shot`: runs an app in Azahar on a virtual display (Xvfb), presses keys, taps the touch
  screen and takes screenshots.
- `container/3ds-sheet`: puts a folder of screenshots on one labelled contact sheet.
- `container/magick-pixel`: prints the colour of one pixel of a PNG, for tests.
- `bin/3ds`: runs a command in the container with the current folder mounted at `/work`.
- `examples/hello-citro2d`: the smallest app, and what the smoke test runs.
- `tests/wrapper.sh`: checks `bin/3ds` against fake engines; `tests/smoke.sh`: builds the example,
  runs it in Azahar and checks pixels, the burst, the sheet and the SD card.

## Build

Run everything through `bin/3ds` from the project's folder. The container sees only that folder, so
every input and output must be under it. `/tmp` on the host is not visible inside.

```sh
~/dev/3ds-dev-container/bin/3ds make
~/dev/3ds-dev-container/bin/3ds cmake --preset 3ds && ~/dev/3ds-dev-container/bin/3ds cmake --build build
```

`$DEVKITPRO` and `$DEVKITARM` are set, and the devkitARM tools are on `PATH`. devkitPro's CMake
toolchain is `$DEVKITPRO/cmake/3DS.cmake`.

## Run the emulator

```sh
bin/3ds 3ds-shot <app.3dsx> <step>...
```

| Step | Does |
| --- | --- |
| `shot:FILE.png` | saves both screens, 400×480: top screen at 0,0; bottom screen at 40,240 |
| `key:NAME` | presses A B X Y L R ZL ZR START SELECT, UP DOWN LEFT RIGHT (d-pad), CUP CDOWN CLEFT CRIGHT (circle pad) |
| `tap:X,Y` | touches the bottom screen, X 0–319, Y 0–239 |
| `wait:SECONDS` | lets the app run |
| `burst:N:SECONDS:DIR` | N screenshots SECONDS apart, as `DIR/1.png` … `DIR/N.png` (padded, so they sort) |

- Each run gets a fresh, throwaway emulator profile, and stops only the emulator it started. Your own
  Azahar and desktop are never touched.
- `BOOT_WAIT` (default 3) is the number of seconds between the app starting and the first step.
- `SDMC=build/emu/sd bin/3ds 3ds-shot …` uses that folder as the SD card (`sdmc:/`). Put test files there
  before the run, and read what the app wrote after it. Without `SDMC` the SD card is empty and is thrown
  away.
- `bin/3ds 3ds-sheet DIR sheet.png [columns]` makes one picture of a burst. Look at it rather than at
  one shot.
- `bin/3ds magick-pixel FILE.png X Y` prints `RRGGBB`, for checks in scripts.

## Test a change on screen

Every change that is visible on the screen is checked in the emulator before it is called done. A build
that compiles is not a check.

1. **Scripted input is the reliable way.** `key:` and `tap:` go through a virtual keyboard and mouse, and
   their timing depends on how fast the emulator runs, which can be 30 or 60 frames a second. For a
   scenario of more than a press or two, compile the input into a test build. Count it in frames, not
   seconds.
2. **Never put scripted input into the project's own sources.** Copy the tracked files to a folder under
   the project that git ignores, for example `build/emu/src`, and change the copy:

   ```sh
   mkdir -p build/emu/src
   git ls-files -z | rsync -a --from0 --files-from=- ./ build/emu/src/
   ```

   New files must be known to git first (`git add -N <file>`).
3. In the copy, replace what the app reads from `hidKeysDown()` (and the touch position) with a list of
   steps. For example, where input is read:

   ```cpp
   struct Step { u32 key; int tap_x = -1; int tap_y = -1; int wait = 45; };   // wait: frames
   static constexpr Step kSteps[] = { {KEY_A}, {KEY_DOWN}, {0, 160, 90}, {KEY_START} };
   static int frame = 0, next_frame = 120;
   static std::size_t step = 0;
   u32 down = 0;
   if (++frame >= next_frame && step < std::size(kSteps)) {
       const Step& now = kSteps[step++];
       next_frame = frame + now.wait;
       down = now.key;
       if (now.tap_y >= 0) { down |= KEY_TOUCH; /* and report now.tap_x, now.tap_y as the touch */ }
   }
   ```

4. Build the copy from the project root, so the container sees both the copy and the output, then
   record it:

   ```sh
   bin/3ds make -C build/emu/src            # or: bin/3ds cmake -S build/emu/src -B build/emu/build …
   SDMC=build/emu/sd bin/3ds 3ds-shot build/emu/src/build/app.3dsx burst:40:0.3:build/emu/shots
   bin/3ds 3ds-sheet build/emu/shots build/emu/sheet.png
   ```

5. Look at the sheet and at the files in `build/emu/sd`. **Check that the scenario reached its end**, for
   example its last screen or a file it writes, before you call it passed. A scenario that stopped half
   way looks fine in the first shots.

## What the emulator cannot show

Check these on a real console:

- Azahar replaces the system font with its own, which lacks some letters (the Cyrillic "і", for
  example). Ship a font with the app (`mkbcfnt`) or check system-font text on the console.
- No hidden files on the SD card, and a made-up amount of free space.
- Timing and speed: the emulator is not a measure of performance, least of all of an Old 3DS.

## Working on this repo

- Tools come from `mise.toml`. `mise run check` lints (shellcheck, actionlint), `mise run test` runs
  `tests/wrapper.sh` and then `tests/smoke.sh`. `mise run image` rebuilds `localhost/3ds-dev`, which
  `bin/3ds` then prefers over the published image.
- Every change in behaviour comes with a test that fails without it. Behaviour of `bin/3ds` is tested
  with fake engines in `tests/wrapper.sh`. Behaviour of the scripts inside the image is tested in
  `tests/smoke.sh`, in the real emulator.
- Both engines matter: test locally with podman, and CI tests with docker. Rootless podman maps root in
  the container to the caller; docker gets `--user` from `bin/3ds`, so nothing in the image may assume
  it runs as root.
- When a downloaded version changes in the Containerfile, change its SHA-256 as well.
- CI (`.github/workflows/ci.yml`) builds the image, runs the tests with docker, and on `main` pushes the
  tested image to `ghcr.io/nucllear/3ds-dev` as `latest` and `sha-<commit>`.
