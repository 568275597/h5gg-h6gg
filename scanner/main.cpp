
#include <cstdint>
#include <cstdlib>
#include <cstring>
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

template<typename F>
static void checkThrows(F function, const char* message) {
    bool thrown = false;
    try {
        function();
    } catch (const std::invalid_argument&) {
        thrown = true;
    }
    check(thrown, message);
}

int main() {
    // 1. Unknown scan and Changed
    std::vector<std::uint8_t> memory(32, 0);
    memory[0] = 10;
    memory[4] = 20;
    memory[8] = 30;
    memory[12] = 40;

    Scanner unknown(100);
    check(unknown.firstUnknown(memory, 1, 4) == 8,
          "unknown initial scan");

    memory[0] = 11;
    memory[8] = 35;
    memory[12] = 39;

    check(unknown.refine(memory, ChangeKind::Changed) == 3,
          "changed filter");

    // 2. Increased
    std::vector<std::uint8_t> rising(16, 0);
    rising[0] = 10;
    rising[4] = 20;

    Scanner increased(100);
    check(increased.firstUnknown(rising, 1, 4) == 4,
          "increased initial scan");

    rising[0] = 11;
    rising[4] = 19;

    check(increased.refine(rising, ChangeKind::Increased) == 1,
          "increased filter");

    // 3. Known value
    std::vector<std::uint8_t> known(8, 0);
    known[4] = 20;

    Scanner knownScan(100);
    check(knownScan.firstKnown(known, 20, 1, 1) == 1,
          "known value scan");

    // 4. Decreased
    std::vector<std::uint8_t> dec(8, 0);
    dec[0] = 50;
    dec[4] = 80;

    Scanner decreased(100);
    check(decreased.firstUnknown(dec, 1, 4) == 2,
          "decreased initial scan");

    dec[0] = 40;
    dec[4] = 90;

    check(decreased.refine(dec, ChangeKind::Decreased) == 1,
          "decreased filter");

    // 5. Unchanged
    std::vector<std::uint8_t> same(8, 0);
    same[0] = 10;
    same[4] = 20;

    Scanner unchanged(100);
    check(unchanged.firstUnknown(same, 1, 4) == 2,
          "unchanged initial scan");

    same[4] = 21;

    check(unchanged.refine(same, ChangeKind::Unchanged) == 1,
          "unchanged filter");

    // 6. 2-byte value
    std::vector<std::uint8_t> mem2 = {0x34, 0x12, 0, 0};
    Scanner scan2(10);
    check(scan2.firstKnown(mem2, 0x1234, 2, 1) == 1,
          "2-byte scan");

    // 7. 4-byte value
    std::vector<std::uint8_t> mem4 = {
        0x78, 0x56, 0x34, 0x12
    };
    Scanner scan4(10);
    check(scan4.firstKnown(mem4, 0x12345678, 4, 1) == 1,
          "4-byte scan");

    // 8. 8-byte value
    std::vector<std::uint8_t> mem8 = {
        8, 7, 6, 5, 4, 3, 2, 1
    };
    Scanner scan8(10);
    check(scan8.firstKnown(
        mem8, 0x0102030405060708ULL, 8, 1) == 1,
        "8-byte scan");

    // 9. Memory boundary
    std::vector<std::uint8_t> edge = {0, 0, 0x34, 0x12};
    Scanner edgeScan(10);
    check(edgeScan.firstKnown(edge, 0x1234, 2, 1) == 1,
          "final memory boundary");

    // 10. Memory too small
    std::vector<std::uint8_t> small = {0x34, 0x12};
    Scanner smallScan(10);
    check(smallScan.firstKnown(small, 0x12345678, 4, 1) == 0,
          "memory smaller than width");

    // 11. Signed negative number: -5 becomes -2
    std::vector<std::uint8_t> signedMem = {0xFB, 0x05};

    Scanner signedScan(100);
    check(signedScan.firstUnknown(signedMem, 1, 1) == 2,
          "signed initial scan");

    signedMem[0] = 0xFE;
    signedMem[1] = 0x03;

    check(signedScan.refineSigned(
        signedMem, ChangeKind::Increased) == 1,
        "signed increased filter");

    // 12. Known signed value
    std::vector<std::uint8_t> negative = {0xFB};

    Scanner negativeScan(10);
    check(negativeScan.firstKnownSigned(
        negative, -5, 1, 1) == 1,
        "known negative value");

    // 13. Float unknown scan and Changed
    std::vector<std::uint8_t> floatMem(8, 0);

    float f1 = 1.0f;
    float f2 = 2.0f;

    std::memcpy(&floatMem[0], &f1, 4);
    std::memcpy(&floatMem[4], &f2, 4);

    Scanner floatScan(100);
    check(floatScan.firstUnknownFloat(floatMem, 4, 4) == 2,
          "float initial scan");

    f1 = 1.5f;
    std::memcpy(&floatMem[0], &f1, 4);

    check(floatScan.refineFloat(
        floatMem, ChangeKind::Changed, 0.001) == 1,
        "float changed filter");

    // 14. Float Increased
    f1 = 1.75f;
    std::memcpy(&floatMem[0], &f1, 4);

    check(floatScan.refineFloat(
        floatMem, ChangeKind::Increased, 0.001) == 1,
        "float increased filter");

    // 15. Known float value
    std::vector<std::uint8_t> knownFloat(4, 0);
    float target = 3.25f;
    std::memcpy(knownFloat.data(), &target, 4);

    Scanner knownFloatScan(10);
    check(knownFloatScan.firstKnownFloat(
        knownFloat, 3.25, 4, 1, 0.001) == 1,
        "known float scan");

    // 16. Double value
    std::vector<std::uint8_t> doubleMem(8, 0);
    double doubleValue = 12.5;
    std::memcpy(doubleMem.data(), &doubleValue, 8);

    Scanner doubleScan(10);
    check(doubleScan.firstKnownFloat(
        doubleMem, 12.5, 8, 1, 0.000001) == 1,
        "double scan");

    // 17. Candidate limit and truncated state
    std::vector<std::uint8_t> cappedMem(8, 1);

    Scanner capped(2);
    check(capped.firstUnknown(cappedMem, 1, 1) == 2,
          "candidate limit");
    check(capped.truncated(),
          "truncated flag");

    cappedMem[0] = 2;
    cappedMem[1] = 2;

    check(capped.refine(cappedMem, ChangeKind::Changed) == 2,
          "truncated refinement");
    check(capped.truncated(),
          "truncated state preserved");

    // 18. Invalid width
    Scanner invalidScan(10);

    checkThrows(
        [&]() { invalidScan.firstUnknown(known, 3, 1); },
        "invalid width rejected");

    // 19. Zero stride
    checkThrows(
        [&]() { invalidScan.firstUnknown(known, 1, 0); },
        "zero stride rejected");

    // 20. Invalid float width
    checkThrows(
        [&]() { invalidScan.firstUnknownFloat(known, 2, 1); },
        "invalid float width rejected");

    // 21. Performance test: 4 MiB caller-owned buffer
    std::vector<std::uint8_t> largeMemory(4 * 1024 * 1024, 0x5A);

    Scanner performanceScan(100000);

    const auto start = std::chrono::steady_clock::now();

    const auto found =
        performanceScan.firstUnknown(largeMemory, 4, 4);

    const auto finish = std::chrono::steady_clock::now();

    const auto elapsed =
        std::chrono::duration_cast<std::chrono::milliseconds>(
            finish - start).count();

    check(found == 100000, "large memory candidate count");
    check(performanceScan.truncated(),
          "large memory truncation");

    std::cout << "Performance test: "
              << elapsed << " ms, "
              << found << " candidates\n";

    std::cout << "PASS: all read-only scanner tests passed\n";
    return 0;
}
