#pragma once

#include "common/Types.h"
#include "world/Level.h"

#include <memory>
#include <string>

namespace square_wave {

// 扫描插件的抽象基类（策略模式）。扫描流程只调用 onCast()，不关心具体是哪种插件，
// 新增插件只需新写一个派生类（开闭原则）。
class PulseMod {
public:
    explicit PulseMod(int charges) : charges_(charges) {}
    virtual ~PulseMod() = default;

    virtual void onCast(PulseSpec& pulse) const = 0;
    virtual std::string name() const = 0;
    virtual ItemKind kind() const = 0;

    int charges() const { return charges_; }
    // 用掉一次；返回是否还有剩余次数。
    bool consume() {
        if (charges_ > 0) --charges_;
        return charges_ > 0;
    }

private:
    int charges_;
};

class DamageMod : public PulseMod {
public:
    DamageMod();
    void onCast(PulseSpec& pulse) const override;
    std::string name() const override { return "STUN"; }
    ItemKind kind() const override { return ItemKind::Damage; }
};

class PierceMod : public PulseMod {
public:
    PierceMod();
    void onCast(PulseSpec& pulse) const override;
    std::string name() const override { return "PIERCE"; }
    ItemKind kind() const override { return ItemKind::Pierce; }
};

class SilentMod : public PulseMod {
public:
    SilentMod();
    void onCast(PulseSpec& pulse) const override;
    std::string name() const override { return "SILENT"; }
    ItemKind kind() const override { return ItemKind::Silent; }
};

// 简单工厂：按道具种类创建插件。
std::unique_ptr<PulseMod> makeMod(ItemKind kind);

} // namespace square_wave
