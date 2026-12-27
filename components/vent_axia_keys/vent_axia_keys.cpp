#include "vent_axia_keys.h"
#include "esphome/core/hal.h"
#include "esphome/core/log.h"

namespace esphome::vent_axia_keys {

static const char *const TAG = "vent_axia_keys";
static constexpr uint32_t QUIET_MS = 200;     // a held button repeats about every 26 ms
static constexpr uint32_t LONGEST_MS = 15000;  // report at least this often if the line never goes quiet

void VentAxiaKeys::forward_(size_t n) {
  if (n == 0)
    return;
  this->forward_to_->write_array(this->relay_.data(), n);
  this->relay_.sent();
}

static constexpr uint16_t PRESS_PACKETS = 10;   // a real short press was 7 to 12
static constexpr uint16_t HOLD_PACKETS = 380;  // lets go by itself after about 10 s
static constexpr uint32_t REPEAT_MS = 26;      // as the panel does
static constexpr uint32_t PANEL_QUIET_MS = 500;  // someone is at the panel: leave it alone

bool VentAxiaKeys::panel_in_use() const { return this->panel_seen_ && millis() - this->panel_last_ < PANEL_QUIET_MS; }

void VentAxiaKeys::press(uint8_t key) {
  if (this->locked_) {
    ESP_LOGW(TAG, "Press %02X ignored: a setting is being changed", key);
    return;
  }
  this->send(key);
}

bool VentAxiaKeys::send(uint8_t key) {
  if (this->forward_to_ == nullptr)
    return false;
  if (this->left_ > 0) {
    ESP_LOGW(TAG, "Press %02X ignored: the last one is still being sent", key);
    return false;
  }
  if (this->panel_in_use()) {
    ESP_LOGW(TAG, "Press %02X ignored: someone is using the panel", key);
    return false;
  }
  this->key_ = key;
  this->left_ = PRESS_PACKETS;
  this->next_ = millis();
  this->fast_.start();
  return true;
}

void VentAxiaKeys::hold(uint8_t key) {
  if (this->send(key))
    this->left_ = HOLD_PACKETS;
}

void VentAxiaKeys::send_press_() {
  if (this->left_ == 0 || (int32_t) (millis() - this->next_) < 0)
    return;
  uint8_t p[PACKET_LEN] = {0x04, 0x06, 0x5F, 0xFB, 0xF6, this->key_, 0, 0};
  uint16_t sum = 0xFFFF;
  for (size_t i = 0; i < PACKET_LEN - 2; i++)
    sum -= p[i];
  p[6] = sum >> 8;
  p[7] = sum & 0xFF;
  this->forward_to_->write_array(p, PACKET_LEN);
  this->next_ = millis() + REPEAT_MS;
  if (--this->left_ == 0) {
    ESP_LOGD(TAG, "Pressed %02X", this->key_);
    if (this->press_.empty())
      this->fast_.stop();
  }
}

void VentAxiaKeys::loop() {
  size_t todo = this->available();
  uint8_t c;
  while (todo-- > 0 && this->read_byte(&c)) {
    this->last_ = millis();
    this->panel_last_ = this->last_;
    this->panel_seen_ = true;
    if (this->left_ > 0) {
      ESP_LOGW(TAG, "Press %02X stopped: the panel was used", this->key_);
      this->left_ = 0;
    }
    if (this->press_.empty())
      this->first_ = this->last_;
    this->press_.feed(c);
    if (this->forward_to_ != nullptr)
      this->forward_(this->relay_.feed(c, this->last_));
  }
  this->send_press_();
  if (this->press_.empty())
    return;
  this->fast_.start();  // no 16 ms loop delay while a button is down
  if (this->forward_to_ != nullptr)
    this->forward_(this->relay_.idle(millis()));
  const uint32_t now = millis();
  if (now - this->last_ > QUIET_MS || now - this->first_ > LONGEST_MS) {
    this->last_press_->publish_state(this->press_.finish(this->last_ - this->first_));
    this->fast_.stop();
  }
}

void VentAxiaKeys::dump_config() {
  ESP_LOGCONFIG(TAG, "Vent-Axia wired remote buttons, handed on to the MVHR: %s", YESNO(this->forward_to_ != nullptr));
  LOG_TEXT_SENSOR("  ", "Last press", this->last_press_);
}

}  // namespace esphome::vent_axia_keys
