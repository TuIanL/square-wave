#pragma once

#include <map>
#include <string>

namespace square_wave {

// 每关的最好成绩（分数越低越好：回合数 + 2 × 扫描次数）。
// 桌面版写入可执行文件旁的 save.txt；网页版只保存在内存里。
class SaveData {
public:
    explicit SaveData(std::string path);

    int best(int level) const; // 没有记录返回 -1
    // 返回是否刷新了纪录。
    bool submit(int level, int score);

private:
    void load();
    void store() const;

    std::string path_;
    std::map<int, int> best_;
};

// 评级：S / A / B / C。
char rankFor(int level, int score);
int scoreFor(int turns, int scans);

} // namespace square_wave
