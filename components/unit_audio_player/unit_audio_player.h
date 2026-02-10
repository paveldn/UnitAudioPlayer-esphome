#pragma once

#include "esphome/core/component.h"
#include "esphome/components/uart/uart.h"

namespace esphome {
namespace unit_audio_player {

/// Protocol documentation: 
/// https://m5stack-doc.oss-cn-shenzhen.aliyuncs.com/1155/Unit-AudioPlayer-Protocol-EN.pdf

enum class PlayState : uint8_t {
  STOPPED = 0x00,
  PLAYING = 0x01,
  PAUSED = 0x02,
};

enum class Device : uint8_t {
  USB = 0x00,
  SD = 0x01,
  SPI_FLASH = 0x02,
};

enum LoopMode : uint8_t {
  ALL_LOOP = 0x00,
  SINGLE_LOOP = 0x01,
  FOLDER_LOOP = 0x02,
  SHUFFLE = 0x03,
  SINGLE_STOP = 0x04,
  SEQUENTIAL_STOP = 0x05,
};

class UnitAudioPlayer : public uart::UARTDevice, public PollingComponent {
 public:
  void setup() override;
  void loop() override;
  void dump_config() override;
  void update() override;

  // ---- Play control (CMD 0x04)
  void play();
  void pause();
  void stop();
  void previous();
  void next();
  void play_track(uint16_t track);

  // ---- Volume (CMD 0x06)
  void set_volume(uint8_t volume);  // 0..30
  void volume_up();
  void volume_down();
  void query_volume();

  // ---- Queries (CMD 0x04)
  void query_play_status();
  void query_online_devices();
  void query_total_tracks();
  void query_current_track();

  // ---- Loop mode (CMD 0x0B)
  void set_loop_mode(LoopMode mode);
  void query_loop_mode();

  // ---- State accessors
  bool is_playing() const { return this->is_playing_; }
  PlayState play_state() const { return this->play_state_; }
  uint8_t volume() const { return this->volume_; }  // 255 = unknown
  uint16_t current_track() const { return this->current_track_; }  // 0 = unknown
  uint16_t total_tracks() const { return this->total_tracks_; }  // 0 = unknown
  Device current_device() const { return this->current_device_; }
  LoopMode loop_mode() const { return this->loop_mode_; }

  void add_on_finished_playback_callback(std::function<void()> callback) {
    this->on_finished_playback_callback_.add(std::move(callback));
  }
  void add_on_media_inserted_callback(std::function<void()> callback) {
    this->on_media_inserted_callback_.add(std::move(callback));
  }
  void add_on_media_removed_callback(std::function<void()> callback) {
    this->on_media_removed_callback_.add(std::move(callback));
  }

 protected:
  void send_(uint8_t cmd, const std::vector<uint8_t> &data);

  void process_byte_(uint8_t byte);
  void handle_frame_(uint8_t cmd, const uint8_t *data, uint8_t len);

  uint8_t calc_checksum_(uint8_t cmd, uint8_t inv, uint8_t len, const uint8_t *data) const;

  // Parser state
  uint8_t rx_buf_[40]{};  // protocol max 32 bytes, keep a bit extra
  uint8_t rx_pos_{0};
  uint8_t rx_expected_{0};

  // Device state (use sentinels for unknown)
  bool is_playing_{false};
  PlayState play_state_{PlayState::STOPPED};
  uint8_t volume_{255};  // 255 = unknown
  uint16_t current_track_{0};  // 0 = unknown
  uint16_t total_tracks_{0};  // 0 = unknown
  Device current_device_{Device::SD};
  LoopMode loop_mode_{LoopMode::ALL_LOOP};

  uint32_t last_playing_ms_{0};
  uint16_t last_track_when_playing_{0};

  static constexpr uint32_t FINISHED_TIMEOUT_MS = 3000;

  // Polling state
  uint8_t poll_query_index_{0};
  bool first_update_{true};

  CallbackManager<void()> on_finished_playback_callback_;
  CallbackManager<void()> on_media_inserted_callback_;
  CallbackManager<void()> on_media_removed_callback_;
};

}  // namespace unit_audio_player
}  // namespace esphome
