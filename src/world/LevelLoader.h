#pragma once

#include "world/Level.h"

#include <filesystem>
#include <string>

namespace square_wave {

// 关卡文本格式（每行一样长，外圈必须是 #）：
//   #  外墙（不可移动）     =  可移动墙        .  地面
//   P  玩家出生点           H  猎手            W  守卫
//   F  碎片（恰好 3 个）    D  出口
//   d / p / s  伤害 / 穿透 / 静默 插件
//   1-9  守卫巡逻点（地面）
// 以 ; 开头的行是注释，第一条注释作为关卡名。
// 不合法时抛 std::runtime_error，信息里带行号。
class LevelLoader {
public:
    Level load(const std::filesystem::path& path) const;
    Level parse(const std::string& text) const;
};

} // namespace square_wave
