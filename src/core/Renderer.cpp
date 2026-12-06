#include "core/Renderer.h"

#include <algorithm>
#include <cmath>

namespace square_wave::gfx {

namespace {

Font gFont{};
bool gOwnFont = false;

Font activeFont() { return gOwnFont ? gFont : GetFontDefault(); }

} // namespace

FontContext::FontContext(const std::string& assetDir) {
    const std::string path = assetDir + "fonts/NotoSansSC-Regular.ttf";
    const std::string glyphPath = assetDir + "fonts/glyphs.txt";
    char* glyphText = LoadFileText(glyphPath.c_str());
    const char* requestedGlyphs = glyphText ? glyphText : "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
    int codepointCount = 0;
    int* codepoints = LoadCodepoints(requestedGlyphs, &codepointCount);
    Font loaded = LoadFontEx(path.c_str(), 64, codepoints, codepointCount);
    UnloadCodepoints(codepoints);
    if (glyphText) UnloadFileText(glyphText);
    const Font fallback = GetFontDefault();
    if (IsFontValid(loaded) && loaded.texture.id != 0 && loaded.texture.id != fallback.texture.id) {
        gFont = loaded;
        gOwnFont = true;
        SetTextureFilter(gFont.texture, TEXTURE_FILTER_BILINEAR);
    }
}

FontContext::~FontContext() {
    if (!gOwnFont) return;
    UnloadFont(gFont);
    gFont = {};
    gOwnFont = false;
}

Color withAlpha(Color c, float alpha) {
    alpha = std::clamp(alpha, 0.0f, 1.0f);
    c.a = static_cast<unsigned char>(static_cast<float>(c.a) * alpha);
    return c;
}

Rectangle cellRect(Vec2i p) {
    const float s = static_cast<float>(Config::cellPixels);
    return {static_cast<float>(p.x) * s, static_cast<float>(p.y) * s, s, s};
}

Vector2 cellCenter(Vec2i p) {
    const float s = static_cast<float>(Config::cellPixels);
    return {(static_cast<float>(p.x) + 0.5f) * s, (static_cast<float>(p.y) + 0.5f) * s};
}

void drawText(const char* text, int x, int y, int size, Color color) {
    DrawTextEx(activeFont(), text, {static_cast<float>(x), static_cast<float>(y)}, static_cast<float>(size), 0.0f,
               color);
}

int measureText(const char* text, int size) {
    return static_cast<int>(std::ceil(MeasureTextEx(activeFont(), text, static_cast<float>(size), 0.0f).x));
}

void glowRect(Rectangle r, Color color, float intensity) {
    if (intensity <= 0.0f) return;
    BeginBlendMode(BLEND_ADDITIVE);
    for (int i = 3; i >= 1; --i) {
        const float g = static_cast<float>(i) * 2.5f;
        DrawRectangleRec({r.x - g, r.y - g, r.width + 2 * g, r.height + 2 * g}, withAlpha(color, 0.05f * intensity));
    }
    DrawRectangleRec({r.x + 2, r.y + 2, r.width - 4, r.height - 4}, withAlpha(color, 0.28f * intensity));
    EndBlendMode();
    DrawRectangleLinesEx({r.x + 1, r.y + 1, r.width - 2, r.height - 2}, 2.0f, withAlpha(color, 0.95f * intensity));
}

void squareRing(Vector2 center, float half, float thickness, Color color) {
    if (half <= 0.0f) return;
    DrawRectangleLinesEx({center.x - half, center.y - half, 2 * half, 2 * half}, thickness, color);
}

void diamond(Vector2 center, float radius, Color color) { DrawPoly(center, 4, radius, 0.0f, color); }

void textCentered(const char* text, int centerX, int y, int size, Color color) {
    drawText(text, centerX - measureText(text, size) / 2, y, size, color);
}

void textRight(const char* text, int rightX, int y, int size, Color color) {
    drawText(text, rightX - measureText(text, size), y, size, color);
}

void ambientWaves(float time, Vector2 center, Color color) {
    BeginBlendMode(BLEND_ADDITIVE);
    const float period = 3.2f;
    for (int i = 0; i < 4; ++i) {
        const float phase = std::fmod(time + static_cast<float>(i) * period / 4.0f, period) / period;
        const float half = 20.0f + phase * 520.0f;
        squareRing(center, half, 2.0f, withAlpha(color, 0.22f * (1.0f - phase)));
    }
    EndBlendMode();
}

} // namespace square_wave::gfx
