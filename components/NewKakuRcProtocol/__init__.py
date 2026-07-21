import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.const import CONF_ADDRESS, CONF_STATE

from . import remote_base_ns  # the shared remote_base C++ namespace

# --- 1. C++ class references ---
# These must match the C++ namespace/class names exactly (remote_base::NewKakuProtocol etc.)
NewKakuData = remote_base_ns.struct("NewKakuData")
NewKakuBinarySensor = remote_base_ns.class_(
    "NewKakuBinarySensor", remote_base_ns.class_("RemoteReceiverBinarySensorBase")
)
NewKakuTrigger = remote_base_ns.class_(
    "NewKakuTrigger", automation.Trigger.template(NewKakuData)
)
NewKakuAction = remote_base_ns.class_("NewKakuAction", automation.Action)

# --- 2. Config keys / constants ---
CONF_UNIT = "unit"
CONF_GROUP = "group"
CONF_HAS_DIM = "has_dim"
CONF_DIM_LEVEL = "dim_level"

# --- 3. Schema for the *receiver binary_sensor* platform, e.g.:
#     binary_sensor:
#       - platform: newkaku
#         address: 0x1A2B3C
#         unit: 3
#         state: true
NEWKAKU_SCHEMA = cv.Schema(
    {
        cv.Required(CONF_ADDRESS): cv.hex_uint32_t,
        cv.Required(CONF_UNIT): cv.int_range(min=0, max=15),
        cv.Optional(CONF_GROUP, default=False): cv.boolean,
        cv.Required(CONF_STATE): cv.boolean,
    }
)

def validate_newkaku(config):
    # example: cross-field validation, e.g. reject dim_level if has_dim is false
    return config

@automation.register_binary_sensor("newkaku", NewKakuBinarySensor, NEWKAKU_SCHEMA)
async def newkaku_binary_sensor(var, config):
    cg.add(var.set_data(newkaku_data_from_config(config)))

# --- 4. Schema + codegen for the *transmit action*, e.g.:
#     on_...:
#       then:
#         - remote_transmitter.transmit_newkaku:
#             address: 0x1A2B3C
#             unit: 3
#             state: true
NEWKAKU_ACTION_SCHEMA = cv.Schema(
    {
        cv.GenerateID(): cv.use_id(RemoteTransmitterBase),
        cv.Required(CONF_ADDRESS): cv.templatable(cv.hex_uint32_t),
        cv.Required(CONF_UNIT): cv.templatable(cv.uint8_t),
        cv.Optional(CONF_GROUP, default=False): cv.templatable(cv.boolean),
        cv.Required(CONF_STATE): cv.templatable(cv.boolean),
        cv.Optional(CONF_HAS_DIM, default=False): cv.templatable(cv.boolean),
        cv.Optional(CONF_DIM_LEVEL, default=0): cv.templatable(cv.uint8_t),
    }
)

@automation.register_action(
    "remote_transmitter.transmit_newkaku", NewKakuAction, NEWKAKU_ACTION_SCHEMA
)
async def newkaku_action_to_code(config, action_id, template_arg, args):
    var = cg.new_Pvariable(action_id, template_arg)
    await cg.register_parented(var, config[CONF_ID])
    cg.add(var.set_address(await cg.templatable(config[CONF_ADDRESS], args, cg.uint32)))
    cg.add(var.set_unit(await cg.templatable(config[CONF_UNIT], args, cg.uint8)))
    cg.add(var.set_group(await cg.templatable(config[CONF_GROUP], args, bool)))
    cg.add(var.set_state(await cg.templatable(config[CONF_STATE], args, bool)))
    cg.add(var.set_has_dim(await cg.templatable(config[CONF_HAS_DIM], args, bool)))
    cg.add(var.set_dim_level(await cg.templatable(config[CONF_DIM_LEVEL], args, cg.uint8)))
    return var