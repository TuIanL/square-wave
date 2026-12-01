#pragma once

#include "common/Vec2i.h"

#include <cstddef>
#include <vector>

namespace square_wave {

// 泛型二维网格：地图格子和 BFS 距离表共用。
// 注意不要用 Grid<bool>（std::vector<bool> 不能返回引用），用 Grid<char> 代替。
template <typename T>
class Grid {
public:
    Grid() = default;
    Grid(int width, int height, const T& value = T{})
        : width_(width), height_(height), cells_(static_cast<std::size_t>(width) * height, value) {}

    int width() const { return width_; }
    int height() const { return height_; }

    bool contains(Vec2i p) const { return p.x >= 0 && p.y >= 0 && p.x < width_ && p.y < height_; }

    T& operator()(int x, int y) { return cells_[index(x, y)]; }
    const T& operator()(int x, int y) const { return cells_[index(x, y)]; }
    T& operator[](Vec2i p) { return (*this)(p.x, p.y); }
    const T& operator[](Vec2i p) const { return (*this)(p.x, p.y); }

    void fill(const T& value) { cells_.assign(cells_.size(), value); }

private:
    std::size_t index(int x, int y) const {
        return static_cast<std::size_t>(y) * static_cast<std::size_t>(width_) + static_cast<std::size_t>(x);
    }

    int width_ = 0;
    int height_ = 0;
    std::vector<T> cells_;
};

} // namespace square_wave
