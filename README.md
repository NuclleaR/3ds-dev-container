# 3ds-dev-container

A container for Nintendo 3DS homebrew: build inside it, and run what you built in an emulator
that needs no monitor. Works with podman and docker.

What the image has:

- devkitARM, libctru, citro3d, citro2d and the 3DS portlibs (from the official devkitPro image)
- `makerom` for `.cia`/`.cxi`, `3dsxtool` and `smdhtool` for `.3dsx`
- gcc, cmake, ninja, just, for host builds and tools next to the 3DS build
- [Azahar](https://azahar-emu.org) on a virtual display, driven by `3ds-shot`
- `3ds-sheet` and `magick-pixel` to look at and check screenshots

## Use it

```sh
git clone https://github.com/NuclleaR/3ds-dev-container ~/dev/3ds-dev-container
cd your-3ds-project
~/dev/3ds-dev-container/bin/3ds make
~/dev/3ds-dev-container/bin/3ds 3ds-shot build/app.3dsx shot:build/1.png key:A wait:1 shot:build/2.png
```

`bin/3ds <command>` runs the command in the container with the current folder mounted at `/work`.
Without a command it opens a shell. Only files under the current folder are visible inside.

The image is `ghcr.io/nucllear/3ds-dev:latest`, pulled on first use. `mise run image` (or
`bin/3ds --build-image`) builds `localhost/3ds-dev` from `container/`, and once it exists that one is
used instead.

| Variable | Meaning |
| --- | --- |
| `CONTAINER_ENGINE` | `podman` or `docker`. By default podman if installed, else docker. |
| `THREEDS_IMAGE` | The image to run. |
| `SDMC` | A folder under the current one to use as the emulator's SD card. |
| `BOOT_WAIT` | Seconds `3ds-shot` waits after the app starts (default 3). |

With docker the container runs as your user, so build output is not owned by root.

Plain docker or podman work as well:

```sh
docker run --rm -v "$PWD:/work" --user "$(id -u):$(id -g)" -e HOME=/tmp ghcr.io/nucllear/3ds-dev make
```

## The emulator

```sh
bin/3ds 3ds-shot app.3dsx shot:start.png key:A tap:160,90 wait:1 burst:20:0.3:shots
bin/3ds 3ds-sheet shots sheet.png
```

Every screenshot is 400×480: the top screen above, the bottom screen at 40,240. Run `bin/3ds 3ds-shot`
without arguments for all steps. [AGENT.md](AGENT.md) describes how to test an app this way.

## Develop this repo

```sh
mise run check   # shellcheck and actionlint
mise run test    # wrapper tests, then build the example, run it in Azahar and check pixels
```

CI does the same with docker and, on `main`, publishes the tested image to GHCR.

## License

MIT for this repo's files. The image bundles devkitPro, makerom and Azahar under their own licenses.
