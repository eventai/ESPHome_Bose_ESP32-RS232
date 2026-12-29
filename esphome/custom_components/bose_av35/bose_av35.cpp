#include "bose_av35.h"
#include <cstdio>
#include "esphome/core/hal.h"
#include "esphome/core/log.h"

namespace esphome::bose_av35 {
using namespace media_player;
static const char *const TAG = "bose_av35";
static void publish_uptime(text_sensor::TextSensor *sensor, uint32_t ms) {
  const unsigned total = ms / 1000U;
  const unsigned minutes = total / 60U % 60U;
  const unsigned hours = total / 3600U % 24U;
  char out[32];
  if (total >= 86400U)
    std::snprintf(out, sizeof(out), "%u d %u h %u min", total / 86400U, hours, minutes);
  else if (total >= 3600U)
    std::snprintf(out, sizeof(out), "%u h %u min", hours, minutes);
  else if (total >= 60U)
    std::snprintf(out, sizeof(out), "%u min %u s", minutes, total % 60U);
  else
    std::snprintf(out, sizeof(out), "%u s", total);
  sensor->publish_state(out);
}
static bool wakes(uint8_t k) {
  // Physical remote keys can wake the console even for hidden inputs.
  switch (k) {
    case 0x8C: case 0x4C: case 0xD3: case 0x0E: case 0xB3:
    case 0x12: case 0x13: case 0x15: case 0x52: case 0x09:
    case 0x0A: case 0x25: case 0x28: return true;
    default: return false;
  }
}
void BoseInput::control(size_t index) {
  hub_->select_input(index);
}
MediaPlayerTraits BosePlayer::get_traits() {
  MediaPlayerTraits t;
  t.clear_feature_flags(BASE_MEDIA_PLAYER_FEATURES);
  t.add_feature_flags(MediaPlayerEntityFeature::VOLUME_SET | MediaPlayerEntityFeature::VOLUME_MUTE |
                      MediaPlayerEntityFeature::VOLUME_STEP | MediaPlayerEntityFeature::TURN_ON |
                      MediaPlayerEntityFeature::TURN_OFF);
  return t;
}
void BosePlayer::control(const MediaPlayerCall &call) {
  if (call.get_command().has_value()) {
    switch (*call.get_command()) {
      case MEDIA_PLAYER_COMMAND_TURN_ON: hub_->enqueue(0x8C); break;
      case MEDIA_PLAYER_COMMAND_TURN_OFF: hub_->enqueue(0xCC); return;
      case MEDIA_PLAYER_COMMAND_TOGGLE: hub_->enqueue(0x4C); break;
      case MEDIA_PLAYER_COMMAND_VOLUME_UP: hub_->enqueue(3); break;
      case MEDIA_PLAYER_COMMAND_VOLUME_DOWN: hub_->enqueue(2); break;
      case MEDIA_PLAYER_COMMAND_MUTE: hub_->request_mute(true); break;
      case MEDIA_PLAYER_COMMAND_UNMUTE: hub_->request_mute(false); break;
      default: break;
    }
  }
  if (call.get_volume().has_value()) hub_->set_level(*call.get_volume());
}
void BoseAV35::dump_config() {
  ESP_LOGCONFIG(TAG, "Bose AV35 v3.1 | inputs=%u | timeout=%u ms", unsigned(inputs_.size()), unsigned(timeout_));
}
void BoseAV35::setup() {
  set_operating_state_(UNKNOWN);
  if (errors_) errors_->publish_state("0");
}
void BoseAV35::set_operating_state_(State s) {
  static const char *const names[] = {"Unknown","Starting","Running","Off","Communication error"};
  state_ = s;
  if (mode_) mode_->publish_state(names[s]);
  if (ready_) ready_->publish_state(s == RUNNING);
  if (s == OFF || s == FAULT || s == UNKNOWN) {
    phase_ = 0;
    mute_request_ = -1;
    count_ = 0;
    if (source_) source_->publish_state(s == OFF ? "N/A" : "Unknown");
  }
  // HA cannot map NONE. Retain the last power indication during faults
  // and startup. The mode sensor reports actual communication status.
  if (player_ && (s == RUNNING || s == OFF)) {
    player_->state = s == RUNNING ? MEDIA_PLAYER_STATE_ON : MEDIA_PLAYER_STATE_OFF;
    player_->publish_state();
  }
}
void BoseAV35::fail_(const char *why) {
  ESP_LOGW(TAG, "%s (op=01%02X)", why, opcode_);
  ++faults_;
  if (errors_) {
    char count[11];
    std::snprintf(count, sizeof(count), "%u", static_cast<unsigned>(faults_));
    errors_->publish_state(count);
  }
}
void BoseAV35::push_(Kind kind, uint8_t value) {
  if (count_ == 16) { fail_("Queue full"); return; }
  queue_[(head_ + count_) % 16] = {kind, value};
  ++count_;
}
void BoseAV35::enqueue(uint8_t key) {
  if (key == 0xCC) {
    count_ = 0;
    mute_request_ = -1;
    if ((state_ == OFF && !waiting_) ||
        (waiting_ && active_.kind == KEY && active_.value == 0xCC)) return;
  } else if (state_ == OFF && !wakes(key) && !count_ && !waiting_) return;
  push_(KEY, key);
}
void BoseAV35::set_level(float volume) {
  if (!(volume >= 0 && volume <= 1) || state_ != RUNNING) return;
  uint8_t level = uint8_t(volume * 100 + 0.5f);
  if (count_ && queue_[(head_ + count_ - 1) % 16].kind == LEVEL)
    queue_[(head_ + count_ - 1) % 16].value = level;
  else push_(LEVEL, level);
}
void BoseAV35::request_mute(bool muted) {
  if (state_ != RUNNING) return;
  mute_request_ = muted ? 1 : 0;
  refresh_();
}
void BoseAV35::refresh_() {
  if (state_ == RUNNING) phase_ = 1;
}
void BoseAV35::send_(Command c, uint32_t now) {
  // Protocol sections 6.2, 6.3, 6.4, 6.8 and 6.11-13.
  uint8_t data[11] = {7,0,1,0,0,0,0,0,0,0,0};
  switch (c.kind) {
    case KEY:
      data[0]=11; data[3]=4; data[4]=c.value; data[5]=1;
      data[6]=uint8_t(hold_); data[7]=uint8_t(hold_ >> 8); break;
    case LEVEL: data[3]=0x15; data[4]=1; data[5]=c.value; break;
    case SYS: data[3]=0x1D; break;
    case SOURCE: data[0]=8; data[3]=10; data[5]=data[6]=0x18; break;
    case VOLUME: data[3]=0x15; data[5]=0x1E; break;
    case ROOM: data[0]=8; data[3]=0x11; data[5]=2; break;
    case ECHO: data[3]=0x1B; data[4]=1; data[5]=13; break;
    case UPTIME: data[0]=6; data[3]=0x24; break;
  }
  for (int i=0; i<data[0]-1; ++i) data[data[0]-1] ^= data[i];
  opcode_ = data[3];
  active_ = c;
  waiting_ = true;
  got_reply_ = false;
  sent_ = now;
  write_array(data, data[0]);
}
void BoseAV35::finish_(uint32_t now) {
  waiting_ = false;
  finished_ = now;
  cooling_ = true;
  cooldown_ = gap_ + (active_.kind == KEY ? hold_ : 0);
}
void BoseAV35::receive_(uint8_t b, uint32_t now) {
  if (!used_) {
    if (b < 4) return;
    started_ = now;
  }
  rx_[used_++] = b;
  if (used_ < rx_[0]) return;
  used_ = 0;
  const uint8_t status = rx_[1], op = rx_[3], len = rx_[0];
  if (!(status & 2)) return;
  if (status & 0x80) {
    fail_("Console error");
    if (waiting_ && rx_[2] == 1 && op == opcode_) {
      finish_(now);
      if (active_.kind != ECHO && active_.kind != UPTIME) set_operating_state_(FAULT);
    }
    return;
  }
  if (rx_[2] != 1) return;
  if (status & 8) {
    if (op == 2) { echo_ = false; set_operating_state_(UNKNOWN); return; }
    if (op != 4 || len != 8 || rx_[4] != 0 || rx_[7] != 0) return;
    uint8_t k = rx_[6];
    if (waiting_ && active_.kind == KEY && k == active_.value) return;
    if (cooling_ && active_.kind == KEY && k == active_.value) return;
    if (k == 0xCC) set_operating_state_(OFF);
    else if (wakes(k) && state_ != RUNNING && state_ != STARTING) {
      set_operating_state_(STARTING); boot_ = last_poll_ = now;
    } else refresh_();
    return;
  }
  if (!waiting_) return;
  if (state_ == OFF && active_.kind != KEY) {
    if (op == 0 && len == 4) finish_(now);
    return;
  }
  if (op == 0 && len == 4) {
    finish_(now);
    switch (active_.kind) {
      case KEY: {
        const uint8_t k = active_.value;
        if (k == 0xCC) { set_operating_state_(OFF); return; }
        if (wakes(k) && state_ != RUNNING) {
          set_operating_state_(STARTING); boot_ = last_poll_ = now;
        } else if (state_ == UNKNOWN || state_ == FAULT) {
          set_operating_state_(STARTING); boot_ = last_poll_ = now;
        } else refresh_();
        if (wakes(k) && cooldown_ < 750) cooldown_ = 750;
        return;
      }
      case LEVEL: refresh_(); return;
      case ECHO: case UPTIME: return;
      default:
        if (!got_reply_) { fail_("Ready without valid reply"); set_operating_state_(FAULT); }
    }
    return;
  }
  if (op != opcode_) return;
  switch (active_.kind) {
    case SYS:
      if (len != 5 || rx_[4] > 1) return;
      if (rx_[4] == 1) { set_operating_state_(RUNNING); refresh_(); }
      break;
    case SOURCE: {
      if (len != 8) return;
      if (!rx_[4]) { set_operating_state_(OFF); break; }
      size_t i = 0;
      while (i < inputs_.size() && inputs_[i].source != rx_[4]) ++i;
      if (i < inputs_.size()) {
        if (input_) input_->publish_state(i);
        if (source_) source_->publish_state(inputs_[i].name.c_str());
      } else if (source_) {
        char label[] = "Source 0x00";
        static constexpr char digits[] = "0123456789ABCDEF";
        label[9] = digits[rx_[4] >> 4];
        label[10] = digits[rx_[4] & 15];
        source_->publish_state(label);
      }
      break;
    }
    case VOLUME:
      if (len != 5 || rx_[4] > 100) return;
      if (player_) { player_->volume = rx_[4] / 100.0f; player_->publish_state(); }
      break;
    case ROOM: {
      if (len != 7) return;
      bool muted = (rx_[5] & 1) != 0;
      if (player_) player_->report_mute(muted);
      if (mute_request_ >= 0 && muted != bool(mute_request_)) push_(KEY, 1);
      mute_request_ = -1;
      break;
    }
    case UPTIME:
      if (len != 8) return;
      if (uptime_) {
        uint32_t ms = 0;
        for (int i = 7; i >= 4; --i) ms = (ms << 8) | rx_[i];
        publish_uptime(uptime_, ms);
      }
      break;
    default: return;
  }
  got_reply_ = true;
}

void BoseAV35::resync() {
  if (waiting_ || count_) {
    ESP_LOGW(TAG, "Sync skipped: command pending");
    return;
  }
  set_operating_state_(STARTING);
  boot_ = millis();
  last_poll_ = boot_ - 1000;
  echo_ = false;
}

void BoseAV35::sync_(uint32_t now) {
  if (state_ == STARTING) {
    if (now - boot_ >= 20000) { set_operating_state_(UNKNOWN); return; }
    if (now - last_poll_ >= 1000) { last_poll_ = now; send_({SYS,0}, now); }
    return;
  }
  if (state_ != RUNNING) return;
  if (!phase_ && now - last_poll_ >= poll_) phase_ = 1;
  if (phase_) {
    const Kind order[] = {SOURCE, VOLUME, ROOM};
    send_({order[phase_-1],0}, now);
    if (++phase_ == 4) { phase_ = 0; last_poll_ = now; }
  } else if (!echo_) {
    echo_ = true;
    send_({ECHO,0}, now);
  } else if (uptime_ && (!queried_uptime_ || now - last_uptime_ >= 90000)) {
    queried_uptime_ = true;
    last_uptime_ = now;
    send_({UPTIME,0}, now);
  }
}

void BoseAV35::loop() {
  const uint32_t now = millis();
  uint8_t byte_in;
  for (unsigned i = 0; i < 256 && available() && read_byte(&byte_in); ++i)
    receive_(byte_in, now);
  if (used_ && now - started_ > 320) {
    used_ = 0;
    fail_("Incomplete frame");
  }
  if (waiting_ && now - sent_ >= timeout_) {
    fail_("Ready timeout");
    used_ = 0;
    finish_(now);
    set_operating_state_(FAULT);
  }
  if (cooling_ && now - finished_ >= cooldown_) cooling_ = false;
  if (waiting_ || cooling_ || used_) return;
  if (count_ && (state_ != STARTING || (queue_[head_].kind == KEY && queue_[head_].value == 0xCC))) {
    Command c = queue_[head_];
    head_ = (head_ + 1) % 16;
    --count_;
    send_(c, now);
  } else sync_(now);
}
}  // namespace esphome::bose_av35
