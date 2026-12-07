#include "gcs/parser.hpp"

#include "gcs/codec.hpp"
#include "gcs/crc.hpp"

namespace gcs {

void StreamParser::reset() {
    state_ = State::Idle;
    buf_.clear();
    expected_total_ = 0;
}

std::optional<Frame> StreamParser::push(std::uint8_t byte) {
    switch (state_) {
        case State::Idle:
            if (byte == kStartByte) {
                buf_.assign(1, byte);
                state_ = State::Length;
            } else {
                ++stats_.bytes_discarded;
            }
            return std::nullopt;
        case State::Length:
            buf_.push_back(byte);
            expected_total_ = kHeaderLen + byte + kCrcLen;
            state_ = State::Body;
            return std::nullopt;
        case State::Body:
            buf_.push_back(byte);
            if (buf_.size() < expected_total_) return std::nullopt;
            auto frame = finish();
            reset();
            return frame;
    }
    return std::nullopt;
}

std::vector<Frame> StreamParser::push(const std::vector<std::uint8_t>& bytes) {
    std::vector<Frame> out;
    for (auto b : bytes)
        if (auto f = push(b)) out.push_back(std::move(*f));
    return out;
}

std::optional<Frame> StreamParser::finish() {
    const std::uint8_t len = buf_[1];
    const std::uint8_t msg_id = buf_[5];

    auto extra = crc_extra(msg_id);
    if (!extra) {
        ++stats_.unknown_msgs;
        return std::nullopt;
    }

    Crc16 crc;
    crc.accumulate(buf_.data() + 1, kHeaderLen - 1 + len);
    crc.accumulate(*extra);
    const std::size_t crc_pos = kHeaderLen + len;
    const auto received = static_cast<std::uint16_t>(buf_[crc_pos] | (buf_[crc_pos + 1] << 8));
    if (received != crc.value()) {
        ++stats_.crc_errors;
        return std::nullopt;
    }

    auto payload = decode_payload(msg_id, buf_.data() + kHeaderLen, len);
    if (!payload) {
        ++stats_.unknown_msgs;
        return std::nullopt;
    }

    const std::uint8_t seq = buf_[2];
    if (last_seq_) {
        const auto gap = static_cast<std::uint8_t>(seq - *last_seq_ - 1);  // wraps at 256
        stats_.dropped_frames += gap;
    }
    last_seq_ = seq;
    ++stats_.frames_ok;

    return Frame{seq, buf_[3], buf_[4], *payload};
}

}  // namespace gcs
