"""Create a compile-only local config in a temporary checkout. Never flash it."""
from pathlib import Path
import secrets

include = Path(__file__).resolve().parents[1] / "include"
config = (include / "wifi_config.h.template").read_text()
config = config.replace("YOUR_SSID", "SIMULATION-ONLY").replace("YOUR_BROKER_IP", "broker.invalid")
config = config.replace("YOUR_PASSWORD", secrets.token_hex(16))
for name in ("ESPNOW_PMK", "ESPNOW_LMK"):
    values = ",".join(str(x) for x in secrets.token_bytes(16))
    config = config.replace(name + " {0}", name + " {" + values + "}")
with (include / "wifi_config.h").open("x") as target:
    target.write(config)
