#include "vent_axia_listen.h"
#include <cmath>
#include "esphome/core/hal.h"
#include "esphome/core/log.h"

namespace esphome::vent_axia_listen {

static const char *const TAG = "vent_axia_listen";
static constexpr uint32_t TIMEOUT_MS = 30000;  // the MVHR sends about 3 frames a second
static constexpr uint32_t PAUSE_MS = 1000;     // a longer gap than this between frames is reported

void VentAxiaListen::setup() {
  if (this->connected_ != nullptr)
    this->connected_->publish_initial_state(false);
}

void VentAxiaListen::loop() {
  size_t todo = this->available();
  uint8_t c;
  while (todo-- > 0 && this->read_byte(&c)) {
    if (this->parser_.feed(c)) {
      const uint32_t now = millis();
      const std::string rejected = this->parser_.take_rejected();
      if (!rejected.empty() && this->last_frame_ != 0 && this->unread_ != nullptr)  // not the half frame at start-up
        this->unread_->publish_state(rejected);
      if (this->last_frame_ != 0 && now - this->last_frame_ > PAUSE_MS && this->last_pause_ != nullptr)
        this->last_pause_->publish_state((now - this->last_frame_) / 1000.0f);
      this->last_frame_ = now;
      if (!this->online_)
        this->set_online_(true);
      this->publish_();
    }
  }
  if (this->online_ && millis() - this->last_frame_ > TIMEOUT_MS) {
    ESP_LOGW(TAG, "No data from the MVHR for 30 s");
    this->set_online_(false);
  }
}

void VentAxiaListen::set_online_(bool online) {
  this->online_ = online;
  if (this->connected_ != nullptr)
    this->connected_->publish_state(online);
  this->last_airflow_ = -1;
  this->last_1_.clear();
  this->last_2_.clear();
  if (!online && this->airflow_ != nullptr)
    this->airflow_->publish_state(NAN);  // shows as unknown, not as an old reading
}

void VentAxiaListen::publish_() {
  if (this->parser_.line1 != this->last_1_ || this->parser_.line2 != this->last_2_) {
    this->last_1_ = this->parser_.line1;
    this->last_2_ = this->parser_.line2;
    if (this->line_1_ != nullptr)
      this->line_1_->publish_state(this->last_1_);
    if (this->line_2_ != nullptr)
      this->line_2_->publish_state(this->last_2_);
  }
  const int pct = this->parser_.airflow();
  if (pct >= 0 && pct != this->last_airflow_) {
    this->last_airflow_ = pct;
    if (this->airflow_ != nullptr)
      this->airflow_->publish_state(pct);
  }
}

void VentAxiaListen::dump_config() {
  ESP_LOGCONFIG(TAG, "Vent-Axia Sentinel Kinetic (listen only)");
  LOG_TEXT_SENSOR("  ", "Line 1", this->line_1_);
  LOG_TEXT_SENSOR("  ", "Line 2", this->line_2_);
  LOG_SENSOR("  ", "Airflow", this->airflow_);
  LOG_SENSOR("  ", "Last pause", this->last_pause_);
  LOG_BINARY_SENSOR("  ", "Connected", this->connected_);
}

}  // namespace esphome::vent_axia_listen
