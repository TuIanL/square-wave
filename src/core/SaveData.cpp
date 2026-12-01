#include "core/SaveData.h"

#include <array>
#include <fstream>

namespace square_wave {

SaveData::SaveData(std::string path) : path_(std::move(path)) { load(); }

int SaveData::best(int level) const {
    const auto it = best_.find(level);
    return it == best_.end() ? -1 : it->second;
}

bool SaveData::submit(int level, int score) {
    const int old = best(level);
    if (old >= 0 && old <= score) return false;
    best_[level] = score;
    store();
    return true;
}

void SaveData::load() {
    if (path_.empty()) return;
    std::ifstream in(path_);
    int level = 0;
    int score = 0;
    while (in >> level >> score) best_[level] = score;
}

void SaveData::store() const {
    if (path_.empty()) return;
    std::ofstream out(path_);
    for (const auto& [level, score] : best_) out << level << ' ' << score << '\n';
}

int scoreFor(int turns, int scans) { return turns + 2 * scans; }

char rankFor(int level, int score) {
    static constexpr std::array<int, 3> par{70, 110, 140};
    const int p = par[static_cast<std::size_t>(level >= 0 && level < 3 ? level : 2)];
    if (score <= p) return 'S';
    if (score <= p * 14 / 10) return 'A';
    if (score <= p * 2) return 'B';
    return 'C';
}

} // namespace square_wave
