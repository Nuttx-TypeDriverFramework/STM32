"""Look up physical package positions and bonded signal routes in ST MCU XMLs."""
from pathlib import Path
import argparse
import re
import xml.etree.ElementTree as ET


def resolve_part_xml(parser: argparse.ArgumentParser, part: str) -> Path:
    vendor = Path(__file__).resolve().parents[2] / "devicetree" / "vendor"
    match = re.fullmatch(r"(STM32H7\d{2}[A-Z]{3})\d", part)
    if not match:
        parser.error(f"unknown exact part {part}")
    candidates = list(vendor.rglob(match[1] + "x.xml"))
    if len(candidates) != 1:
        parser.error(f"unknown exact part {part}")
    return candidates[0]


def normalize_pad_name(raw_name: str) -> str:
    return re.split(r"[(-]", raw_name, maxsplit=1)[0]


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    group = parser.add_mutually_exclusive_group(required=True)
    group.add_argument("--physical", nargs=2, metavar=("PART", "POSITION"),
                       help="Look up a physical pin position on PART")
    group.add_argument("--signals", nargs=2, metavar=("PART", "PREFIX"),
                       help="List bonded GPIO/analog-switch pads carrying signals matching PREFIX")
    args = parser.parse_args()

    if args.physical is not None:
        part, position = args.physical
        source = resolve_part_xml(parser, part)
        mcu = ET.parse(source).getroot()
        pins = {int(p.get("Position")): p for p in mcu.findall("{*}Pin")
                if p.get("Position", "").isdecimal()}
        if not position.isdecimal() or int(position) not in pins:
            parser.error(f"{part} {mcu.get('Package')} physical position {position} "
                         f"outside 1..{len(pins)}; source {source.name}")
        pin = pins[int(position)]
        pad = normalize_pad_name(pin.get("Name", ""))
        analog_tag = " [analog-switch]" if pad.endswith("_C") else ""
        print(f"{part} {mcu.get('Package')} physical #{int(position)} = {pin.get('Name')} "
              f"({pin.get('Type')}{analog_tag}); source {source.name}")
        return

    part, prefix = args.signals
    source = resolve_part_xml(parser, part)
    mcu = ET.parse(source).getroot()
    rows: list[tuple[str, str, int]] = []
    for pin in mcu.findall("{*}Pin"):
        raw_name = pin.get("Name", "")
        pad = normalize_pad_name(raw_name)
        if not re.fullmatch(r"P[A-K]\d+(?:_C)?", pad):
            continue
        pos = int(pin.get("Position")) if pin.get("Position", "").isdecimal() else 0
        for sig in pin.findall("{*}Signal"):
            sname = sig.get("Name", "")
            if sname.startswith(prefix):
                rows.append((pad, sname, pos))
    for pad, sname, pos in sorted(rows):
        analog_tag = " [analog-switch]" if pad.endswith("_C") else ""
        print(f"{pad:6s} #{pos:<3d} {sname}{analog_tag}")


if __name__ == "__main__":
    main()
