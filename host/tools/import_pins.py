"""Look up a physical package position in the original ST XML (including power pins)."""
from pathlib import Path
import argparse
import re
import xml.etree.ElementTree as ET


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--physical", nargs=2, required=True, metavar=("PART", "POSITION"))
    part, position = parser.parse_args().physical
    vendor = Path(__file__).resolve().parents[2] / "devicetree" / "vendor"
    match = re.fullmatch(r"(STM32H7\d{2}[A-Z]{3})\d", part)
    if not match:
        parser.error(f"unknown exact part {part}")
    candidates = list(vendor.rglob(match[1] + "x.xml"))
    if len(candidates) != 1:
        parser.error(f"unknown exact part {part}")
    source = candidates[0]
    mcu = ET.parse(source).getroot()
    pins = {int(p.get("Position")): p for p in mcu.findall("{*}Pin")
            if p.get("Position", "").isdecimal()}
    if not position.isdecimal() or int(position) not in pins:
        parser.error(f"{part} {mcu.get('Package')} physical position {position} "
                     f"outside 1..{len(pins)}; source {source.name}")
    pin = pins[int(position)]
    print(f"{part} {mcu.get('Package')} physical #{int(position)} = {pin.get('Name')} "
          f"({pin.get('Type')}); source {source.name}")


if __name__ == "__main__":
    main()
