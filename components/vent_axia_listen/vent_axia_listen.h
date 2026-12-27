#pragma once
#include "esphome/components/binary_sensor/binary_sensor.h"
#include "esphome/components/sensor/sensor.h"
#include "esphome/components/text_sensor/text_sensor.h"
#include "esphome/components/uart/uart.h"
#include "esphome/core/component.h"
#include "parser.h"

namespace esphome::vent_axia_listen {

// Listen only. There is deliberately no write call anywhere in this component.
class VentAxiaListen : public Component, public uart::UARTDevice {
 public:
  void setup() override;
  void loop() override;
  void dump_config() override;
  float get_setup_priority() const override { return setup_priority::DATA; }
  const std::string &line_1() const { return this->last_1_; }
  const std::string &line_2() const { return this->last_2_; }
  bool online() const { return this->online_; }
  uint32_t last_frame() const { return this->last_frame_; }
  void set_line_1(text_sensor::TextSensor *s) { this->line_1_ = s; }
  void set_line_2(text_sensor::TextSensor *s) { this->line_2_ = s; }
  void set_airflow(sensor::Sensor *s) { this->airflow_ = s; }
  void set_unread(text_sensor::TextSensor *s) { this->unread_ = s; }
  void set_last_pause(sensor::Sensor *s) { this->last_pause_ = s; }
  void set_connected(binary_sensor::BinarySensor *s) { this->connected_ = s; }

 protected:
  void publish_();
  void set_online_(bool online);
  FrameParser parser_;
  text_sensor::TextSensor *line_1_{nullptr};
  text_sensor::TextSensor *line_2_{nullptr};
  sensor::Sensor *airflow_{nullptr};
  sensor::Sensor *last_pause_{nullptr};
  text_sensor::TextSensor *unread_{nullptr};
  binary_sensor::BinarySensor *connected_{nullptr};
  std::string last_1_, last_2_;
  int last_airflow_{-1};
  uint32_t last_frame_{0};
  bool online_{false};
};

}  // namespace esphome::vent_axia_listen
