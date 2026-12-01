#pragma once

// 极简测试框架：不引入第三方库，CTest 只看进程返回值。
#include <functional>
#include <iostream>
#include <string>
#include <vector>

namespace test {

struct Case {
    std::string name;
    std::function<void()> body;
};

inline std::vector<Case>& registry() {
    static std::vector<Case> cases;
    return cases;
}

inline int& failures() {
    static int count = 0;
    return count;
}

struct Registrar {
    Registrar(const char* name, std::function<void()> body) { registry().push_back({name, std::move(body)}); }
};

} // namespace test

#define SW_CONCAT_INNER(a, b) a##b
#define SW_CONCAT(a, b) SW_CONCAT_INNER(a, b)

#define TEST_CASE(name)                                                                        \
    static void SW_CONCAT(test_fn_, __LINE__)();                                                \
    static test::Registrar SW_CONCAT(test_reg_, __LINE__)(name, SW_CONCAT(test_fn_, __LINE__)); \
    static void SW_CONCAT(test_fn_, __LINE__)()

#define CHECK(expr)                                                                       \
    do {                                                                                  \
        if (!(expr)) {                                                                    \
            ++test::failures();                                                           \
            std::cerr << "  FAILED " << __FILE__ << ":" << __LINE__ << "  " #expr "\n"; \
        }                                                                                 \
    } while (0)

#define CHECK_THROWS(expr)                     \
    do {                                       \
        bool threw = false;                    \
        try {                                  \
            (void)(expr);                      \
        } catch (...) {                        \
            threw = true;                      \
        }                                      \
        CHECK(threw && "expected exception"); \
    } while (0)
