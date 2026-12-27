#include "vent_axia_set.h"
#include "esphome/core/hal.h"
#include "esphome/core/log.h"

namespace esphome::vent_axia_set {

static const char *const TAG = "vent_axia_set";

struct Saved {
  int16_t value[4];
};

void VentAxiaSet::add_number(SetNumber *n, const std::string &screen, bool commissioning) {
  const size_t i = this->engine_.settings.size();
  Setting s;
  s.screen = screen;
  s.commissioning = commissioning;
  this->engine_.settings.push_back(s);
  this->numbers_[i] = n;
  n->setup_index(this, i);
}

void VentAxiaSet::add_select(SetSelect *sel, const std::string &screen, const std::vector<std::string> &options) {
  const size_t i = this->engine_.settings.size();
  Setting s;
  s.screen = screen;
  s.commissioning = false;
  s.options = options;
  this->engine_.settings.push_back(s);
  this->selects_[i] = sel;
  sel->setup_index(this, i);
}

void VentAxiaSet::setup() {
  // The last values seen on the display, so a restart does not leave the entities empty.
  this->saved_ = global_preferences->make_preference<Saved>(0x7A5E7001UL);
  Saved s;
  if (this->saved_.load(&s)) {
    for (size_t i = 0; i < this->engine_.settings.size(); i++) {
      if (s.value[i] >= 0) {
        this->engine_.settings[i].known = s.value[i];
        this->publish_(i);
      }
    }
  }
}

void VentAxiaSet::request(size_t i, int value) {
  ESP_LOGI(TAG, "%s: asked for %d", this->engine_.settings[i].screen.c_str(), value);
  this->engine_.request(i, value);
}

void VentAxiaSet::publish_(size_t i) {
  const Setting &s = this->engine_.settings[i];
  this->shown_[i] = s.known;
  if (this->numbers_[i] != nullptr)
    this->numbers_[i]->publish_state(s.known);
  if (this->selects_[i] != nullptr)
    this->selects_[i]->publish_state((size_t) s.known);
}

void VentAxiaSet::loop() {
  this->engine_.frame(this->listen_->last_frame());
  const View v{millis(), this->listen_->line_1(), this->listen_->line_2(), this->listen_->online(), this->keys_->panel_in_use()};
  this->engine_.update(v, *this);
  const bool active = this->engine_.active();
  this->keys_->lock(active);

  bool changed = false;
  for (size_t i = 0; i < this->engine_.settings.size(); i++) {
    const int known = this->engine_.settings[i].known;
    // After a change that failed, show again what the MVHR really has.
    if (known >= 0 && (known != this->shown_[i] || (this->was_active_ && !active))) {
      changed |= known != this->shown_[i];
      this->publish_(i);
    }
  }
  if (changed) {
    Saved s{{-1, -1, -1, -1}};
    for (size_t i = 0; i < this->engine_.settings.size(); i++)
      s.value[i] = this->engine_.settings[i].known;
    this->saved_.save(&s);
  }
  this->was_active_ = active;
  if (this->engine_.status != this->last_status_) {
    this->last_status_ = this->engine_.status;
    ESP_LOGI(TAG, "%s", this->last_status_.c_str());
    this->status_->publish_state(this->last_status_);
  }
}

void VentAxiaSet::dump_config() {
  ESP_LOGCONFIG(TAG, "Vent-Axia settings from Home Assistant: %u", (unsigned) this->engine_.settings.size());
}

}  // namespace esphome::vent_axia_set
