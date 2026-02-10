import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import uart
from esphome.const import CONF_ID, CONF_TRIGGER_ID, CONF_UPDATE_INTERVAL
from esphome import automation

DEPENDENCIES = ["uart"]
MULTI_CONF = True

unit_audio_player_ns = cg.esphome_ns.namespace("unit_audio_player")

UnitAudioPlayer = unit_audio_player_ns.class_(
    "UnitAudioPlayer",
    cg.PollingComponent,
    uart.UARTDevice,
)

# Triggers / conditions
UnitAudioPlayerFinishedPlaybackTrigger = unit_audio_player_ns.class_(
    "UnitAudioPlayerFinishedPlaybackTrigger", automation.Trigger.template()
)
UnitAudioPlayerMediaInsertedTrigger = unit_audio_player_ns.class_(
    "UnitAudioPlayerMediaInsertedTrigger", automation.Trigger.template()
)
UnitAudioPlayerMediaRemovedTrigger = unit_audio_player_ns.class_(
    "UnitAudioPlayerMediaRemovedTrigger", automation.Trigger.template()
)
UnitAudioPlayerIsPlayingCondition = unit_audio_player_ns.class_(
    "UnitAudioPlayerIsPlayingCondition", automation.Condition
)

# Enums
LoopMode = unit_audio_player_ns.enum("LoopMode")
LOOP_MODE = {
    "ALL_LOOP": LoopMode.ALL_LOOP,
    "SINGLE_LOOP": LoopMode.SINGLE_LOOP,
    "FOLDER_LOOP": LoopMode.FOLDER_LOOP,
    "SHUFFLE": LoopMode.SHUFFLE,
    "SINGLE_STOP": LoopMode.SINGLE_STOP,
    "SEQUENTIAL_STOP": LoopMode.SEQUENTIAL_STOP,
}

# Actions
UnitAudioPlayerPlayAction = unit_audio_player_ns.class_("UnitAudioPlayerPlayAction", automation.Action)
UnitAudioPlayerPauseAction = unit_audio_player_ns.class_("UnitAudioPlayerPauseAction", automation.Action)
UnitAudioPlayerStopAction = unit_audio_player_ns.class_("UnitAudioPlayerStopAction", automation.Action)
UnitAudioPlayerNextAction = unit_audio_player_ns.class_("UnitAudioPlayerNextAction", automation.Action)
UnitAudioPlayerPreviousAction = unit_audio_player_ns.class_("UnitAudioPlayerPreviousAction", automation.Action)
UnitAudioPlayerPlayTrackAction = unit_audio_player_ns.class_("UnitAudioPlayerPlayTrackAction", automation.Action)
UnitAudioPlayerSetVolumeAction = unit_audio_player_ns.class_("UnitAudioPlayerSetVolumeAction", automation.Action)
UnitAudioPlayerVolumeUpAction = unit_audio_player_ns.class_("UnitAudioPlayerVolumeUpAction", automation.Action)
UnitAudioPlayerVolumeDownAction = unit_audio_player_ns.class_("UnitAudioPlayerVolumeDownAction", automation.Action)
UnitAudioPlayerSetLoopModeAction = unit_audio_player_ns.class_("UnitAudioPlayerSetLoopModeAction", automation.Action)

CONF_ON_FINISHED_PLAYBACK = "on_finished_playback"
CONF_ON_MEDIA_INSERTED = "on_media_inserted"
CONF_ON_MEDIA_REMOVED = "on_media_removed"
CONF_TRACK = "track"
CONF_VOLUME = "volume"
CONF_MODE = "mode"

CONFIG_SCHEMA = cv.All(
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(UnitAudioPlayer),
            cv.Optional(CONF_UPDATE_INTERVAL, default="5s"): cv.update_interval,
            cv.Optional(CONF_ON_FINISHED_PLAYBACK): automation.validate_automation(
                {
                    cv.GenerateID(CONF_TRIGGER_ID): cv.declare_id(
                        UnitAudioPlayerFinishedPlaybackTrigger
                    )
                }
            ),
            cv.Optional(CONF_ON_MEDIA_INSERTED): automation.validate_automation(
                {
                    cv.GenerateID(CONF_TRIGGER_ID): cv.declare_id(
                        UnitAudioPlayerMediaInsertedTrigger
                    )
                }
            ),
            cv.Optional(CONF_ON_MEDIA_REMOVED): automation.validate_automation(
                {
                    cv.GenerateID(CONF_TRIGGER_ID): cv.declare_id(
                        UnitAudioPlayerMediaRemovedTrigger
                    )
                }
            ),
        }
    )
    .extend(uart.UART_DEVICE_SCHEMA)
)

FINAL_VALIDATE_SCHEMA = uart.final_validate_device_schema(
    "unit_audio_player", baud_rate=9600, require_tx=True
)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    await uart.register_uart_device(var, config)

    for conf in config.get(CONF_ON_FINISHED_PLAYBACK, []):
        trigger = cg.new_Pvariable(conf[CONF_TRIGGER_ID], var)
        await automation.build_automation(trigger, [], conf)

    for conf in config.get(CONF_ON_MEDIA_INSERTED, []):
        trigger = cg.new_Pvariable(conf[CONF_TRIGGER_ID], var)
        await automation.build_automation(trigger, [], conf)

    for conf in config.get(CONF_ON_MEDIA_REMOVED, []):
        trigger = cg.new_Pvariable(conf[CONF_TRIGGER_ID], var)
        await automation.build_automation(trigger, [], conf)


