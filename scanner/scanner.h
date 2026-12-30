
#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

namespace readonly_scan {

enum class ChangeKind { Unchanged, Changed, Increased, Decreased };

struct Candidate {
    std::size_t offset{};
    std::uint64_t snapshot{};
    std::uint8_t width{};
};

struct FloatCandidate {
    std::size_t offset{};
    double snapshot{};
    std::uint8_t width{};
};

class Scanner {
public:
    explicit Scanner(std::size_t candidateLimit = 200000);

    std::size_t firstKnown(
        const std::vector<std::uint8_t>& memory,
        std::uint64_t value,
        std::uint8_t width,
        std::size_t stride = 1);

    std::size_t firstUnknown(
        const std::vector<std::uint8_t>& memory,
        std::uint8_t width,
        std::size_t stride = 1);

    std::size_t refine(
        const std::vector<std::uint8_t>& memory,
        ChangeKind kind);

    // Signed integer scanning
    std::size_t firstKnownSigned(
        const std::vector<std::uint8_t>& memory,
        std::int64_t value,
        std::uint8_t width,
        std::size_t stride = 1);

    std::size_t refineSigned(
        const std::vector<std::uint8_t>& memory,
        ChangeKind kind);

    // Floating-point scanning
    std::size_t firstKnownFloat(
        const std::vector<std::uint8_t>& memory,
        double value,
        std::uint8_t width,
        std::size_t stride = 1,
        double tolerance = 0.0001);

    std::size_t firstUnknownFloat(
        const std::vector<std::uint8_t>& memory,
        std::uint8_t width,
        std::size_t stride = 1);

    std::size_t refineFloat(
        const std::vector<std::uint8_t>& memory,
        ChangeKind kind,
        double tolerance = 0.0001);

    const std::vector<Candidate>& candidates() const noexcept {
        return candidates_;
    }

    const std::vector<FloatCandidate>& floatCandidates() const noexcept {
        return floatCandidates_;
    }

    bool truncated() const noexcept { return truncated_; }
    bool floatTruncated() const noexcept { return floatTruncated_; }

    void clear();

private:
    static bool validWidth(std::uint8_t width) noexcept;
    static bool validFloatWidth(std::uint8_t width) noexcept;

    static std::uint64_t readValue(
        const std::vector<std::uint8_t>& memory,
        std::size_t offset,
        std::uint8_t width);

    static std::int64_t toSigned(
        std::uint64_t value,
        std::uint8_t width);

    static double readFloat(
        const std::vector<std::uint8_t>& memory,
        std::size_t offset,
        std::uint8_t width);

    std::size_t limit_;
    bool truncated_{false};
    bool floatTruncated_{false};

    std::vector<Candidate> candidates_;
    std::vector<FloatCandidate> floatCandidates_;
};

}
