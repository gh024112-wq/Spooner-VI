// The smallest test frame that does: TEST("name") { CHECK(x); }
#pragma once
#include <cmath>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

struct TestCase { const char* name; void (*run)(); };
inline std::vector<TestCase>& tests() { static std::vector<TestCase> t; return t; }
inline int g_checks = 0, g_failed = 0;
struct AddTest { AddTest(const char* n, void (*r)()) { tests().push_back({n, r}); } };
inline bool check(bool ok, const char* what, const char* file, int line, const std::string& more = "") {
    g_checks++;
    if (!ok) g_failed++, std::printf("    FAIL %s:%d  %s%s%s\n", file, line, what, more.empty() ? "" : "  -> ", more.c_str());
    return ok;
}
#define TEST_CAT2(a, b) a##b
#define TEST_CAT(a, b) TEST_CAT2(a, b)
#define TEST(name) static void TEST_CAT(test_, __LINE__)(); static AddTest TEST_CAT(add_, __LINE__)(name, TEST_CAT(test_, __LINE__)); static void TEST_CAT(test_, __LINE__)()
#define CHECK(x) check(static_cast<bool>(x), #x, __FILE__, __LINE__)
#define CHECK_MSG(x, m) check(static_cast<bool>(x), #x, __FILE__, __LINE__, m)
#define CHECK_NEAR(a, b, e) check(std::fabs((a) - (b)) <= (e), #a " ~ " #b, __FILE__, __LINE__, std::to_string(a) + " vs " + std::to_string(b))

// Runs the tests whose name holds FILTER ("" = all). 0 when all passed.
inline int runTests(const std::string& filter = "") {
    int ran = 0;
    for (const TestCase& t : tests()) {
        if (!filter.empty() && std::string(t.name).find(filter) == std::string::npos) continue;
        const int before = g_failed;
        t.run();
        ran++;
        std::printf("%s  %s\n", g_failed == before ? "PASS" : "FAIL", t.name);
    }
    std::printf("%d tests, %d checks, %d failed\n", ran, g_checks, g_failed);
    return g_failed || !ran ? 1 : 0;
}