@automation.register_action(
    "unit_audio_player.play",
    UnitAudioPlayerPlayAction,
    cv.Schema({cv.GenerateID(): cv.use_id(UnitAudioPlayer)}),
)
async def unit_audio_player_play_to_code(config, action_id, template_arg, args):
    var = cg.new_Pvariable(action_id, template_arg)
    await cg.register_parented(var, config[CONF_ID])
    return var


@automation.register_action(
    "unit_audio_player.pause",
    UnitAudioPlayerPauseAction,
    cv.Schema({cv.GenerateID(): cv.use_id(UnitAudioPlayer)}),
)
async def unit_audio_player_pause_to_code(config, action_id, template_arg, args):
    var = cg.new_Pvariable(action_id, template_arg)
    await cg.register_parented(var, config[CONF_ID])
    return var


@automation.register_action(
    "unit_audio_player.stop",
    UnitAudioPlayerStopAction,
    cv.Schema({cv.GenerateID(): cv.use_id(UnitAudioPlayer)}),
)
async def unit_audio_player_stop_to_code(config, action_id, template_arg, args):
    var = cg.new_Pvariable(action_id, template_arg)
    await cg.register_parented(var, config[CONF_ID])
    return var


@automation.register_action(
    "unit_audio_player.next",
    UnitAudioPlayerNextAction,
    cv.Schema({cv.GenerateID(): cv.use_id(UnitAudioPlayer)}),
)
async def unit_audio_player_next_to_code(config, action_id, template_arg, args):
    var = cg.new_Pvariable(action_id, template_arg)
    await cg.register_parented(var, config[CONF_ID])
    return var


@automation.register_action(
    "unit_audio_player.previous",
    UnitAudioPlayerPreviousAction,
    cv.Schema({cv.GenerateID(): cv.use_id(UnitAudioPlayer)}),
)
async def unit_audio_player_previous_to_code(config, action_id, template_arg, args):
    var = cg.new_Pvariable(action_id, template_arg)
    await cg.register_parented(var, config[CONF_ID])
    return var


@automation.register_action(
    "unit_audio_player.play_track",
    UnitAudioPlayerPlayTrackAction,
    cv.maybe_simple_value(
        {
            cv.GenerateID(): cv.use_id(UnitAudioPlayer),
            cv.Required(CONF_TRACK): cv.templatable(cv.int_),
        },
        key=CONF_TRACK,
    ),
)
async def unit_audio_player_play_track_to_code(config, action_id, template_arg, args):
    var = cg.new_Pvariable(action_id, template_arg)
    await cg.register_parented(var, config[CONF_ID])
    template_ = await cg.templatable(config[CONF_TRACK], args, cg.uint16)
    cg.add(var.set_track(template_))
    return var


@automation.register_action(
    "unit_audio_player.set_volume",
    UnitAudioPlayerSetVolumeAction,
    cv.maybe_simple_value(
        {
            cv.GenerateID(): cv.use_id(UnitAudioPlayer),
            cv.Required(CONF_VOLUME): cv.templatable(cv.int_range(min=0, max=30)),
        },
        key=CONF_VOLUME,
    ),
)
async def unit_audio_player_set_volume_to_code(config, action_id, template_arg, args):
    var = cg.new_Pvariable(action_id, template_arg)
    await cg.register_parented(var, config[CONF_ID])
    template_ = await cg.templatable(config[CONF_VOLUME], args, cg.uint8)
    cg.add(var.set_volume(template_))
    return var


@automation.register_action(
    "unit_audio_player.volume_up",
    UnitAudioPlayerVolumeUpAction,
    cv.Schema({cv.GenerateID(): cv.use_id(UnitAudioPlayer)}),
)
async def unit_audio_player_volume_up_to_code(config, action_id, template_arg, args):
    var = cg.new_Pvariable(action_id, template_arg)
    await cg.register_parented(var, config[CONF_ID])
    return var


@automation.register_action(
    "unit_audio_player.volume_down",
    UnitAudioPlayerVolumeDownAction,
    cv.Schema({cv.GenerateID(): cv.use_id(UnitAudioPlayer)}),
)
async def unit_audio_player_volume_down_to_code(config, action_id, template_arg, args):
    var = cg.new_Pvariable(action_id, template_arg)
    await cg.register_parented(var, config[CONF_ID])
    return var


@automation.register_action(
    "unit_audio_player.set_loop_mode",
    UnitAudioPlayerSetLoopModeAction,
    cv.Schema(
        {
            cv.GenerateID(): cv.use_id(UnitAudioPlayer),
            cv.Required(CONF_MODE): cv.one_of(*LOOP_MODE.keys(), upper=True),
        }
    ),
)
async def unit_audio_player_set_loop_mode_to_code(config, action_id, template_arg, args):
    var = cg.new_Pvariable(action_id, template_arg)
    await cg.register_parented(var, config[CONF_ID])
    cg.add(var.set_mode(LOOP_MODE[config[CONF_MODE]]))
    return var


@automation.register_condition(
    "unit_audio_player.is_playing",
    UnitAudioPlayerIsPlayingCondition,
    cv.Schema({cv.GenerateID(): cv.use_id(UnitAudioPlayer)}),
)
async def unit_audio_player_is_playing_to_code(config, condition_id, template_arg, args):
    var = cg.new_Pvariable(condition_id, template_arg)
    await cg.register_parented(var, config[CONF_ID])
    return var
