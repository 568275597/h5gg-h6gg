#include "scanner.h"

#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <vector>

using namespace readonly_scan;

static void putInt(std::vector<uint8_t>& m, size_t p,
                   uint64_t v, uint8_t w) {
    for (uint8_t i = 0; i < w; ++i)
        m[p + i] = static_cast<uint8_t>(v >> (8 * i));
}

static void putFloat(std::vector<uint8_t>& m, size_t p, float v) {
    std::memcpy(m.data() + p, &v, sizeof(v));
}

static void putDouble(std::vector<uint8_t>& m, size_t p, double v) {
    std::memcpy(m.data() + p, &v, sizeof(v));
}

int main() {
    {
        Scanner s;
        std::vector<uint8_t> m(8, 0);
        putInt(m, 0, 0x7f, 1);
        putInt(m, 1, 0x80, 1);
        putInt(m, 2, 0xff, 1);

        assert(s.firstKnownSigned(m, -128, 1) == 1);
        assert(s.candidates()[0].offset == 1);
        assert(s.refineSigned(m, ChangeKind::Unchanged) == 1);
        std::cout << "PASS: signed 8-bit boundary\n";
    }

    {
        Scanner s;
        std::vector<uint8_t> m(8, 0);
        putInt(m, 0, 0x8000, 2);
        putInt(m, 2, 0x7fff, 2);

        assert(s.firstKnownSigned(m, -32768, 2) == 1);
        assert(s.candidates()[0].offset == 0);
        assert(s.refineSigned(m, ChangeKind::Unchanged) == 1);
        std::cout << "PASS: signed 16-bit minimum\n";
    }

    {
        Scanner s;
        std::vector<uint8_t> m(16, 0);
        putInt(m, 0, 0x80000000ULL, 4);
        putInt(m, 4, 0x7fffffffULL, 4);

        assert(s.firstKnownSigned(
            m, std::numeric_limits<int32_t>::min(), 4) == 1);
        assert(s.refineSigned(m, ChangeKind::Unchanged) == 1);
        std::cout << "PASS: signed 32-bit minimum\n";
    }

    {
        Scanner s;
        std::vector<uint8_t> m(16, 0);
        putInt(m, 0, 0x8000000000000000ULL, 8);

        assert(s.firstKnownSigned(
            m, std::numeric_limits<int64_t>::min(), 8) == 1);
        assert(s.refineSigned(m, ChangeKind::Unchanged) == 1);
        std::cout << "PASS: signed 64-bit minimum\n";
    }

    {
        Scanner s;
        std::vector<uint8_t> m(12, 0);
        putFloat(m, 0, 1.25f);
        putFloat(m, 4, 2.50f);
        putFloat(m, 8, 3.75f);

        assert(s.firstUnknownFloat(m, 4, 4) == 3);

        putFloat(m, 0, 1.25f);
        putFloat(m, 4, 2.75f);
        putFloat(m, 8, 3.25f);

        assert(s.refineFloat(m, ChangeKind::Increased) == 1);
        assert(s.floatCandidates()[0].offset == 4);
        std::cout << "PASS: float increase filtering\n";
    }

    {
        Scanner s;
        std::vector<uint8_t> m(24, 0);
        putDouble(m, 0, 1.0);
        putDouble(m, 8, 2.0);
        putDouble(m, 16, 3.0);

        assert(s.firstUnknownFloat(m, 8, 8) == 3);

        putDouble(m, 0, 1.0);
        putDouble(m, 8, 2.0 + 1e-8);
        putDouble(m, 16, 3.0 + 0.5);

        assert(s.refineFloat(
            m, ChangeKind::Changed, 1e-6) == 1);
        assert(s.floatCandidates()[0].offset == 16);
        std::cout << "PASS: double precision tolerance\n";
    }

    {
        Scanner s;
        std::vector<uint8_t> m(16, 0);
        putFloat(m, 0, 1.0f);
        putFloat(m, 4, std::numeric_limits<float>::quiet_NaN());
        putFloat(m, 8, std::numeric_limits<float>::infinity());
        putFloat(m, 12, 2.0f);

        assert(s.firstUnknownFloat(m, 4, 4) == 2);
        std::cout << "PASS: NaN and infinity are ignored\n";
    }

    {
        Scanner s;
        std::vector<uint8_t> m(12, 0);
        putInt(m, 0, 7, 4);
        putInt(m, 4, 7, 4);
        putInt(m, 8, 7, 4);

        assert(s.firstKnown(m, 7, 4, 4) == 3);
        assert(s.candidates()[0].offset == 0);
        assert(s.candidates()[1].offset == 4);
        assert(s.candidates()[2].offset == 8);
        std::cout << "PASS: stride and final boundary\n";
    }

    {
        Scanner s;
        std::vector<uint8_t> m(16, 0);
        putInt(m, 0, 123, 4);
        putInt(m, 8, 123, 4);

        assert(s.firstKnown(m, 123, 4) == 2);

        std::vector<uint8_t> smaller(4, 0);
        assert(s.refine(smaller, ChangeKind::Changed) == 1);
        assert(s.candidates()[0].offset == 0);
        std::cout << "PASS: shortened memory bounds\n";
    }

    {
        Scanner s;
        std::vector<uint8_t> m(8, 0);
        putInt(m, 0, 5, 4);

        assert(s.firstKnown(m, 5, 4) == 1);

        bool rejected = false;
        try {
            s.refine(m, static_cast<ChangeKind>(99));
        } catch (const std::invalid_argument&) {
            rejected = true;
        }

        assert(rejected);
        std::cout << "PASS: invalid change kind rejected\n";
    }

    std::cout << "\nALL STAGE 8 TESTS PASSED\n";
    return 0;
}
