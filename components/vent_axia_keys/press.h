#pragma once
// Collects one press: everything received until the line has been quiet for a while.
// Expected packet (alextrical, not yet confirmed on this unit): 8 bytes, 0x04 first, checksum last.
// Packets with a good checksum are counted per kind; anything else is kept as raw hex.
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

namespace esphome::vent_axia_keys {

static constexpr size_t PACKET_LEN = 8;
static constexpr size_t MAX_KINDS = 4;
static constexpr size_t MAX_RAW = 24;

class Press {
 public:
  void feed(uint8_t c) {
    this->total_++;
    this->buf_[this->len_++] = c;
    while (this->len_ > 0 && (this->buf_[0] != 0x04 || this->len_ == PACKET_LEN)) {
      if (this->len_ == PACKET_LEN && this->buf_[0] == 0x04 && this->checksum_ok_()) {
        this->count_();
        this->len_ = 0;
      } else {
        this->reject_();
      }
    }
  }
  bool empty() const { return this->total_ == 0; }
  std::string finish(uint32_t ms) {
    while (this->len_ > 0)
      this->reject_();
    std::string s;
    char b[40];
    for (size_t i = 0; i < this->kinds_; i++) {
      s += hex_(this->kind_[i], PACKET_LEN);
      snprintf(b, sizeof(b), " x%u; ", (unsigned) this->n_[i]);
      s += b;
    }
    if (this->more_) {
      snprintf(b, sizeof(b), "other kinds x%u; ", (unsigned) this->more_);
      s += b;
    }
    if (this->bad_) {
      snprintf(b, sizeof(b), "unknown %u bytes: ", (unsigned) this->bad_);
      s += b + hex_(this->raw_, this->bad_ < MAX_RAW ? this->bad_ : MAX_RAW) + "; ";
    }
    snprintf(b, sizeof(b), "%u ms", (unsigned) ms);
    s += b;
    *this = Press();
    return s;
  }

 protected:
  bool checksum_ok_() const {
    uint16_t sum = 0xFFFF;
    for (size_t i = 0; i < PACKET_LEN - 2; i++)
      sum -= this->buf_[i];
    return sum == ((this->buf_[6] << 8) | this->buf_[7]);
  }
  void count_() {
    for (size_t i = 0; i < this->kinds_; i++) {
      if (std::memcmp(this->kind_[i], this->buf_, PACKET_LEN) == 0) {
        this->n_[i]++;
        return;
      }
    }
    if (this->kinds_ == MAX_KINDS) {
      this->more_++;
      return;
    }
    std::memcpy(this->kind_[this->kinds_], this->buf_, PACKET_LEN);
    this->n_[this->kinds_++] = 1;
  }
  void reject_() {
    if (this->bad_ < MAX_RAW)
      this->raw_[this->bad_] = this->buf_[0];
    this->bad_++;
    std::memmove(this->buf_, this->buf_ + 1, --this->len_);
  }
  static std::string hex_(const uint8_t *p, size_t n) {
    std::string s;
    char b[4];
    for (size_t i = 0; i < n; i++) {
      snprintf(b, sizeof(b), i ? " %02X" : "%02X", p[i]);
      s += b;
    }
    return s;
  }
  uint8_t buf_[PACKET_LEN]{}, kind_[MAX_KINDS][PACKET_LEN]{}, raw_[MAX_RAW]{};
  size_t len_{0}, kinds_{0};
  uint32_t n_[MAX_KINDS]{}, more_{0}, bad_{0}, total_{0};
};

}  // namespace esphome::vent_axia_keys
