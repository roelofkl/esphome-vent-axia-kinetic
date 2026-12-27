#pragma once
#include "esphome/components/button/button.h"
#include "esphome/components/text_sensor/text_sensor.h"
#include "esphome/components/uart/uart.h"
#include "esphome/core/component.h"
#include "esphome/core/helpers.h"
#include "press.h"
#include "relay.h"

namespace esphome::vent_axia_keys {

// Writes only if forward_to is set, and then only two things: the bytes the panel has just sent, unchanged, and
// short presses of one of the four panel buttons asked for by Home Assistant. The panel always wins.
class VentAxiaKeys : public Component, public uart::UARTDevice {
 public:
  void loop() override;
  void dump_config() override;
  float get_setup_priority() const override { return setup_priority::DATA; }
  void set_forward_to(uart::UARTComponent *u) { this->forward_to_ = u; }
  // For a person's button in Home Assistant: refused while a setting is being changed.
  void press(uint8_t key);
  // For vent_axia_set.
  bool send(uint8_t key);
  void hold(uint8_t key);
  void release() { this->left_ = 0; }
  bool sending() const { return this->left_ > 0; }
  void lock(bool on) { this->locked_ = on; }
  bool panel_in_use() const;
  void set_last_press(text_sensor::TextSensor *s) { this->last_press_ = s; }

 protected:
  void forward_(size_t n);
  void send_press_();
  uint8_t key_{0};
  uint16_t left_{0};
  uint32_t next_{0}, panel_last_{0};
  bool panel_seen_{false}, locked_{false};
  Relay relay_;
  uart::UARTComponent *forward_to_{nullptr};
  HighFrequencyLoopRequester fast_;
  Press press_;
  text_sensor::TextSensor *last_press_{nullptr};
  uint32_t first_{0}, last_{0};
};

class KeyButton : public button::Button {
 public:
  void setup_key(VentAxiaKeys *parent, uint8_t key) {
    this->parent_ = parent;
    this->key_ = key;
  }

 protected:
  void press_action() override { this->parent_->press(this->key_); }
  VentAxiaKeys *parent_{nullptr};
  uint8_t key_{0};
};

}  // namespace esphome::vent_axia_keys
