#!/bin/bash
# End-to-end check: build the example in the container, run it in the emulator,
# press a button and tap the touch screen, and compare pixels in the screenshots.
# Then: a burst of screenshots, a contact sheet, and files going both ways on the SD card.
set -euo pipefail
cd "$(dirname "$0")/.."

out=build/smoke
rm -rf "$out"
mkdir -p "$out"

fail() { echo "FAIL: $*" >&2; exit 1; }

# expect_pixel <png> <x> <y> <RRGGBB> <what>
expect_pixel() {
    local got
    got=$(bin/3ds magick-pixel "$1" "$2" "$3")
    [[ $got == "$4" ]] || fail "$5: pixel $2,$3 of $1 is $got, expected $4"
    echo "ok: $5"
}

bin/3ds make -C examples/hello-citro2d clean all >/dev/null
app=examples/hello-citro2d/build/hello-citro2d.3dsx
[[ -s $app ]] || fail "no $app"
echo "ok: example builds"

mkdir -p "$out/sd"
echo "seeded by the test" >"$out/sd/hello-in.txt"
SDMC=$out/sd bin/3ds 3ds-shot "$app" "shot:$out/start.png" key:A "shot:$out/button.png" tap:160,90 \
    "shot:$out/touch.png" "burst:3:0.3:$out/burst"

[[ $(bin/3ds identify -format '%wx%h' "$out/start.png") == 400x480 ]] || fail "screenshot is not 400x480"
echo "ok: screenshot is exactly the two screens"

expect_pixel "$out/start.png" 10 10 102040 "top screen background"
expect_pixel "$out/start.png" 200 160 FF8000 "top rectangle"
expect_pixel "$out/start.png" 60 260 006030 "bottom screen background"
expect_pixel "$out/start.png" 200 330 FF8000 "bottom circle"
expect_pixel "$out/button.png" 200 160 FFFFFF "A button recolours the rectangle"
expect_pixel "$out/button.png" 200 330 FF8000 "A button leaves the circle alone"
expect_pixel "$out/touch.png" 200 330 FFFFFF "tap recolours the circle"

for i in 1 2 3; do
    [[ -s $out/burst/$i.png ]] || fail "burst: no $out/burst/$i.png"
done
[[ ! -e $out/burst/4.png ]] || fail "burst: more shots than asked for"
expect_pixel "$out/burst/3.png" 10 10 102040 "burst shots show the app"

bin/3ds 3ds-sheet "$out/burst" "$out/sheet.png"
[[ -s $out/sheet.png ]] || fail "no contact sheet"
echo "ok: contact sheet"

[[ $(cat "$out/sd/hello-out.txt" 2>/dev/null) == "seeded by the test" ]] ||
    fail "SD card: the app did not copy hello-in.txt to hello-out.txt"
echo "ok: the SD card is a project folder, both ways"

if bin/3ds 3ds-shot no-such-file.3dsx "shot:$out/none.png" 2>/dev/null; then
    fail "3ds-shot succeeded for a missing file"
fi
echo "ok: missing app is an error"

if bin/3ds 3ds-shot "$app" burst:0:1:x 2>/dev/null; then
    fail "3ds-shot accepted a burst of 0 shots"
fi
echo "ok: bad burst is an error"

echo "all passed"
