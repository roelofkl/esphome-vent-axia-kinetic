#pragma once
// Hands the panel's bytes on unchanged, one whole packet at a time, so the MVHR never sees a gap inside a packet.
// Anything that is not a normal button packet is handed on as it came, once the line has been quiet for a moment.
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace esphome::vent_axia_keys {

class Relay {
 public:
  static constexpr size_t PACKET = 8, ROOM = 64;
  static constexpr uint32_t GAP_MS = 12;
  // Returns how many bytes at data() are ready to send (0 = wait).
  size_t feed(uint8_t c, uint32_t now) {
    this->buf_[this->len_++] = c;
    this->last_ = now;
    if (this->len_ == PACKET && this->buf_[0] == 0x04)
      return this->len_;
    return this->len_ == ROOM ? this->len_ : 0;
  }
  size_t idle(uint32_t now) const { return this->len_ > 0 && now - this->last_ >= GAP_MS ? this->len_ : 0; }
  bool pending() const { return this->len_ > 0; }
  const uint8_t *data() const { return this->buf_; }
  void sent() { this->len_ = 0; }

 protected:
  uint8_t buf_[ROOM]{};
  size_t len_{0};
  uint32_t last_{0};
};

}  // namespace esphome::vent_axia_keys
