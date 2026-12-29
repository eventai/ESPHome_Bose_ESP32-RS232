import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import uart, text_sensor, binary_sensor
from esphome.const import CONF_ID

DEPENDENCIES = ["uart"]
AUTO_LOAD = ["binary_sensor", "text_sensor", "button", "media_player", "select"]
ns = cg.esphome_ns.namespace("bose_av35")
BoseAV35 = ns.class_("BoseAV35", cg.Component, uart.UARTDevice)

# Source ID in a 010A reply, discrete key code for 0104, default label.
INPUTS = {
    "hdmi1": (9, 0xB3, "HDMI 1"),
    "hdmi2": (10, 0x12, "HDMI 2"),
    "hdmi3": (11, 0x13, "HDMI 3"),
    "input4": (12, 0x15, "Input 4"),
    "input5": (13, 0x52, "Input 5"),
    "tv": (14, 0x0E, "TV (optical)"),
    "front_hdmi": (21, 0x09, "Front HDMI"),
    "front_av": (22, 0x0A, "Front AV"),
    "fm": (4, 0x25, "FM"),
    "am": (5, 0x28, "AM"),
}


def validate_inputs(value):
    if not isinstance(value, dict) or not value:
        raise cv.Invalid("inputs must be a non-empty mapping")
    result = {}
    seen = {"off", "other", "n/a", "unknown", "unavailable"}
    for key, label in value.items():
        if key not in INPUTS:
            raise cv.Invalid(f"Unknown input {key}. Valid keys: {', '.join(INPUTS)}")
        if not isinstance(label, str) or not label.strip() or not label.isprintable():
            raise cv.Invalid(f"Provide a printable name for {key}")
        label = label.strip()
        if label.casefold() in seen or len(label.encode("utf-8")) > 63:
            raise cv.Invalid(f"Duplicate, reserved or oversized label for {key}")
        seen.add(label.casefold())
        result[key] = label
    return result


def diagnostic_text(value):
    # Accept legacy numeric metadata without exposing a second entity.
    if isinstance(value, dict):
        value = value.copy()
        if value.get("device_class") == "duration":
            value.pop("device_class")
        for field in ("accuracy_decimals", "unit_of_measurement", "state_class"):
            value.pop(field, None)
    return text_sensor.text_sensor_schema()(value)


CONFIG_SCHEMA = cv.Schema({
    cv.GenerateID(): cv.declare_id(BoseAV35),
    cv.Optional("inputs", default={k: v[2] for k, v in INPUTS.items()}): validate_inputs,
    cv.Optional("hold_ms", default=20): cv.int_range(min=1, max=2000),
    cv.Optional("gap_ms", default=100): cv.int_range(min=100, max=5000),
    cv.Optional("timeout_ms", default=1500): cv.int_range(min=350, max=15000),
    cv.Optional("poll_ms", default=5000): cv.int_range(min=2000, max=60000),
    cv.Optional("mode"): text_sensor.text_sensor_schema(),
    cv.Optional("source_name"): text_sensor.text_sensor_schema(),
    cv.Optional("ready"): binary_sensor.binary_sensor_schema(),
    cv.Optional("errors"): diagnostic_text,
    cv.Optional("uptime"): diagnostic_text,
}).extend(cv.COMPONENT_SCHEMA).extend(uart.UART_DEVICE_SCHEMA)

FINAL_VALIDATE_SCHEMA = uart.final_validate_device_schema(
    "bose_av35", baud_rate=19200, require_tx=True, require_rx=True,
    data_bits=8, parity="NONE", stop_bits=1,
)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    await uart.register_uart_device(var, config)
    for key, label in config["inputs"].items():
        source, command, _ = INPUTS[key]
        cg.add(var.add_input(source, command, label))
    cg.add(var.set_timing(config["hold_ms"], config["gap_ms"], config["timeout_ms"], config["poll_ms"]))
    for key, factory in (("mode", text_sensor.new_text_sensor),
                         ("source_name", text_sensor.new_text_sensor),
                         ("ready", binary_sensor.new_binary_sensor),
                         ("errors", text_sensor.new_text_sensor), ("uptime", text_sensor.new_text_sensor)):
        if key in config:
            obj = await factory(config[key])
            cg.add(getattr(var, "set_" + key)(obj))
