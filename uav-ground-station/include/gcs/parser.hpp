#pragma once
#include <cstdint>
#include <functional>
#include <optional>
#include <vector>

#include "gcs/messages.hpp"

namespace gcs {

struct LinkStats {
    std::uint32_t frames_ok = 0;
    std::uint32_t crc_errors = 0;
    std::uint32_t unknown_msgs = 0;
    std::uint32_t dropped_frames = 0;  // inferred from sequence-number gaps
    std::uint32_t bytes_discarded = 0; // noise between frames
};

// Byte-at-a-time state machine. Survives line noise, truncated frames and
// corrupt checksums, and resynchronises on the next start byte.
class StreamParser {
public:
    std::optional<Frame> push(std::uint8_t byte);
    std::vector<Frame> push(const std::vector<std::uint8_t>& bytes);
    const LinkStats& stats() const { return stats_; }

private:
    enum class State { Idle, Length, Body };
    void reset();
    std::optional<Frame> finish();

    State state_ = State::Idle;
    std::vector<std::uint8_t> buf_;
    std::size_t expected_total_ = 0;
    std::optional<std::uint8_t> last_seq_;
    LinkStats stats_;
};

}  // namespace gcs
