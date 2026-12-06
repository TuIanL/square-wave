#pragma once

#include "common/Config.h"
#include "common/Vec2i.h"

#include <raylib.h>

#include <string>

// 画图的公共工具和配色。只有 src/core/ 直接使用 raylib。
namespace square_wave::gfx {

inline constexpr int kScreenWidth = Config::mapWidth * Config::cellPixels;                       // 800
inline constexpr int kBoardHeight = Config::mapHeight * Config::cellPixels;                      // 544
inline constexpr int kScreenHeight = kBoardHeight + Config::hudHeight;                           // 648

inline constexpr Color kBackground{5, 7, 13, 255};
inline constexpr Color kPanel{10, 14, 24, 255};
inline constexpr Color kCyan{0, 229, 255, 255};
inline constexpr Color kMagenta{255, 70, 200, 255};
inline constexpr Color kGold{255, 205, 70, 255};
inline constexpr Color kRed{255, 64, 80, 255};
inline constexpr Color kGreen{70, 255, 150, 255};
inline constexpr Color kOrange{255, 150, 40, 255};
inline constexpr Color kViolet{170, 120, 255, 255};
inline constexpr Color kText{220, 236, 246, 255};
inline constexpr Color kDim{105, 125, 148, 255};

// raylib 的默认字体不包含中文字形。游戏启动时从 assets/fonts 加载中文字体，
// 所有界面文字都通过下面的统一绘制函数输出。
class FontContext {
public:
    explicit FontContext(const std::string& assetDir);
    ~FontContext();
    FontContext(const FontContext&) = delete;
    FontContext& operator=(const FontContext&) = delete;
};

Color withAlpha(Color c, float alpha);
Rectangle cellRect(Vec2i p);
Vector2 cellCenter(Vec2i p);
void drawText(const char* text, int x, int y, int size, Color color);
int measureText(const char* text, int size);

// 带光晕的方块（叠加混合）。intensity 0..1
void glowRect(Rectangle r, Color color, float intensity);
// 以 center 为中心、半边长 half 的方框（方波的一圈）
void squareRing(Vector2 center, float half, float thickness, Color color);
void diamond(Vector2 center, float radius, Color color);
void textCentered(const char* text, int centerX, int y, int size, Color color);
void textRight(const char* text, int rightX, int y, int size, Color color);

// 菜单和结算页共用的背景：缓慢扩散的方波。
void ambientWaves(float time, Vector2 center, Color color);

} // namespace square_wave::gfx
