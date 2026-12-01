#pragma once

#include "common/Types.h"

#include <filesystem>
#include <random>

namespace square_wave {

template<typename T>
class Grid;

class Level {
public:
    bool contains(Vec2i position) const;
    bool isWall(Vec2i position) const;
    const Cell& cellAt(Vec2i position) const;
};

class LevelLoader {
public:
    Level load(const std::filesystem::path& path) const;
};

class WallShifter {
public:
    bool shift(Level& level, Vec2i playerPosition,
               const std::vector<Vec2i>& occupiedCells,
               const std::vector<Vec2i>& remainingFragments,
               const std::vector<Vec2i>& exits, std::mt19937& random) const;
};

class Raycaster {
public:
    ScanResult cast(const Level& level, const PulseSpec& pulse) const;
};

class PulseMod {
public:
    virtual ~PulseMod() = default;
    virtual void onCast(PulseSpec& pulse) const = 0;
};

class DamageMod;
class PierceMod;
class SilentMod;

}
