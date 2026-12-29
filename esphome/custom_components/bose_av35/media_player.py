import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import media_player
from . import BoseAV35, ns

BosePlayer = ns.class_("BosePlayer", media_player.MediaPlayer)
CONFIG_SCHEMA = media_player.media_player_schema(BosePlayer).extend({
    cv.GenerateID("bose_av35_id"): cv.use_id(BoseAV35),
})


async def to_code(config):
    hub = await cg.get_variable(config["bose_av35_id"])
    player = await media_player.new_media_player(config, hub)
    cg.add(hub.set_player(player))
