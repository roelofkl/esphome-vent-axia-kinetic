#pragma once
// Changes a setting the way a person would: press, look at the display, only then press again.
// Screens, choices and blinking as seen on this unit on 26 and 27 Dec 2026, and as in Vent-Axia manual 439817.
#include <cstdint>
#include <cstdlib>
#include <string>
#include <vector>

namespace esphome::vent_axia_set {

enum Key : uint8_t { DOWN = 0x01, UP = 0x02, SET = 0x04, ENTER_MENU = 0x07 };

struct Io {
  virtual bool press(uint8_t key) = 0;  // short press; false if it could not be sent
  virtual void hold(uint8_t key) = 0;
  virtual void release() = 0;
  virtual bool busy() = 0;
};

struct Setting {
  std::string screen;                // first display line
  bool commissioning;                // else the everyday menu
  std::vector<std::string> options;  // empty for a number
  int lo, hi;
  int known{-1};   // last value seen steady on the display (index for options)
  int wanted{-1};  // waiting to be set
  bool reading{false};
};

struct View {
  uint32_t now;
  std::string l1, l2;
  bool online;        // the MVHR's display data is arriving
  bool panel_in_use;  // somebody pressed a button on the panel
};

class Engine {
 public:
  std::vector<Setting> settings;
  std::string status{"Ready"};
  bool active() const { return this->step_ != IDLE; }

  void request(size_t i, int value) {
    this->settings[i].wanted = value;
  }
  void request_read() {
    for (auto &s : this->settings)
      s.reading = true;
  }

  void update(const View &v, Io &io) {
    this->observe_(v);
    if (this->step_ == IDLE) {
      this->maybe_start_(v, io);
      return;
    }
    if (v.panel_in_use)
      return this->stop_(io, "Stopped: someone is using the panel");
    if (!v.online || v.now - this->seen_ > 3000)
      return this->stop_(io, "Stopped: no data from the MVHR, check the panel");
    if (this->step_ != LEAVE && v.now - this->started_ > 150000)
      return this->fail_(v, io, "took too long");
    switch (this->step_) {
      case ENTER: return this->enter_(v, io);
      case MOVE: return this->move_(v, io);
      case CHECK: return this->check_(v, io);
      case OPEN: return this->open_(v, io);
      case ADJUST: return this->adjust_(v, io);
      case SAVE: return this->save_(v, io);
      case LEAVE: return this->leave_(v, io);
      default: return;
    }
  }
  void frame(uint32_t now) { this->seen_ = now; }

 protected:
  enum Step { IDLE, ENTER, MOVE, CHECK, OPEN, ADJUST, SAVE, LEAVE };

  // The top line of the home screen alternates every 3 seconds with these when the bypass is open or filters are due.
  static bool notice_(const std::string &s) { return s == "Summer Bypass On" || s.compare(0, 12, "Check Filter") == 0; }
  static bool home_(const std::string &s) {
    return notice_(s) || (s.size() > 7 && s.compare(s.size() - 7, 7, "Airflow") == 0);
  }
  static int index_(const std::vector<std::string> &v, const std::string &s) {
    for (size_t i = 0; i < v.size(); i++)
      if (v[i] == s)
        return i;
    return -1;
  }
  const std::vector<std::string> &menu_() const {
    static const std::vector<std::string> USER = {"Set Clock", "Summer Bypass", "Indoor Temp"};
    static const std::vector<std::string> COMM = {"Boost Supply", "Boost Extract", "Normal Supply", "Normal Extract",
                                                  "Low Supply",   "Low Extract",   "Ckr Hood Supply"};
    return this->settings[this->cur_].commissioning ? COMM : USER;
  }
  // The value on the display: -1 blank (blinking), -2 something unexpected.
  static int value_(const Setting &s, const std::string &l2) {
    if (!s.options.empty())
      return l2.empty() ? -1 : (index_(s.options, l2) >= 0 ? index_(s.options, l2) : -2);
    if (l2.empty() || l2[0] < '0' || l2[0] > '9')
      return l2.size() <= 2 ? -1 : -2;
    return std::atoi(l2.c_str());
  }

