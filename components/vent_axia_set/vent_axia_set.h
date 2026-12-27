#pragma once
#include "esphome/components/button/button.h"
#include "esphome/components/number/number.h"
#include "esphome/components/select/select.h"
#include "esphome/components/text_sensor/text_sensor.h"
#include "esphome/components/vent_axia_keys/vent_axia_keys.h"
#include "esphome/components/vent_axia_listen/vent_axia_listen.h"
#include "esphome/core/component.h"
#include "esphome/core/preferences.h"
#include "engine.h"

namespace esphome::vent_axia_set {

class SetNumber;
class SetSelect;

class VentAxiaSet : public Component, public Io {
 public:
  void setup() override;
  void loop() override;
  void dump_config() override;
  float get_setup_priority() const override { return setup_priority::DATA; }

  void set_keys(vent_axia_keys::VentAxiaKeys *k) { this->keys_ = k; }
  void set_listen(vent_axia_listen::VentAxiaListen *l) { this->listen_ = l; }
  void set_status(text_sensor::TextSensor *s) { this->status_ = s; }
  void add_number(SetNumber *n, const std::string &screen, bool commissioning);
  void add_select(SetSelect *s, const std::string &screen, const std::vector<std::string> &options);
  void request(size_t i, int value);
  void read_all() { this->engine_.request_read(); }

  bool press(uint8_t key) override { return this->keys_->send(key); }
  void hold(uint8_t key) override { this->keys_->hold(key); }
  void release() override { this->keys_->release(); }
  bool busy() override { return this->keys_->sending(); }

 protected:
  static constexpr size_t MAX = 4;
  void publish_(size_t i);
  Engine engine_;
  vent_axia_keys::VentAxiaKeys *keys_{nullptr};
  vent_axia_listen::VentAxiaListen *listen_{nullptr};
  text_sensor::TextSensor *status_{nullptr};
  SetNumber *numbers_[MAX]{};
  SetSelect *selects_[MAX]{};
  int16_t shown_[MAX]{-1, -1, -1, -1};
  ESPPreferenceObject saved_;
  std::string last_status_;
  bool was_active_{false};
};

class SetNumber : public number::Number {
 public:
  void setup_index(VentAxiaSet *p, size_t i) {
    this->parent_ = p;
    this->index_ = i;
  }

 protected:
  void control(float value) override { this->parent_->request(this->index_, (int) (value + 0.5f)); }
  VentAxiaSet *parent_{nullptr};
  size_t index_{0};
};

class SetSelect : public select::Select {
 public:
  void setup_index(VentAxiaSet *p, size_t i) {
    this->parent_ = p;
    this->index_ = i;
  }

 protected:
  void control(size_t index) override { this->parent_->request(this->index_, index); }
  VentAxiaSet *parent_{nullptr};
  size_t index_{0};
};

class ReadButton : public button::Button {
 public:
  void set_parent(VentAxiaSet *p) { this->parent_ = p; }

 protected:
  void press_action() override { this->parent_->read_all(); }
  VentAxiaSet *parent_{nullptr};
};

}  // namespace esphome::vent_axia_set
