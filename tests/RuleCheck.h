#pragma once

#include <cstdio>
#include <stdexcept>

// Release 下也执行检查。失败时终止当前用例，避免继续访问不符合预期的容器。
#define CHECK(expr)                                                                                \
    do {                                                                                           \
        if (!(expr)) {                                                                             \
            std::fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #expr);                        \
            throw std::runtime_error("check failed");                                              \
        }                                                                                          \
    } while (false)

class RuleChecks {
public:
    void run(const char* name, void (*test)()) {
        try {
            test();
            std::printf("[PASS] %s\n", name);
        } catch (const std::exception& error) {
            std::fprintf(stderr, "[FAIL] %s (%s)\n", name, error.what());
            ++failures_;
        }
    }

    int result() const { return failures_ == 0 ? 0 : 1; }

private:
    int failures_ = 0;
};
