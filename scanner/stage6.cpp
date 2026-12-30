
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <vector>
#include <chrono>
#include <stdexcept>

#include "scanner.h"

using namespace readonly_scan;

static void check(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(1);
    }
}

template <typename Function>
static bool throwsInvalidArgument(Function function) {
    try {
        function();
    } catch (const std::invalid_argument&) {
        return true;
    } catch (...) {
        return false;
    }
    return false;
}

int main() {
    // Test 1: Empty memory
    Scanner scanner(10000);
    std::vector<std::uint8_t> emptyMemory;

    check(scanner.firstUnknown(emptyMemory, 1, 1) == 0,
          "empty memory");

    std::cout << "PASS: empty memory\n";

    // Test 2: Invalid width must throw
    std::vector<std::uint8_t> smallMemory(128, 1);

    check(throwsInvalidArgument([&]() {
        scanner.firstUnknown(smallMemory, 3, 1);
    }), "invalid width exception");

    std::cout << "PASS: invalid width exception\n";

    // Test 3: Zero stride must throw
    check(throwsInvalidArgument([&]() {
        scanner.firstUnknown(smallMemory, 1, 0);
    }), "zero stride exception");

    std::cout << "PASS: zero stride exception\n";

    // Test 4: One million candidates
    const std::size_t count = 1000000;
    std::vector<std::uint8_t> largeMemory(count, 5);

    Scanner largeScanner(count);

    const auto start = std::chrono::steady_clock::now();

    const auto found =
        largeScanner.firstUnknown(largeMemory, 1, 1);

    const auto finish = std::chrono::steady_clock::now();

    const auto elapsed =
        std::chrono::duration_cast<std::chrono::milliseconds>(
            finish - start).count();

    check(found == count, "one million candidates");
    check(!largeScanner.truncated(), "one million not truncated");

    const std::size_t allocatedBytes =
        largeScanner.candidates().capacity() * sizeof(Candidate);

    std::cout << "1 million scan: " << elapsed << " ms\n";
    std::cout << "Candidate vector capacity: "
              << largeScanner.candidates().capacity() << '\n';
    std::cout << "Estimated candidate storage: "
              << allocatedBytes / (1024.0 * 1024.0)
              << " MiB\n";

    std::cout << "PASS: one million candidates\n";

    // Test 5: Candidate limit
    Scanner cappedScanner(250000);

    const auto capped =
        cappedScanner.firstUnknown(largeMemory, 1, 1);

    check(capped == 250000, "250k candidate limit");
    check(cappedScanner.truncated(), "250k truncation");

    std::cout << "PASS: large input candidate cap\n";

    // Test 6: Repeated scan and clear cycles
    Scanner cycleScanner(300000);

    for (int i = 0; i < 50; ++i) {
        const auto result =
            cycleScanner.firstUnknown(largeMemory, 1, 1);

        check(result == 300000, "cycle candidate count");
        check(cycleScanner.truncated(), "cycle truncation");

        cycleScanner.clear();

        check(cycleScanner.candidates().empty(),
              "cycle clear");
        check(!cycleScanner.truncated(),
              "cycle reset state");
    }

    std::cout << "PASS: 50 scan and clear cycles\n";

    // Test 7: Large candidate refinement
    Scanner refineScanner(count);

    check(refineScanner.firstUnknown(
        largeMemory, 1, 1) == count,
        "large initial scan");

    const auto refined =
        refineScanner.refine(largeMemory, ChangeKind::Unchanged);

    check(refined == count, "large unchanged refinement");

    std::cout << "PASS: one million candidate refinement\n";

    refineScanner.clear();

    check(refineScanner.candidates().empty(),
          "large result cleanup");

    std::cout << "PASS: all stage 6 tests passed\n";
    return 0;
}
