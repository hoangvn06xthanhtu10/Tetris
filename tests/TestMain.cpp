#include "TestFramework.h"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include "managers/DataPaths.h"

int main() {
    using namespace tetris::testing;

    registerGroup1MovementTests();
    registerGroup2SRSTests();
    registerGroup3BoardLineTests();
    registerGroup4HoldNextGhostTests();
    registerGroup5ScoreStorageTests();
    registerGroup6StateLifecycleTests();

    const auto& tests = TestRegistry::instance();
    std::vector<TestCaseResult> results;
    results.reserve(tests.size());

    int passedCount = 0;
    std::cout << "====================================================================\n";
    std::cout << "  TETRIS OOP AUTOMATED TEST SUITE (" << tests.size() << " TEST CASES)\n";
    std::cout << "====================================================================\n";

    for (const auto& tc : tests) {
        TestCaseResult res;
        res.code = tc.code;
        res.group = tc.group;
        res.title = tc.title;

        auto t0 = std::chrono::high_resolution_clock::now();
        try {
            res.detail = tc.fn();
            res.passed = true;
            ++passedCount;
        } catch (const std::exception& ex) {
            res.passed = false;
            res.detail = ex.what();
        }
        auto t1 = std::chrono::high_resolution_clock::now();
        res.durationMs = std::chrono::duration<double, std::milli>(t1 - t0).count();

        std::cout << (res.passed ? "[PASS] " : "[FAIL] ")
                  << std::left << std::setw(7) << res.code
                  << std::setw(48) << res.title
                  << "(" << std::fixed << std::setprecision(2) << res.durationMs << " ms)\n";
        if (!res.passed) {
            std::cout << "       ERROR: " << res.detail << "\n";
        }
        results.push_back(res);
    }

    const int totalCount = static_cast<int>(results.size());
    const double passRate = (totalCount > 0) ? (100.0 * passedCount / totalCount) : 0.0;

    std::cout << "--------------------------------------------------------------------\n";
    std::cout << "  SUMMARY: " << passedCount << " / " << totalCount
              << " Test Cases Passed (" << std::fixed << std::setprecision(1) << passRate << "%)\n";
    std::cout << "====================================================================\n";

    // Write Markdown & JSON test reports inside project tests/results/
    const auto resultsDir = tetris::DataPaths::getProjectOrAppRoot() / "tests" / "results";
    std::error_code ec;
    std::filesystem::create_directories(resultsDir, ec);

    {
        std::ofstream md(resultsDir / "test_report.md", std::ios::binary | std::ios::trunc);
        md << "# Báo Cáo Kiểm Thử Tự Động Game Tetris OOP\n\n";
        md << "- **Tổng số Test Cases**: " << totalCount << "\n";
        md << "- **Số lượng Đạt (PASS)**: " << passedCount << " / " << totalCount
           << " (" << std::fixed << std::setprecision(1) << passRate << "%)\n\n";
        md << "| Mã TC | Nhóm kiểm thử | Hạng mục | Trạng thái | Thời gian (ms) | Chi tiết kiểm chứng |\n";
        md << "| :--- | :--- | :--- | :---: | ---: | :--- |\n";
        for (const auto& r : results) {
            md << "| **" << r.code << "** | " << r.group << " | " << r.title
               << " | " << (r.passed ? "PASS" : "FAIL")
               << " | " << std::fixed << std::setprecision(2) << r.durationMs
               << " | " << r.detail << " |\n";
        }
    }

    {
        std::ofstream js(resultsDir / "test_results.json", std::ios::binary | std::ios::trunc);
        js << "{\n"
           << "  \"total\": " << totalCount << ",\n"
           << "  \"passed\": " << passedCount << ",\n"
           << "  \"passRate\": " << std::fixed << std::setprecision(1) << passRate << ",\n"
           << "  \"results\": [\n";
        for (size_t i = 0; i < results.size(); ++i) {
            const auto& r = results[i];
            js << "    {\"code\": \"" << r.code
               << "\", \"passed\": " << (r.passed ? "true" : "false")
               << ", \"durationMs\": " << std::fixed << std::setprecision(2) << r.durationMs << "}";
            if (i + 1 < results.size()) js << ",";
            js << "\n";
        }
        js << "  ]\n}\n";
    }

    return (passedCount == totalCount) ? 0 : 1;
}
