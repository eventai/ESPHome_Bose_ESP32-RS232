import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import select
from esphome.core import CORE
from . import BoseAV35, ns

BoseInput = ns.class_("BoseInput", select.Select)
CONFIG_SCHEMA = select.select_schema(BoseInput).extend({
    cv.GenerateID("bose_av35_id"): cv.use_id(BoseAV35),
})


async def to_code(config):
    hub = await cg.get_variable(config["bose_av35_id"])
    # Single-instance hub. Preserve the same YAML order used by add_input().
    options = list(CORE.config["bose_av35"]["inputs"].values())
    obj = await select.new_select(config, hub, options=options)
    cg.add(hub.set_input(obj))
