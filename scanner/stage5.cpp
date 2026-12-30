
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <vector>
#include <chrono>

#include "scanner.h"

using namespace readonly_scan;

static void check(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(1);
    }
}

int main() {
    // Test 1: Repeat scanning 100 times
    std::vector<std::uint8_t> memory(4096, 10);
    Scanner repeatScan(10000);

    for (int i = 0; i < 100; ++i) {
        const auto count = repeatScan.firstUnknown(memory, 1, 1);
        check(count == memory.size(), "repeat scan candidate count");
    }

    std::cout << "PASS: 100 repeated scans\n";

    // Test 2: Clear and rescan
    repeatScan.clear();

    check(repeatScan.candidates().empty(), "clear removes candidates");
    check(!repeatScan.truncated(), "clear resets truncated state");

    memory[100] = 25;

    check(repeatScan.firstKnown(memory, 25, 1, 1) == 1,
          "scan after clear");

    check(repeatScan.candidates()[0].offset == 100,
          "rescan correct offset");

    std::cout << "PASS: clear and rescan\n";

    // Test 3: 500,000 candidates
    const std::size_t candidateCount = 500000;

    std::vector<std::uint8_t> largeMemory(candidateCount, 7);
    Scanner largeScan(candidateCount);

    const auto start = std::chrono::steady_clock::now();

    const auto found = largeScan.firstUnknown(
        largeMemory, 1, 1);

    const auto finish = std::chrono::steady_clock::now();

    const auto elapsed =
        std::chrono::duration_cast<std::chrono::milliseconds>(
            finish - start).count();

    check(found == candidateCount, "500k candidate count");
    check(!largeScan.truncated(), "500k exact limit not truncated");

    std::cout << "500k scan: "
              << elapsed << " ms\n";

    // Test 4: Candidate offsets are unique and ordered
    const auto& candidates = largeScan.candidates();

    check(candidates.size() == candidateCount,
          "candidate vector size");

    for (std::size_t i = 0; i < candidates.size(); ++i) {
        check(candidates[i].offset == i,
              "candidate offset unique and ordered");
    }

    std::cout << "PASS: unique ordered offsets\n";

    // Test 5: Candidate limit truncation
    Scanner limitedScan(1000);

    const auto limitedFound =
        limitedScan.firstUnknown(largeMemory, 1, 1);

    check(limitedFound == 1000, "limited candidate count");
    check(limitedScan.truncated(), "limited scan truncated");

    std::cout << "PASS: candidate limit protection\n";

    // Test 6: Truncation remains after refinement
    std::vector<std::uint8_t> changedMemory(largeMemory.size(), 8);

    const auto refined =
        limitedScan.refine(changedMemory, ChangeKind::Changed);

    check(refined == 1000, "limited refinement count");
    check(limitedScan.truncated(),
          "truncation preserved after refinement");

    std::cout << "PASS: truncation state preserved\n";

    // Test 7: New scan resets truncation
    check(limitedScan.firstUnknown(
        changedMemory, 1, 1) == 1000,
        "new limited scan count");

    check(limitedScan.truncated(),
          "new scan updates truncation state");

    // Test 8: Clear resets everything
    limitedScan.clear();

    check(limitedScan.candidates().empty(),
          "final clear candidates");

    check(!limitedScan.truncated(),
          "final clear truncation");

    std::cout << "PASS: final clear\n";

    std::cout << "PASS: all stage 5 tests passed\n";
    return 0;
}
