#include "unit_audio_player.h"
#include "esphome/core/log.h"
#include <algorithm>

namespace esphome {
namespace unit_audio_player {

static const char *const TAG = "unit_audio_player";

void UnitAudioPlayer::setup() {}

void UnitAudioPlayer::dump_config() {
  ESP_LOGCONFIG(TAG, "Unit Audio Player (N930X):");
  this->check_uart_settings(9600);
}

uint8_t UnitAudioPlayer::calc_checksum_(uint8_t cmd, uint8_t inv, uint8_t len, const uint8_t *data) const {
  uint16_t sum = cmd + inv + len;
  for (uint8_t i = 0; i < len; i++)
    sum += data[i];
  return static_cast<uint8_t>(sum & 0xFF);
}

void UnitAudioPlayer::send_(uint8_t cmd, const std::vector<uint8_t> &data) {
  const uint8_t inv = static_cast<uint8_t>(~cmd);
  const uint8_t len = static_cast<uint8_t>(data.size());

  // frame = cmd, inv, len, data..., checksum
  std::vector<uint8_t> frame;
  frame.reserve(3 + data.size() + 1);
  frame.push_back(cmd);
  frame.push_back(inv);
  frame.push_back(len);
  frame.insert(frame.end(), data.begin(), data.end());
  frame.push_back(this->calc_checksum_(cmd, inv, len, data.data()));

  ESP_LOGV(TAG, "TX cmd=0x%02X len=%u", cmd, len);
  this->write_array(frame.data(), frame.size());
}

void UnitAudioPlayer::update() {
  // On first update, query total tracks (startup)
  if (this->first_update_) {
    this->first_update_ = false;
    this->query_total_tracks();
    return;
  }

  switch (this->poll_query_index_) {
    case 0:
      this->query_play_status();
      break;
    case 1:
      this->query_current_track();
      break;
    case 2:
      this->query_volume();
      break;
    case 3:
      this->query_loop_mode();
      break;
    case 4:
      this->query_total_tracks();
      break;
  }
  this->poll_query_index_ = (this->poll_query_index_ + 1) % 5;
}

void UnitAudioPlayer::loop() {
  // Process incoming UART data
  while (this->available()) {
    uint8_t byte;
    if (!this->read_byte(&byte))
      break;
    this->process_byte_(byte);
  }
}

// ---- Public API
void UnitAudioPlayer::query_play_status() { this->send_(0x04, {0x00}); }
void UnitAudioPlayer::play() { this->send_(0x04, {0x01}); }
void UnitAudioPlayer::pause() { this->send_(0x04, {0x02}); }
void UnitAudioPlayer::stop() { this->send_(0x04, {0x03}); }
void UnitAudioPlayer::previous() { this->send_(0x04, {0x04}); }
void UnitAudioPlayer::next() { this->send_(0x04, {0x05}); }
void UnitAudioPlayer::play_track(uint16_t track) {
  this->send_(0x04, {0x06, static_cast<uint8_t>(track >> 8), static_cast<uint8_t>(track & 0xFF)});
}

void UnitAudioPlayer::query_online_devices() { this->send_(0x04, {0x08}); }
void UnitAudioPlayer::query_total_tracks() { this->send_(0x04, {0x0D}); }
void UnitAudioPlayer::query_current_track() { this->send_(0x04, {0x0E}); }

void UnitAudioPlayer::query_volume() { this->send_(0x06, {0x00}); }
void UnitAudioPlayer::set_volume(uint8_t volume) {
  volume = std::min<uint8_t>(volume, 30);
  this->send_(0x06, {0x01, volume});
}
void UnitAudioPlayer::volume_up() { this->send_(0x06, {0x02}); }
void UnitAudioPlayer::volume_down() { this->send_(0x06, {0x03}); }

void UnitAudioPlayer::query_loop_mode() { this->send_(0x0B, {0x00}); }
void UnitAudioPlayer::set_loop_mode(LoopMode mode) { this->send_(0x0B, {0x01, static_cast<uint8_t>(mode)}); }

// ---- RX parsing
void UnitAudioPlayer::process_byte_(uint8_t byte) {
  // protocol: CMD, INV, LEN, DATA..., CHK
  // We resync at any position by treating a plausible CMD byte as new start.
  // CMD values are not bounded in spec, but control set is small; we accept any and validate INV+CHK.

  if (this->rx_pos_ == 0) {
    this->rx_buf_[0] = byte;
    this->rx_pos_ = 1;
    this->rx_expected_ = 0;
    return;
  }

  // Store byte
  if (this->rx_pos_ >= sizeof(this->rx_buf_)) {
    this->rx_pos_ = 0;
    return;
  }
  this->rx_buf_[this->rx_pos_++] = byte;

  if (this->rx_pos_ == 2) {
    // INV
    return;
  }

  if (this->rx_pos_ == 3) {
    // LEN
    uint8_t len = this->rx_buf_[2];
    // total bytes = 3 header + len data + 1 checksum
    this->rx_expected_ = static_cast<uint8_t>(3 + len + 1);
    // Spec says max 32 bytes total including checksum; be tolerant but cap buffer.
    if (this->rx_expected_ > sizeof(this->rx_buf_)) {
      this->rx_pos_ = 0;
    }
    return;
  }

  if (this->rx_expected_ != 0 && this->rx_pos_ >= this->rx_expected_) {
    // frame complete
    const uint8_t cmd = this->rx_buf_[0];
    const uint8_t inv = this->rx_buf_[1];
    const uint8_t len = this->rx_buf_[2];
    const uint8_t *data = &this->rx_buf_[3];
    const uint8_t chk = this->rx_buf_[3 + len];

    const uint8_t expected_inv = static_cast<uint8_t>(~cmd);
    const uint8_t expected_chk = this->calc_checksum_(cmd, inv, len, data);

    if (inv != expected_inv) {
      ESP_LOGW(TAG, "RX bad inv for cmd=0x%02X (inv=0x%02X expected=0x%02X)", cmd, inv, expected_inv);
      this->rx_pos_ = 0;
      return;
    }
    if (chk != expected_chk) {
      ESP_LOGW(TAG, "RX bad checksum cmd=0x%02X (got=0x%02X expected=0x%02X)", cmd, chk, expected_chk);
      this->rx_pos_ = 0;
      return;
    }

    ESP_LOGV(TAG, "RX cmd=0x%02X len=%u", cmd, len);
    this->handle_frame_(cmd, data, len);

    this->rx_pos_ = 0;
    this->rx_expected_ = 0;
  }
}

void UnitAudioPlayer::handle_frame_(uint8_t cmd, const uint8_t *data, uint8_t len) {
  // Special async notifications / errors
  if (cmd == 0xAA && len >= 2 && data[0] == 0xFF) {
    ESP_LOGE(TAG, "Device error code: 0x%02X", data[1]);
    return;
  }
  if (cmd == 0xBB) {
    // Media status notification: [status_code]
    if (len >= 1) {
      const uint8_t status = data[0];
      if (status == 0x02) {
        ESP_LOGI(TAG, "Media inserted");
        this->query_total_tracks();
        this->on_media_inserted_callback_.call();
      } else if (status == 0x03) {
        ESP_LOGI(TAG, "Media removed");
        this->on_media_removed_callback_.call();
      } else {
        ESP_LOGD(TAG, "Media status notification: 0x%02X", status);
      }
    }
    return;
  }

  if (cmd == 0x04 && len >= 2) {
    const uint8_t sub = data[0];
    switch (sub) {
      case 0x00: {  // play status query response: [0x00][state]
        this->play_state_ = static_cast<PlayState>(data[1]);
        const bool now_playing = (this->play_state_ == PlayState::PLAYING);
        const uint32_t now_ms = millis();

        if (now_playing) {
          this->is_playing_ = true;
          this->last_playing_ms_ = now_ms;
          if (this->current_track_ != 0)
            this->last_track_when_playing_ = this->current_track_;
        } else {
          // Paused or stopped
          const bool was_playing = this->is_playing_;
          this->is_playing_ = false;

          // Polling-based fallback: detect transition PLAYING -> STOPPED
          if (was_playing && this->play_state_ == PlayState::STOPPED) {
            // Debounce: only fire after timeout has elapsed since we last saw PLAYING.
            if (now_ms - this->last_playing_ms_ >= FINISHED_TIMEOUT_MS) {
              ESP_LOGD(TAG, "Assuming playback finished (no async event). Track=%u", this->last_track_when_playing_);
              this->on_finished_playback_callback_.call();
            }
          }
        }
        break;
      }
      case 0x01:  // play command ack
        this->play_state_ = PlayState::PLAYING;
        this->is_playing_ = true;
        this->last_playing_ms_ = millis();
        break;
      case 0x02:  // pause command ack
        this->play_state_ = PlayState::PAUSED;
        this->is_playing_ = false;
        break;
      case 0x03:  // stop command ack
        this->play_state_ = PlayState::STOPPED;
        this->is_playing_ = false;
        break;
      case 0x06:  // play track command ack: [0x06][H][L]
        if (len >= 3) {
          this->current_track_ = (static_cast<uint16_t>(data[1]) << 8) | data[2];
          this->play_state_ = PlayState::PLAYING;
          this->is_playing_ = true;
          this->last_playing_ms_ = millis();
          this->last_track_when_playing_ = this->current_track_;
        }
        break;
      case 0x0D: {  // total tracks: [0x0D][H][L]
        if (len >= 3)
          this->total_tracks_ = (static_cast<uint16_t>(data[1]) << 8) | data[2];
        break;
      }
      case 0x0E: {  // current track: [0x0E][H][L]
        if (len >= 3)
          this->current_track_ = (static_cast<uint16_t>(data[1]) << 8) | data[2];
        break;
      }
      case 0x09: {  // current device: [0x09][drive]
        this->current_device_ = static_cast<Device>(data[1]);
        break;
      }
      default:
        break;
    }
    return;
  }

  if (cmd == 0x06 && len >= 2) {
    const uint8_t sub = data[0];
    if (sub == 0x00) {  // volume query response
      this->volume_ = data[1];
    } else if (sub == 0x01 && len >= 2) {  // set volume command ack
      this->volume_ = data[1];
    } else if (sub == 0x02 || sub == 0x03) {  // volume up/down command ack
      if (len >= 2)
        this->volume_ = data[1];
    }
    return;
  }

  if (cmd == 0x0B && len >= 2) {
    const uint8_t sub = data[0];
    if (sub == 0x00) {  // loop mode query response
      this->loop_mode_ = static_cast<LoopMode>(data[1]);
    } else if (sub == 0x01 && len >= 2) {  // set loop mode command ack
      this->loop_mode_ = static_cast<LoopMode>(data[1]);
    }
    return;
  }
}

}  // namespace unit_audio_player
}  // namespace esphome
