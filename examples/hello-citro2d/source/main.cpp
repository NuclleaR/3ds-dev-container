#include <3ds.h>
#include <citro2d.h>

#include <cstdio>

// tests/smoke.sh puts hello-in.txt on the SD card and expects the same text back in hello-out.txt.
static void copySdFile() {
    FILE* in = std::fopen("sdmc:/hello-in.txt", "rb");
    if (!in) return;
    FILE* out = std::fopen("sdmc:/hello-out.txt", "wb");
    if (out) {
        char buf[256];
        size_t n;
        while ((n = std::fread(buf, 1, sizeof buf, in)) > 0) std::fwrite(buf, 1, n, out);
        std::fclose(out);
    }
    std::fclose(in);
}

int main() {
    copySdFile();

    gfxInitDefault();
    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    C2D_Init(C2D_DEFAULT_MAX_OBJECTS);
    C2D_Prepare();

    C3D_RenderTarget* top = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    C3D_RenderTarget* bottom = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);

    C2D_TextBuf textBuf = C2D_TextBufNew(256);
    C2D_Text title, hint;
    // The emulator's replacement for the system font has no Cyrillic "i", so the text is in English.
    C2D_TextParse(&title, textBuf, "Hello, citro2d!");
    C2D_TextParse(&hint, textBuf, "A or tap: recolour, START: exit");
    C2D_TextOptimize(&title);
    C2D_TextOptimize(&hint);

    // tests/smoke.sh checks these colours in the screenshot.
    constexpr u32 navy = C2D_Color32(0x10, 0x20, 0x40, 0xFF);
    constexpr u32 orange = C2D_Color32(0xFF, 0x80, 0x00, 0xFF);
    constexpr u32 green = C2D_Color32(0x00, 0x60, 0x30, 0xFF);
    constexpr u32 white = C2D_Color32(0xFF, 0xFF, 0xFF, 0xFF);

    bool pressed = false;
    bool touched = false;

    while (aptMainLoop()) {
        hidScanInput();
        const u32 down = hidKeysDown();
        if (down & KEY_START) break;
        if (down & KEY_A) pressed = !pressed;
        if (down & KEY_TOUCH) {
            touchPosition touch;
            hidTouchRead(&touch);
            const int dx = touch.px - 160;
            const int dy = touch.py - 90;
            if (dx * dx + dy * dy <= 40 * 40) touched = !touched;
        }

        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);

        C2D_TargetClear(top, navy);
        C2D_SceneBegin(top);
        C2D_DrawRectSolid(100, 130, 0.5f, 200, 60, pressed ? white : orange);
        C2D_DrawText(&title, C2D_AlignCenter | C2D_WithColor, 200, 50, 0.5f, 1.0f, 1.0f, white);

        C2D_TargetClear(bottom, green);
        C2D_SceneBegin(bottom);
        C2D_DrawCircleSolid(160, 90, 0.5f, 40, touched ? white : orange);
        C2D_DrawText(&hint, C2D_AlignCenter | C2D_WithColor, 160, 180, 0.5f, 0.7f, 0.7f, white);

        C3D_FrameEnd(0);
    }

    C2D_TextBufDelete(textBuf);
    C2D_Fini();
    C3D_Fini();
    gfxExit();
}
