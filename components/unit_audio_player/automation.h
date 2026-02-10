#pragma once

#include "unit_audio_player.h"
#include "esphome/core/automation.h"

namespace esphome {
namespace unit_audio_player {

class UnitAudioPlayerFinishedPlaybackTrigger : public Trigger<> {
 public:
  explicit UnitAudioPlayerFinishedPlaybackTrigger(UnitAudioPlayer *parent) {
    parent->add_on_finished_playback_callback([this]() { this->trigger(); });
  }
};

class UnitAudioPlayerMediaInsertedTrigger : public Trigger<> {
 public:
  explicit UnitAudioPlayerMediaInsertedTrigger(UnitAudioPlayer *parent) {
    parent->add_on_media_inserted_callback([this]() { this->trigger(); });
  }
};

class UnitAudioPlayerMediaRemovedTrigger : public Trigger<> {
 public:
  explicit UnitAudioPlayerMediaRemovedTrigger(UnitAudioPlayer *parent) {
    parent->add_on_media_removed_callback([this]() { this->trigger(); });
  }
};

template<typename... Ts> class UnitAudioPlayerIsPlayingCondition : public Condition<Ts...>, public Parented<UnitAudioPlayer> {
 public:
  bool check(Ts... x) override { return this->parent_->is_playing(); }
};

// --- Actions
#define UNIT_AUDIO_PLAYER_SIMPLE_ACTION(ACTION_CLASS, ACTION_METHOD) \
  template<typename... Ts> class ACTION_CLASS : public Action<Ts...>, public Parented<UnitAudioPlayer> { \
   public: \
    void play(Ts... x) override { this->parent_->ACTION_METHOD(); } \
  };

UNIT_AUDIO_PLAYER_SIMPLE_ACTION(UnitAudioPlayerPlayAction, play)
UNIT_AUDIO_PLAYER_SIMPLE_ACTION(UnitAudioPlayerPauseAction, pause)
UNIT_AUDIO_PLAYER_SIMPLE_ACTION(UnitAudioPlayerStopAction, stop)
UNIT_AUDIO_PLAYER_SIMPLE_ACTION(UnitAudioPlayerNextAction, next)
UNIT_AUDIO_PLAYER_SIMPLE_ACTION(UnitAudioPlayerPreviousAction, previous)
UNIT_AUDIO_PLAYER_SIMPLE_ACTION(UnitAudioPlayerVolumeUpAction, volume_up)
UNIT_AUDIO_PLAYER_SIMPLE_ACTION(UnitAudioPlayerVolumeDownAction, volume_down)

#undef UNIT_AUDIO_PLAYER_SIMPLE_ACTION

template<typename... Ts> class UnitAudioPlayerPlayTrackAction : public Action<Ts...>, public Parented<UnitAudioPlayer> {
 public:
  TEMPLATABLE_VALUE(uint16_t, track)
  void play(Ts... x) override { this->parent_->play_track(this->track_.value(x...)); }
};

template<typename... Ts> class UnitAudioPlayerSetVolumeAction : public Action<Ts...>, public Parented<UnitAudioPlayer> {
 public:
  TEMPLATABLE_VALUE(uint8_t, volume)
  void play(Ts... x) override { this->parent_->set_volume(this->volume_.value(x...)); }
};

template<typename... Ts> class UnitAudioPlayerSetLoopModeAction : public Action<Ts...>, public Parented<UnitAudioPlayer> {
 public:
  TEMPLATABLE_VALUE(LoopMode, mode)
  void play(Ts... x) override { this->parent_->set_loop_mode(this->mode_.value(x...)); }
};

}  // namespace unit_audio_player
}  // namespace esphome
