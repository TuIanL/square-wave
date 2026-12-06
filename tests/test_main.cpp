#include "TestFramework.h"

int main() {
    int failedCases = 0;
    for (const auto& c : test::registry()) {
        const int before = test::failures();
        try {
            c.body();
        } catch (const std::exception& e) {
            ++test::failures();
            std::cerr << "  异常 " << e.what() << "\n";
        }
        const bool ok = test::failures() == before;
        if (!ok) ++failedCases;
        std::cout << (ok ? "[通过] " : "[失败] ") << c.name << "\n";
    }
    std::cout << test::registry().size() - static_cast<std::size_t>(failedCases) << "/" << test::registry().size()
              << " 个测试用例通过\n";
    return failedCases == 0 ? 0 : 1;
}