  void observe_(const View &v) {
    if (v.l1 != this->l1_ || v.l2 != this->l2_) {
      if (v.l1 != this->l1_)
        this->blank_ = 0;
      this->l1_ = v.l1;
      this->l2_ = v.l2;
      this->changed_ = v.now;
    }
    for (auto &s : this->settings) {
      if (s.screen != v.l1)
        continue;
      const int x = value_(s, v.l2);
      if (x == -1)
        this->blank_ = v.now;
      else if (x >= 0 && this->steady_(v)) {
        s.known = x;  // also learns what somebody sets at the panel
        s.reading = false;
      }
    }
  }
  bool steady_(const View &v) const { return v.now - this->changed_ >= 1100 && (this->blank_ == 0 || v.now - this->blank_ >= 1100); }
  // Nothing on the display has changed for a while, so no value is open for changing. This holds for every screen,
  // also ones this code does not know. Up and Down are pressed only then, except in adjust_().
  bool quiet_(const View &v) const { return v.now - this->changed_ >= 700; }
  bool blinking_(const View &v) const { return this->blank_ != 0 && v.now - this->blank_ < 900; }

  bool pending_(const Setting &s) const { return s.wanted >= 0 || s.reading; }
  std::string text_(const Setting &s, int x) const {
    if (x < 0)
      return "?";
    return s.options.empty() ? std::to_string(x) : s.options[x];
  }

  void maybe_start_(const View &v, Io &io) {
    for (size_t i = 0; i < this->settings.size(); i++) {
      if (!this->pending_(this->settings[i]))
        continue;
      if (!v.online) {
        this->drop_all_();
        this->status = "Not done: no data from the MVHR";
        return;
      }
      if (notice_(v.l1))
        return;  // Normal or Low shows again within 3 seconds
      if (v.l1 != "Normal Airflow" && v.l1 != "Low Airflow") {
        this->drop_all_();
        this->status = "Not done: the MVHR is showing " + v.l1;
        return;
      }
      if (v.panel_in_use || io.busy())
        return;  // a moment later
      this->started_ = v.now;
      this->error_ = false;
      this->select_(i, v);
      this->go_(ENTER, v);
      if (this->settings[i].commissioning)
        io.hold(ENTER_MENU);
      else
        this->press_(DOWN, v, io);
      return;
    }
  }
  void select_(size_t i, const View &v) {
    this->cur_ = i;
    Setting &s = this->settings[i];
    this->goal_ = s.wanted;
    s.wanted = -1;
    this->saved_ = this->restoring_ = this->touched_ = false;
    this->closes_ = 0;
    this->status = this->goal_ < 0 ? "Reading " + s.screen : "Setting " + s.screen + " to " + this->text_(s, this->goal_);
  }
  void drop_all_() {
    for (auto &s : this->settings) {
      s.wanted = -1;
      s.reading = false;
    }
  }
  void go_(Step s, const View &v) {
    this->step_ = s;
    this->holding_ = false;
    this->tries_ = 0;
    this->acted_ = v.now;
    this->from_ = v.l1;
    this->fresh_ = true;
  }
  void press_(uint8_t key, const View &v, Io &io) {
    if (!io.press(key))
      return;
    this->tries_++;
    this->acted_ = v.now;
    this->from_ = v.l1;
    this->fresh_ = false;
  }
  // Not before the last press has gone out and the display has had time to follow.
  bool settled_(const View &v, Io &io, uint32_t ms) const { return !io.busy() && v.now - this->acted_ >= ms; }

