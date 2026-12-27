#pragma once
// Frame format worked out by alextrical/ESPHome-Vent-Axia-Sentinel-Kinetic; confirmed on this unit 26 Dec 2026.
// 41 bytes: 0x02, 4 bytes, separator, 16 characters, separator, 16 characters, 2 checksum bytes.
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

namespace esphome::vent_axia_listen {

static constexpr size_t FRAME_LEN = 41;

class FrameParser {
 public:
  // Feed one byte. Returns true when it completes a valid frame.
  bool feed(uint8_t c) {
    this->buf_[this->len_++] = c;
    for (;;) {
      this->resync_();
      if (this->len_ < FRAME_LEN)
        return false;
      if (this->checksum_ok_()) {
        this->line1 = trim_(this->buf_ + 6);
        this->line2 = trim_(this->buf_ + 23);
        this->len_ = 0;
        return true;
      }
      this->drop_(1);  // false start: try the next 0x02 in what we already have
    }
  }

  // Airflow in percent, or -1 when the display is showing something else (menus, diagnostics).
  int airflow() const {
    if (this->line1.find("Airflow") == std::string::npos)
      return -1;
    const size_t pct = this->line2.find('%');
    if (pct == std::string::npos || pct == 0)
      return -1;
    int value = 0, scale = 1;
    size_t i = pct;
    while (i > 0 && scale <= 100 && this->line2[i - 1] >= '0' && this->line2[i - 1] <= '9') {
      value += (this->line2[--i] - '0') * scale;
      scale *= 10;
    }
    return (scale == 1 || value > 100) ? -1 : value;
  }

  std::string line1, line2;

  // Bytes that belonged to no valid frame since the last call, as text and hex. Empty if there were none.
  std::string take_rejected() {
    std::string s;
    if (this->rejected_ > 0) {
      const size_t n = this->rejected_ < KEEP ? this->rejected_ : KEEP;
      char b[16];
      snprintf(b, sizeof(b), "%u: ", (unsigned) this->rejected_);
      s = b;
      for (size_t i = 0; i < n; i++)
        s += (this->keep_[i] >= 32 && this->keep_[i] < 127) ? static_cast<char>(this->keep_[i]) : '.';
      s += " |";
      for (size_t i = 0; i < n; i++) {
        snprintf(b, sizeof(b), " %02X", this->keep_[i]);
        s += b;
      }
    }
    this->rejected_ = 0;
    return s;
  }

 protected:
  static constexpr size_t KEEP = 50;
  void drop_(size_t n) {
    for (size_t i = 0; i < n; i++, this->rejected_++) {
      if (this->rejected_ < KEEP)
        this->keep_[this->rejected_] = this->buf_[i];
    }
    this->len_ -= n;
    std::memmove(this->buf_, this->buf_ + n, this->len_);
  }
  void resync_() {
    size_t i = 0;
    while (i < this->len_ && this->buf_[i] != 0x02)
      i++;
    if (i)
      this->drop_(i);
  }
  bool checksum_ok_() const {
    uint16_t sum = 0xFFFF;
    for (size_t i = 0; i < FRAME_LEN - 2; i++)
      sum -= this->buf_[i];
    return sum == ((this->buf_[39] << 8) | this->buf_[40]);
  }
  static std::string trim_(const uint8_t *p) {
    std::string s;
    for (size_t i = 0; i < 16; i++)
      s += (p[i] >= 32 && p[i] < 127) ? static_cast<char>(p[i]) : ' ';
    const size_t a = s.find_first_not_of(' ');
    return a == std::string::npos ? "" : s.substr(a, s.find_last_not_of(' ') - a + 1);
  }

  uint8_t buf_[FRAME_LEN]{}, keep_[KEEP]{};
  uint32_t rejected_{0};
  size_t len_{0};
};

}  // namespace esphome::vent_axia_listen
