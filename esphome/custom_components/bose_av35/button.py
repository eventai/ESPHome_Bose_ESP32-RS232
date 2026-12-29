import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import button
from . import BoseAV35, ns

BoseButton = ns.class_("BoseButton", button.Button)
KEYS = {
    "POWER": 0x4C, "POWER_ON": 0x8C, "POWER_OFF": 0xCC,
    "MUTE": 0x01, "VOLUME_UP": 0x03, "VOLUME_DOWN": 0x02,
    "UP": 0xC0, "DOWN": 0x20, "LEFT": 0xA0, "RIGHT": 0x60,
    "ENTER": 0xE0, "EXIT": 0x30, "SETUP": 0x70, "MORE": 0x80,
    "SOURCE": 0xD3,
}
CONFIG_SCHEMA = button.button_schema(BoseButton).extend({
    cv.GenerateID("bose_av35_id"): cv.use_id(BoseAV35),
    cv.Required("key"): cv.enum(KEYS, upper=True),
})


async def to_code(config):
    parent = await cg.get_variable(config["bose_av35_id"])
    await button.new_button(config, parent, config["key"])
