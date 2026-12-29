#pragma once
#include <string>
#include <vector>
#include "esphome/core/component.h"
#include "esphome/components/uart/uart.h"
#include "esphome/components/button/button.h"
#include "esphome/components/media_player/media_player.h"
#include "esphome/components/select/select.h"
#include "esphome/components/text_sensor/text_sensor.h"
#include "esphome/components/binary_sensor/binary_sensor.h"

namespace esphome::bose_av35 {
class BosePlayer;
class BoseInput;
class BoseAV35 : public Component, public uart::UARTDevice {
 public:
  void setup() override;
  void dump_config() override;
  void resync();
  void loop() override;
  void enqueue(uint8_t key);
  void add_input(uint8_t source, uint8_t key, const std::string &name) {
    inputs_.push_back({source, key, name});
  }
  void select_input(size_t index) {
    if (index < inputs_.size()) enqueue(inputs_[index].key);
  }
  void set_level(float volume);
  void request_mute(bool muted);
  void set_timing(uint16_t hold, uint16_t gap, uint16_t timeout, uint16_t poll) {
    hold_ = hold; gap_ = gap; timeout_ = timeout; poll_ = poll;
  }
  void set_player(BosePlayer *v) { player_ = v; }
  void set_input(BoseInput *v) { input_ = v; }
  void set_mode(text_sensor::TextSensor *v) { mode_ = v; }
  void set_source_name(text_sensor::TextSensor *v) { source_ = v; }
  void set_ready(binary_sensor::BinarySensor *v) { ready_ = v; }
  void set_errors(text_sensor::TextSensor *v) { errors_ = v; }
  void set_uptime(text_sensor::TextSensor *v) { uptime_ = v; }
 protected:
  enum State : uint8_t { UNKNOWN, STARTING, RUNNING, OFF, FAULT };
  enum Kind : uint8_t { KEY, LEVEL, SYS, SOURCE, VOLUME, ROOM, ECHO, UPTIME };
  struct Command { Kind kind; uint8_t value; };
  struct Input { uint8_t source, key; std::string name; };
  std::vector<Input> inputs_;
  void push_(Kind kind, uint8_t value = 0);
  void set_operating_state_(State s);
  void receive_(uint8_t b, uint32_t now);
  void send_(Command c, uint32_t now);
  void finish_(uint32_t now);
  void fail_(const char *why);
  void sync_(uint32_t now);
  void refresh_();
  BosePlayer *player_{nullptr};
  BoseInput *input_{nullptr};
  text_sensor::TextSensor *mode_{nullptr}, *source_{nullptr};
  binary_sensor::BinarySensor *ready_{nullptr};
  text_sensor::TextSensor *errors_{nullptr}, *uptime_{nullptr};
  State state_{UNKNOWN};
  Command queue_[16]{}, active_{};
  uint8_t head_{0}, count_{0}, rx_[255]{}, used_{0}, opcode_{0}, phase_{0};
  uint16_t hold_{20}, gap_{100}, timeout_{1500}, poll_{5000}, cooldown_{0};
  uint32_t sent_{0}, started_{0}, finished_{0}, last_poll_{0}, boot_{0}, last_uptime_{0}, faults_{0};
  bool waiting_{false}, cooling_{false}, got_reply_{false}, echo_{false}, queried_uptime_{false};
  int8_t mute_request_{-1};
};

class BoseButton : public button::Button {
 public:
  BoseButton(BoseAV35 *parent, uint8_t key) : parent_(parent), key_(key) {}
 protected:
  void press_action() override { parent_->enqueue(key_); }
  BoseAV35 *parent_;
  uint8_t key_;
};

class BosePlayer : public media_player::MediaPlayer {
 public:
  explicit BosePlayer(BoseAV35 *hub) : hub_(hub) {
    volume = 0;
    state = media_player::MEDIA_PLAYER_STATE_OFF;
  }
  media_player::MediaPlayerTraits get_traits() override;
  bool is_muted() const override { return muted_; }
  void report_mute(bool value) { muted_ = value; publish_state(); }
 protected:
  void control(const media_player::MediaPlayerCall &call) override;
  BoseAV35 *hub_;
  bool muted_{false};
};

class BoseInput : public select::Select {
 public:
  explicit BoseInput(BoseAV35 *hub) : hub_(hub) {}
 protected:
  void control(size_t index) override;
  BoseAV35 *hub_;
};
}  // namespace esphome::bose_av35
