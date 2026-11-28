import esphome.codegen as cg
from esphome.components import uart
from esphome.components.geolocation import geolocation_schema
from esphome.components.nmea import geolocation as nmea_geolocation
import esphome.config_validation as cv
from esphome.const import CONF_BAUD_RATE, CONF_ID, CONF_RATE, CONF_UART_ID
import esphome.final_validate as fv
from esphome.types import ConfigType

from . import casic_ns

DEPENDENCIES = ["uart"]
# The receiver sends NMEA, parsed by the nmea platform's class
AUTO_LOAD = ["nmea"]

CONF_CONSTELLATIONS = "constellations"

CASICGNSS = casic_ns.class_("CASICGNSS", nmea_geolocation.NMEAGNSS)

# $PCAS02 takes these intervals
RATES = {1.0: 1000, 2.0: 500, 5.0: 200, 10.0: 100}

# $PCAS04 mode1 bits (L1 signals); receivers before protocol 6 know only the first three
CONSTELLATIONS = {
    "gps": 1 << 0,
    "beidou": 1 << 1,  # B1I
    "glonass": 1 << 2,
    "galileo": 1 << 3,
    "beidou_b1c": 1 << 4,
    "qzss": 1 << 5,
    "sbas": 1 << 6,
}


def _rate(value):
    value = cv.frequency(value)
    if value not in RATES:
        raise cv.Invalid(
            f"CASIC receivers update at {', '.join(f'{r:g}' for r in RATES)} Hz"
        )
    return value


CONFIG_SCHEMA = (
    geolocation_schema(CASICGNSS)
    .extend(
        {
            cv.Optional(CONF_RATE, default="1Hz"): _rate,
            cv.Optional(CONF_CONSTELLATIONS): cv.All(
                cv.ensure_list(cv.one_of(*CONSTELLATIONS, lower=True)),
                cv.Length(min=1),
            ),
        }
    )
    .extend(uart.UART_DEVICE_SCHEMA)
)

# GGA and RMC, the only sentences left on, at their longest with 12 satellites
EPOCH_BYTES = 82 + 75

# TX sends the configuration
_validate_uart = uart.final_validate_device_schema(
    "casic", require_rx=True, require_tx=True
)


def _final_validate(config: ConfigType) -> None:
    _validate_uart(config)
    baud_rate = fv.get_declaring_config(config[CONF_UART_ID])[CONF_BAUD_RATE]
    # 10 bits per byte at 8N1
    needed = round(config[CONF_RATE] * EPOCH_BYTES * 10)
    if needed > baud_rate:
        raise cv.Invalid(
            f"A rate of {config[CONF_RATE]:g} Hz needs about {needed} baud for GGA and RMC, "
            f"but the uart runs at {baud_rate}; lower the rate or raise the baud rate",
            path=[CONF_RATE],
        )


FINAL_VALIDATE_SCHEMA = _final_validate


async def to_code(config: ConfigType) -> None:
    await nmea_geolocation.to_code(config)
    var = await cg.get_variable(config[CONF_ID])
    cg.add(var.set_interval_ms(RATES[config[CONF_RATE]]))
    if constellations := config.get(CONF_CONSTELLATIONS):
        cg.add(var.set_constellations(sum(CONSTELLATIONS[c] for c in constellations)))
