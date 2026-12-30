#include "scanner.h"

#include <cassert>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <vector>

using namespace readonly_scan;

static void put32(std::vector<uint8_t>& m, size_t p, uint32_t v) {
    for (int i = 0; i < 4; ++i)
        m[p + i] = static_cast<uint8_t>(v >> (i * 8));
}

static void putFloat(std::vector<uint8_t>& m, size_t p, float v) {
    std::memcpy(m.data() + p, &v, sizeof(v));
}

int main() {
    const auto invalid = static_cast<ChangeKind>(99);

    {
        Scanner s;
        std::vector<uint8_t> m(16, 0);
        put32(m, 0, 10);
        put32(m, 4, 20);
        put32(m, 8, 30);

        assert(s.firstKnown(m, 10, 4) == 1);

        bool caught = false;
        try { s.refine(m, invalid); }
        catch (const std::invalid_argument&) { caught = true; }

        assert(caught);
        assert(s.candidates().size() == 1);
        assert(s.candidates()[0].offset == 0);
        assert(s.refine(m, ChangeKind::Unchanged) == 1);
        std::cout << "PASS: unsigned candidates preserved\n";
    }

    {
        Scanner s;
        std::vector<uint8_t> m(16, 0);
        put32(m, 0, static_cast<uint32_t>(-10));
        put32(m, 4, static_cast<uint32_t>(-20));

        assert(s.firstKnownSigned(m, -10, 4) == 1);

        bool caught = false;
        try { s.refineSigned(m, invalid); }
        catch (const std::invalid_argument&) { caught = true; }

        assert(caught);
        assert(s.candidates().size() == 1);
        assert(s.refineSigned(m, ChangeKind::Unchanged) == 1);
        std::cout << "PASS: signed candidates preserved\n";
    }

    {
        Scanner s;
        std::vector<uint8_t> m(16, 0);
        putFloat(m, 0, 1.5f);
        putFloat(m, 4, 2.5f);

        assert(s.firstKnownFloat(m, 1.5, 4) == 1);

        bool caught = false;
        try { s.refineFloat(m, invalid); }
        catch (const std::invalid_argument&) { caught = true; }

        assert(caught);
        assert(s.floatCandidates().size() == 1);
        assert(s.refineFloat(m, ChangeKind::Unchanged) == 1);
        std::cout << "PASS: float candidates preserved\n";
    }

    {
        Scanner s;
        std::vector<uint8_t> m(8, 0);
        putFloat(m, 0, 3.5f);

        assert(s.firstKnownFloat(m, 3.5, 4) == 1);

        bool caught = false;
        try { s.refineFloat(m, ChangeKind::Changed, -0.1); }
        catch (const std::invalid_argument&) { caught = true; }

        assert(caught);
        assert(s.floatCandidates().size() == 1);
        assert(s.refineFloat(m, ChangeKind::Unchanged) == 1);
        std::cout << "PASS: invalid tolerance preserves candidates\n";
    }

    std::cout << "\nALL STAGE 8B TESTS PASSED\n";
    return 0;
}