  void stop_(Io &io, const std::string &why) {
    io.release();
    this->drop_all_();
    this->step_ = IDLE;
    this->holding_ = false;
    this->status = why;
  }
  void fail_(const View &v, Io &io, const std::string &why) {
    io.release();
    this->drop_all_();
    this->error_ = true;
    this->result_ = "Failed, " + this->settings[this->cur_].screen + ": " + why;
    this->status = this->result_;
    this->go_(LEAVE, v);
  }
  void next_(const View &v, Io &io) {
    const bool comm = this->settings[this->cur_].commissioning;
    for (size_t i = 0; i < this->settings.size(); i++) {
      if (this->settings[i].commissioning == comm && this->pending_(this->settings[i])) {
        this->select_(i, v);
        this->go_(MOVE, v);
        return;
      }
    }
    this->go_(LEAVE, v);
  }

  // Outdoor Temp is a sub-screen of Indoor Temp: confirming Indoor Temp always opens it, ready for changing. Set closes it unchanged, which
  // is safe only because Up and Down have not been pressed there.
  void close_open_(const View &v, Io &io) {
    if ((this->touched_ && this->on_screen_(v)) || this->closes_ >= 3)
      return this->stop_(io, "Check the panel: " + v.l1 + " was left open");
    if (!io.press(SET))
      return;
    this->closes_++;
    this->acted_ = v.now;
  }

