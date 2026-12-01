#include "TestFramework.h"

int main() {
    int failedCases = 0;
    for (const auto& c : test::registry()) {
        const int before = test::failures();
        try {
            c.body();
        } catch (const std::exception& e) {
            ++test::failures();
            std::cerr << "  EXCEPTION " << e.what() << "\n";
        }
        const bool ok = test::failures() == before;
        if (!ok) ++failedCases;
        std::cout << (ok ? "[ OK ] " : "[FAIL] ") << c.name << "\n";
    }
    std::cout << test::registry().size() - static_cast<std::size_t>(failedCases) << "/" << test::registry().size()
              << " test cases passed\n";
    return failedCases == 0 ? 0 : 1;
}
