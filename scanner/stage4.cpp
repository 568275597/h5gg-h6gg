
#include <cstdint>
#include <cstring>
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
    // 1. Signed increase between negative numbers: -5 -> -2
    std::vector<std::uint8_t> signedUp = {0xFB, 0x00};

    Scanner up(100);
    check(up.firstUnknown(signedUp, 1, 1) == 2,
          "signed increase initial");

    signedUp[0] = 0xFE;

    check(up.refineSigned(signedUp, ChangeKind::Increased) == 1,
          "signed negative increase");

    // 2. Signed decrease between negative numbers: -2 -> -5
    std::vector<std::uint8_t> signedDown = {0xFE, 0x00};

    Scanner down(100);
    check(down.firstUnknown(signedDown, 1, 1) == 2,
          "signed decrease initial");

    signedDown[0] = 0xFB;

    check(down.refineSigned(signedDown, ChangeKind::Decreased) == 1,
          "signed negative decrease");

    // 3. Signed 8-bit minimum boundary: -128
    std::vector<std::uint8_t> minByte = {0x80};

    Scanner minScan(10);
    check(minScan.firstKnownSigned(minByte, -128, 1, 1) == 1,
          "signed int8 minimum");

    // 4. Signed 8-bit maximum boundary: 127
    std::vector<std::uint8_t> maxByte = {0x7F};

    Scanner maxScan(10);
    check(maxScan.firstKnownSigned(maxByte, 127, 1, 1) == 1,
          "signed int8 maximum");

    // 5. Signed 16-bit negative value: -300
    std::vector<std::uint8_t> signed16 = {0xD4, 0xFE};

    Scanner signed16Scan(10);
    check(signed16Scan.firstKnownSigned(
        signed16, -300, 2, 1) == 1,
        "signed int16 negative");

    // 6. Float Unchanged
    std::vector<std::uint8_t> floatSame(4, 0);
    float f = 5.5f;
    std::memcpy(floatSame.data(), &f, 4);

    Scanner floatUnchanged(10);
    check(floatUnchanged.firstUnknownFloat(floatSame, 4, 1) == 1,
          "float unchanged initial");

    f = 5.50001f;
    std::memcpy(floatSame.data(), &f, 4);

    check(floatUnchanged.refineFloat(
        floatSame, ChangeKind::Unchanged, 0.001) == 1,
        "float unchanged tolerance");

    // 7. Float Decreased
    std::vector<std::uint8_t> floatDown(4, 0);
    f = 10.0f;
    std::memcpy(floatDown.data(), &f, 4);

    Scanner floatDecreased(10);
    check(floatDecreased.firstUnknownFloat(floatDown, 4, 1) == 1,
          "float decreased initial");

    f = 8.0f;
    std::memcpy(floatDown.data(), &f, 4);

    check(floatDecreased.refineFloat(
        floatDown, ChangeKind::Decreased, 0.001) == 1,
        "float decreased filter");

    // 8. Float Changed with tolerance
    std::vector<std::uint8_t> floatChangedMem(4, 0);
    f = 2.0f;
    std::memcpy(floatChangedMem.data(), &f, 4);

    Scanner floatChanged(10);
    check(floatChanged.firstUnknownFloat(
        floatChangedMem, 4, 1) == 1,
        "float changed initial");

    f = 2.5f;
    std::memcpy(floatChangedMem.data(), &f, 4);

    check(floatChanged.refineFloat(
        floatChangedMem, ChangeKind::Changed, 0.001) == 1,
        "float changed filter");

    // 9. Double Increased
    std::vector<std::uint8_t> doubleMem(8, 0);
    double d = -2.0;
    std::memcpy(doubleMem.data(), &d, 8);

    Scanner doubleIncreased(10);
    check(doubleIncreased.firstUnknownFloat(
        doubleMem, 8, 1) == 1,
        "double increased initial");

    d = -1.0;
    std::memcpy(doubleMem.data(), &d, 8);

    check(doubleIncreased.refineFloat(
        doubleMem, ChangeKind::Increased, 0.000001) == 1,
        "double increased filter");

    // 10. Invalid float tolerance
    Scanner invalidFloat(10);
    bool rejected = false;

    try {
        invalidFloat.firstKnownFloat(
            doubleMem, 1.0, 8, 1, -0.1);
    } catch (const std::invalid_argument&) {
        rejected = true;
    }

    check(rejected, "negative float tolerance rejected");

    // 11. Full traversal performance: 16 MiB
    {
        std::vector<std::uint8_t> memory16(
            16 * 1024 * 1024, 0x5A);

        Scanner scan16(10);

        const auto start = std::chrono::steady_clock::now();

        const auto found = scan16.firstKnown(
            memory16, 0x01020304, 4, 4);

        const auto end = std::chrono::steady_clock::now();

        const auto ms =
            std::chrono::duration_cast<std::chrono::milliseconds>(
                end - start).count();

        check(found == 0, "16 MiB full traversal");

        std::cout << "16 MiB full scan: "
                  << ms << " ms\n";
    }

    // 12. Full traversal performance: 64 MiB
    {
        std::vector<std::uint8_t> memory64(
            64 * 1024 * 1024, 0x5A);

        Scanner scan64(10);

        const auto start = std::chrono::steady_clock::now();

        const auto found = scan64.firstKnown(
            memory64, 0x01020304, 4, 4);

        const auto end = std::chrono::steady_clock::now();

        const auto ms =
            std::chrono::duration_cast<std::chrono::milliseconds>(
                end - start).count();

        check(found == 0, "64 MiB full traversal");

        std::cout << "64 MiB full scan: "
                  << ms << " ms\n";
    }

    std::cout << "PASS: all stage 4 tests passed\n";
    return 0;
}
