#pragma once

#include <chrono>
#include <cmath>
#include <functional>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace tetris::testing {

struct TestCaseResult {
    std::string code;
    std::string group;
    std::string title;
    bool passed = false;
    double durationMs = 0.0;
    std::string detail;
};

class TestRegistry {
public:
    struct RegisteredTest {
        std::string code;
        std::string group;
        std::string title;
        std::function<std::string()> fn;
    };

    static std::vector<RegisteredTest>& instance() {
        static std::vector<RegisteredTest> tests;
        return tests;
    }

    static void add(const std::string& code, const std::string& group,
                    const std::string& title, std::function<std::string()> fn) {
        instance().push_back({code, group, title, std::move(fn)});
    }
};

#define TETRIS_ASSERT(cond, msg)                                                       \
    do {                                                                               \
        if (!(cond)) {                                                                 \
            std::ostringstream _oss;                                                   \
            _oss << "Assertion failed at " << __FILE__ << ":" << __LINE__ << " -> " << (msg); \
            throw std::runtime_error(_oss.str());                                      \
        }                                                                              \
    } while (0)

#define TETRIS_ASSERT_EQ(actual, expected, msg)                                        \
    do {                                                                               \
        auto _a = (actual);                                                            \
        auto _e = (expected);                                                          \
        if (!(_a == _e)) {                                                             \
            std::ostringstream _oss;                                                   \
            _oss << "Expected (" << _e << ") but got (" << _a << ") - " << (msg);      \
            throw std::runtime_error(_oss.str());                                      \
        }                                                                              \
    } while (0)

void registerGroup1MovementTests();
void registerGroup2SRSTests();
void registerGroup3BoardLineTests();
void registerGroup4HoldNextGhostTests();
void registerGroup5ScoreStorageTests();
void registerGroup6StateLifecycleTests();

} // namespace tetris::testing