  void enter_(const View &v, Io &io) {
    if (index_(this->menu_(), v.l1) >= 0) {
      io.release();
      this->go_(MOVE, v);
    } else if (this->settings[this->cur_].commissioning) {
      if (v.now - this->acted_ > 9000)
        this->fail_(v, io, "the menu did not open");
    } else if (!home_(v.l1)) {
      this->fail_(v, io, "unexpected screen " + v.l1);
    } else if (this->settled_(v, io, 2500)) {
      if (this->tries_ >= 3)
        return this->fail_(v, io, "the menu did not open");
      this->press_(DOWN, v, io);
    }
  }
  void move_(const View &v, Io &io) {
    if (!this->settled_(v, io, 700))
      return;
    if (!this->quiet_(v)) {
      if (this->settled_(v, io, 1500))
        this->close_open_(v, io);
      return;
    }
    if (v.l1 == "Outdoor Temp" && this->fresh_)  // closed, but still shown: Up goes back to Indoor Temp
      return this->press_(UP, v, io);
    const int at = index_(this->menu_(), v.l1), to = index_(this->menu_(), this->settings[this->cur_].screen);
    if (at < 0)
      return this->fail_(v, io, "unexpected screen " + v.l1);
    if (at == to)
      return this->go_(CHECK, v);
    if (v.l1 != this->from_)
      this->tries_ = 0;
    else if (!this->fresh_ && !this->settled_(v, io, 2500))
      return;
    if (this->tries_ >= 4)
      return this->fail_(v, io, "stuck on " + v.l1);
    this->press_(to > at ? DOWN : UP, v, io);
  }
  bool on_screen_(const View &v) const { return v.l1 == this->settings[this->cur_].screen; }
  void check_(const View &v, Io &io) {
    Setting &s = this->settings[this->cur_];
    if (!this->on_screen_(v))
      return this->go_(MOVE, v);
    const int x = value_(s, v.l2);
    if (x < 0 || !this->steady_(v)) {
      if (v.now - this->acted_ > 6000)
        this->fail_(v, io, "could not read it");
      return;
    }
    if (this->goal_ < 0 || x == this->goal_) {
      if (this->restoring_) {
        this->error_ = true;
        this->result_ = "Failed, " + s.screen + ": the MVHR would not take it, back at " + this->text_(s, x);
      } else if (!this->error_) {
        this->result_ = (this->goal_ < 0 ? "Read " : "Done, ") + s.screen + (this->goal_ < 0 ? ": " : " is ") + this->text_(s, x);
      }
      return this->next_(v, io);
    }
    if (this->saved_)
      return this->fail_(v, io, "it did not stay, it shows " + this->text_(s, x));
    this->original_ = x;
    this->go_(OPEN, v);
  }
  void open_(const View &v, Io &io) {
    if (!this->on_screen_(v))
      return this->fail_(v, io, "unexpected screen " + v.l1);
    if (this->tries_ > 0 && this->blinking_(v)) {
      this->value_now_ = this->original_;
      return this->go_(ADJUST, v);
    }
    if (this->fresh_ || this->settled_(v, io, 2500)) {
      if (this->tries_ >= 3)
        return this->fail_(v, io, "it could not be opened for a change");
      this->press_(SET, v, io);
    }
  }
  void adjust_(const View &v, Io &io) {
    const Setting &s = this->settings[this->cur_];
    if (!this->on_screen_(v))
      return this->fail_(v, io, "unexpected screen " + v.l1);
    if (!this->blinking_(v))
      return this->fail_(v, io, "the change was cut short");
    const int x = value_(s, v.l2);
    if (x == -2)
      return this->fail_(v, io, "unexpected value " + v.l2);
    if (x >= 0 && x != this->value_now_) {
      this->value_now_ = x;
      this->tries_ = 0;
      this->fresh_ = true;
    }
    if (this->value_now_ == this->goal_) {
      // A late press could still move it: look for a full blink before saving.
      if (this->settled_(v, io, 1300) && x == this->goal_)
        this->go_(SAVE, v);
      return;
    }
    if (!this->settled_(v, io, this->fresh_ ? 450 : 1800))
      return;
    if (this->tries_ >= 4) {
      if (this->restoring_)
        return this->stop_(io, "Check the panel: " + s.screen + " was left open");
      this->goal_ = this->original_;
      this->restoring_ = true;
      this->tries_ = 0;
      return;
    }
    this->touched_ = true;
    this->press_(this->goal_ > this->value_now_ ? UP : DOWN, v, io);
  }
  void save_(const View &v, Io &io) {
    if (!this->on_screen_(v)) {  // saved, and moved on by itself
      this->saved_ = true;
      this->touched_ = false;
      return this->go_(MOVE, v);
    }
    if (this->tries_ > 0 && this->settled_(v, io, 600) && this->steady_(v)) {
      this->saved_ = true;
      this->touched_ = false;
      return this->go_(CHECK, v);
    }
    if (this->fresh_ || (this->settled_(v, io, 3000) && this->blinking_(v))) {
      if (this->tries_ >= 3)
        return this->stop_(io, "Check the panel: " + this->settings[this->cur_].screen + " was left open");
      this->press_(SET, v, io);
    }
  }
  void leave_(const View &v, Io &io) {
    if (home_(v.l1)) {
      io.release();
      this->step_ = IDLE;
      this->status = this->result_;
      return;
    }
    if (this->holding_) {
      if (v.now - this->acted_ > 9000) {
        io.release();
        this->holding_ = false;
        if (++this->tries_ >= 3)
          this->stop_(io, "Check the panel: the menu is still open");
      }
      return;
    }
    if (!this->settled_(v, io, 700))
      return;
    if (!this->quiet_(v)) {
      if (this->settled_(v, io, 1500))
        this->close_open_(v, io);
      return;
    }
    if (v.l1 == "Boost Supply") {
      io.hold(UP);
      this->holding_ = true;
      this->acted_ = v.now;
      return;
    }
    if (v.l1 != this->from_)
      this->tries_ = 0;
    else if (!this->fresh_ && !this->settled_(v, io, 2500))
      return;
    if (this->tries_ >= 5)
      return this->stop_(io, "Check the panel: the menu is still open");
    this->press_(UP, v, io);
  }

  Step step_{IDLE};
  size_t cur_{0};
  int goal_{-1}, original_{-1}, value_now_{-1}, tries_{0};
  bool saved_{false}, restoring_{false}, fresh_{true}, error_{false};
  bool holding_{false}, touched_{false};
  int closes_{0};
  uint32_t acted_{0}, started_{0}, changed_{0}, blank_{0}, seen_{0};
  std::string from_, l1_, l2_, result_;
};

}  // namespace esphome::vent_axia_set
