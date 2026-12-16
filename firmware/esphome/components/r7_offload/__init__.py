import esphome.codegen as cg
import esphome.config_validation as cv
from esphome import automation
from esphome.const import CONF_ID

DEPENDENCIES = ["esp32"]
AUTO_LOAD = ["sd_spi_card"]

r7_offload_ns = cg.esphome_ns.namespace("r7_offload")
R7Offload = r7_offload_ns.class_("R7Offload", cg.Component)
StartAction = r7_offload_ns.class_("StartAction", automation.Action)

CONF_SD_ID = "sd_id"
CONF_URL_BASE = "url_base"
CONF_TOKEN = "token"

CONFIG_SCHEMA = cv.Schema({
    cv.GenerateID(): cv.declare_id(R7Offload),
    cv.Required(CONF_SD_ID): cv.use_id(cg.esphome_ns.namespace("sd_spi_card").class_("SDSPICard")),
    cv.Required(CONF_URL_BASE): cv.string,
    cv.Required(CONF_TOKEN): cv.string,
}).extend(cv.COMPONENT_SCHEMA)

async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    sd = await cg.get_variable(config[CONF_SD_ID])
    cg.add_library("bblanchon/arduinojson", "7.4.3")
    cg.add(var.set_sd(sd))
    cg.add(var.set_url_base(config[CONF_URL_BASE]))
    cg.add(var.set_token(config[CONF_TOKEN]))

@automation.register_action(
    "r7_offload.start",
    StartAction,
    cv.Schema({cv.GenerateID(): cv.use_id(R7Offload)}),
    synchronous=True,
)
async def start_to_code(config, action_id, template_arg, args):
    var = cg.new_Pvariable(action_id, template_arg)
    await cg.register_parented(var, config[CONF_ID])
    return var
