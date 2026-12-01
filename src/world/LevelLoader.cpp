#include "world/LevelLoader.h"

#include "common/Config.h"

#include <fstream>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace square_wave {

namespace {

[[noreturn]] void fail(const std::string& message) { throw std::runtime_error("关卡格式错误：" + message); }

std::string trimRight(std::string s) {
    while (!s.empty() && (s.back() == '\r' || s.back() == ' ' || s.back() == '\t')) s.pop_back();
    return s;
}

} // namespace

Level LevelLoader::load(const std::filesystem::path& path) const {
    std::ifstream in(path, std::ios::binary);
    if (!in) throw std::runtime_error("无法打开关卡文件：" + path.string());
    std::ostringstream buffer;
    buffer << in.rdbuf();
    return parse(buffer.str());
}

Level LevelLoader::parse(const std::string& text) const {
    LevelLayout layout;
    std::vector<std::string> rows;
    std::istringstream in(text);
    std::string line;
    while (std::getline(in, line)) {
        line = trimRight(line);
        if (line.empty()) continue;
        if (line[0] == ';') {
            if (layout.name.empty()) {
                std::string name = line.substr(1);
                while (!name.empty() && name.front() == ' ') name.erase(name.begin());
                layout.name = name;
            }
            continue;
        }
        rows.push_back(line);
    }

    if (rows.empty()) fail("没有地图内容");
    const int height = static_cast<int>(rows.size());
    const int width = static_cast<int>(rows.front().size());
    if (width < 3 || height < 3) fail("地图太小");
    if (width > Config::mapWidth || height > Config::mapHeight) fail("地图超过 25x17");

    Grid<Cell> cells(width, height);
    int players = 0;
    for (int y = 0; y < height; ++y) {
        if (static_cast<int>(rows[static_cast<std::size_t>(y)].size()) != width)
            fail("第 " + std::to_string(y + 1) + " 行长度和第一行不一致");
        for (int x = 0; x < width; ++x) {
            const char ch = rows[static_cast<std::size_t>(y)][static_cast<std::size_t>(x)];
            const Vec2i p{x, y};
            const bool border = x == 0 || y == 0 || x == width - 1 || y == height - 1;
            if (border && ch != '#')
                fail("外圈必须是 #（第 " + std::to_string(y + 1) + " 行第 " + std::to_string(x + 1) + " 列）");
            Cell& c = cells[p];
            switch (ch) {
            case '#': c.tile = Tile::Wall; break;
            case '=': c.tile = Tile::Wall; c.movable = true; break;
            case '.': break;
            case 'P': layout.playerStart = p; ++players; break;
            case 'H': layout.hunters.push_back(p); break;
            case 'W': layout.wardens.push_back(p); break;
            case 'F': layout.fragments.push_back(p); break;
            case 'D': c.tile = Tile::Exit; layout.exits.push_back(p); break;
            case 'd': layout.items.push_back({p, ItemKind::Damage}); break;
            case 'p': layout.items.push_back({p, ItemKind::Pierce}); break;
            case 's': layout.items.push_back({p, ItemKind::Silent}); break;
            default:
                if (ch >= '1' && ch <= '9') {
                    layout.patrolPoints.push_back({ch - '0', p});
                    break;
                }
                fail(std::string("未知字符 '") + ch + "'（第 " + std::to_string(y + 1) + " 行第 " +
                     std::to_string(x + 1) + " 列）");
            }
        }
    }

    if (players != 1) fail("必须恰好有一个 P，现在有 " + std::to_string(players) + " 个");
    if (static_cast<int>(layout.fragments.size()) != Config::requiredFragments)
        fail("碎片 F 必须恰好 " + std::to_string(Config::requiredFragments) + " 个");
    if (layout.exits.empty()) fail("至少需要一个出口 D");
    if (!layout.wardens.empty() && layout.patrolPoints.size() < 2) fail("有守卫时至少需要 2 个巡逻点");
    if (layout.name.empty()) layout.name = "Untitled";

    return Level(std::move(cells), std::move(layout));
}

} // namespace square_wave
