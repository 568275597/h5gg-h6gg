
#include "scanner.h"

#include <cmath>
#include <cstring>
#include <stdexcept>
#include <limits>

namespace readonly_scan {
static bool validChangeKind(ChangeKind kind) noexcept {
    switch (kind) {
        case ChangeKind::Unchanged:
        case ChangeKind::Changed:
        case ChangeKind::Increased:
        case ChangeKind::Decreased:
            return true;
    }
    return false;
}

Scanner::Scanner(std::size_t candidateLimit)
    : limit_(candidateLimit) {
    if (limit_ == 0)
        throw std::invalid_argument("candidateLimit must be > 0");
}

bool Scanner::validWidth(std::uint8_t width) noexcept {
    return width == 1 || width == 2 || width == 4 || width == 8;
}

bool Scanner::validFloatWidth(std::uint8_t width) noexcept {
    return width == 4 || width == 8;
}

std::uint64_t Scanner::readValue(
    const std::vector<std::uint8_t>& memory,
    std::size_t offset,
    std::uint8_t width) {

    std::uint64_t value = 0;

    for (std::uint8_t i = 0; i < width; ++i) {
        value |= static_cast<std::uint64_t>(memory[offset + i])
                 << (8U * i);
    }

    return value;
}

std::int64_t Scanner::toSigned(
    std::uint64_t value,
    std::uint8_t width) {

    if (width < 8) {
        const unsigned bits = width * 8U;
        const std::uint64_t signBit = 1ULL << (bits - 1U);

        if (value & signBit)
            value |= (~0ULL << bits);
    }

    std::int64_t result{};
    static_assert(sizeof(result) == sizeof(value));
    std::memcpy(&result, &value, sizeof(result));
    return result;
}

double Scanner::readFloat(
    const std::vector<std::uint8_t>& memory,
    std::size_t offset,
    std::uint8_t width) {

    if (width == 4) {
        float value{};
        std::memcpy(&value, memory.data() + offset, sizeof(value));
        return static_cast<double>(value);
    }

    double value{};
    std::memcpy(&value, memory.data() + offset, sizeof(value));
    return value;
}

void Scanner::clear() {
    candidates_.clear();
    floatCandidates_.clear();
    truncated_ = false;
    floatTruncated_ = false;
}

std::size_t Scanner::firstKnown(
    const std::vector<std::uint8_t>& memory,
    std::uint64_t value,
    std::uint8_t width,
    std::size_t stride) {

    if (!validWidth(width) || stride == 0)
        throw std::invalid_argument("invalid width/stride");

    clear();

    if (memory.size() < width)
        return 0;

    const std::uint64_t mask =
        width == 8 ? UINT64_MAX : ((1ULL << (width * 8U)) - 1ULL);

    value &= mask;

    for (std::size_t offset = 0;
         offset <= memory.size() - width;) {

        if (readValue(memory, offset, width) == value) {
            if (candidates_.size() == limit_) {
                truncated_ = true;
                break;
            }

            candidates_.push_back({offset, value, width});
        }

        if (stride > memory.size() - width - offset)
            break;

        offset += stride;
    }

    return candidates_.size();
}

std::size_t Scanner::firstUnknown(
    const std::vector<std::uint8_t>& memory,
    std::uint8_t width,
    std::size_t stride) {

    if (!validWidth(width) || stride == 0)
        throw std::invalid_argument("invalid width/stride");

    clear();

    if (memory.size() < width)
        return 0;

    for (std::size_t offset = 0;
         offset <= memory.size() - width;) {

        if (candidates_.size() == limit_) {
            truncated_ = true;
            break;
        }

        candidates_.push_back({
            offset,
            readValue(memory, offset, width),
            width
        });

        if (stride > memory.size() - width - offset)
            break;

        offset += stride;
    }

    return candidates_.size();
}

std::size_t Scanner::refine(
    const std::vector<std::uint8_t>& memory,
    ChangeKind kind) {

        if (!validChangeKind(kind))
        throw std::invalid_argument("invalid change kind");

std::vector<Candidate> kept;
    kept.reserve(candidates_.size());

    for (const auto& candidate : candidates_) {
        if (candidate.offset > memory.size() ||
            candidate.width > memory.size() - candidate.offset)
            continue;

        const auto current =
            readValue(memory, candidate.offset, candidate.width);

        bool keep = false;

        switch (kind) {
            case ChangeKind::Unchanged:
                keep = current == candidate.snapshot;
                break;
            case ChangeKind::Changed:
                keep = current != candidate.snapshot;
                break;
            case ChangeKind::Increased:
                keep = current > candidate.snapshot;
                break;
            case ChangeKind::Decreased:
                keep = current < candidate.snapshot;
                break;
        }

        if (keep)
            kept.push_back({candidate.offset, current, candidate.width});
    }

    candidates_.swap(kept);

    // Preserve truncated state until a new scan or clear().
    return candidates_.size();
}

std::size_t Scanner::firstKnownSigned(
    const std::vector<std::uint8_t>& memory,
    std::int64_t value,
    std::uint8_t width,
    std::size_t stride) {

    if (!validWidth(width))
        throw std::invalid_argument("invalid signed width");

    return firstKnown(
        memory,
        static_cast<std::uint64_t>(value),
        width,
        stride);
}

std::size_t Scanner::refineSigned(
    const std::vector<std::uint8_t>& memory,
    ChangeKind kind) {

        if (!validChangeKind(kind))
        throw std::invalid_argument("invalid change kind");

std::vector<Candidate> kept;
    kept.reserve(candidates_.size());

    for (const auto& candidate : candidates_) {
        if (candidate.offset > memory.size() ||
            candidate.width > memory.size() - candidate.offset)
            continue;

        const auto currentRaw =
            readValue(memory, candidate.offset, candidate.width);

        const auto current = toSigned(currentRaw, candidate.width);
        const auto previous = toSigned(
            candidate.snapshot, candidate.width);

        bool keep = false;

        switch (kind) {
            case ChangeKind::Unchanged:
                keep = current == previous;
                break;
            case ChangeKind::Changed:
                keep = current != previous;
                break;
            case ChangeKind::Increased:
                keep = current > previous;
                break;
            case ChangeKind::Decreased:
                keep = current < previous;
                break;
        }

        if (keep)
            kept.push_back({candidate.offset, currentRaw, candidate.width});
    }

    candidates_.swap(kept);
    return candidates_.size();
}

std::size_t Scanner::firstKnownFloat(
    const std::vector<std::uint8_t>& memory,
    double value,
    std::uint8_t width,
    std::size_t stride,
    double tolerance) {
    if (!validFloatWidth(width) || stride == 0 ||
        !std::isfinite(value) ||
        !std::isfinite(tolerance) || tolerance < 0)
        throw std::invalid_argument("invalid float arguments");

    clear();

    if (memory.size() < width)
        return 0;

    if (width == 4)
        value = static_cast<double>(static_cast<float>(value));

    for (std::size_t offset = 0;
         offset <= memory.size() - width;) {

        const double current = readFloat(memory, offset, width);

        if (std::isfinite(current) &&
            std::fabs(current - value) <= tolerance) {

            if (floatCandidates_.size() == limit_) {
                floatTruncated_ = true;
                break;
            }

            floatCandidates_.push_back({offset, current, width});
        }

        if (stride > memory.size() - width - offset)
            break;

        offset += stride;
    }

    return floatCandidates_.size();
}

std::size_t Scanner::firstUnknownFloat(
    const std::vector<std::uint8_t>& memory,
    std::uint8_t width,
    std::size_t stride) {

    if (!validFloatWidth(width) || stride == 0)
        throw std::invalid_argument("invalid float width/stride");

    clear();

    if (memory.size() < width)
        return 0;

    for (std::size_t offset = 0;
         offset <= memory.size() - width;) {

        const double current = readFloat(memory, offset, width);

        if (std::isfinite(current)) {
            if (floatCandidates_.size() == limit_) {
                floatTruncated_ = true;
                break;
            }

            floatCandidates_.push_back({offset, current, width});
        }

        if (stride > memory.size() - width - offset)
            break;

        offset += stride;
    }

    return floatCandidates_.size();
}

std::size_t Scanner::refineFloat(
    const std::vector<std::uint8_t>& memory,
    ChangeKind kind,
    double tolerance) {
    if (!validChangeKind(kind))
        throw std::invalid_argument("invalid change kind");


    if (!std::isfinite(tolerance) || tolerance < 0)
        throw std::invalid_argument("invalid float tolerance");

    std::vector<FloatCandidate> kept;
    kept.reserve(floatCandidates_.size());

    for (const auto& candidate : floatCandidates_) {
        if (candidate.offset > memory.size() ||
            candidate.width > memory.size() - candidate.offset)
            continue;

        const double current =
            readFloat(memory, candidate.offset, candidate.width);

        if (!std::isfinite(current))
            continue;

        bool keep = false;

        switch (kind) {
            case ChangeKind::Unchanged:
                keep = std::fabs(current - candidate.snapshot) <= tolerance;
                break;
            case ChangeKind::Changed:
                keep = std::fabs(current - candidate.snapshot) > tolerance;
                break;
            case ChangeKind::Increased:
                keep = current > candidate.snapshot + tolerance;
                break;
            case ChangeKind::Decreased:
                keep = current < candidate.snapshot - tolerance;
                break;
        }

        if (keep)
            kept.push_back({
                candidate.offset,
                current,
                candidate.width
            });
    }

    floatCandidates_.swap(kept);
    return floatCandidates_.size();
}

}
