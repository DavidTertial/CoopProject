#pragma once
// Minimal dependency-free test harness so the project builds anywhere with just
// a C++17 compiler and CMake.
#include <cmath>
#include <functional>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace tf {

struct TestCase {
    const char* name;
    std::function<void()> fn;
};

inline std::vector<TestCase>& registry() {
    static std::vector<TestCase> r;
    return r;
}

struct Registrar {
    Registrar(const char* name, std::function<void()> fn) { registry().push_back({name, std::move(fn)}); }
};

struct Failure {
    std::string what;
};

}  // namespace tf

#define TF_CAT2(a, b) a##b
#define TF_CAT(a, b) TF_CAT2(a, b)

#define TEST(name)                                                         \
    static void TF_CAT(test_fn_, __LINE__)();                              \
    static tf::Registrar TF_CAT(test_reg_, __LINE__)(name, TF_CAT(test_fn_, __LINE__)); \
    static void TF_CAT(test_fn_, __LINE__)()

#define CHECK(cond)                                                                       \
    do {                                                                                  \
        if (!(cond)) {                                                                    \
            std::ostringstream os_;                                                       \
            os_ << __FILE__ << ":" << __LINE__ << ": CHECK(" #cond ") failed";            \
            throw tf::Failure{os_.str()};                                                 \
        }                                                                                 \
    } while (0)

#define CHECK_EQ(a, b)                                                                    \
    do {                                                                                  \
        if (!((a) == (b))) {                                                              \
            std::ostringstream os_;                                                       \
            os_ << __FILE__ << ":" << __LINE__ << ": CHECK_EQ(" #a ", " #b ") failed";    \
            throw tf::Failure{os_.str()};                                                 \
        }                                                                                 \
    } while (0)

#define CHECK_NEAR(a, b, tol)                                                             \
    do {                                                                                  \
        if (std::fabs((a) - (b)) > (tol)) {                                               \
            std::ostringstream os_;                                                       \
            os_ << __FILE__ << ":" << __LINE__ << ": CHECK_NEAR(" #a ", " #b ") got "     \
                << (a) << " vs " << (b);                                                  \
            throw tf::Failure{os_.str()};                                                 \
        }                                                                                 \
    } while (0)
