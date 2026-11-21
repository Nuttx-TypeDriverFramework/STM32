"""Import the pinned ST CubeMX XML snapshots into the H723 Host shape source."""

import hashlib
import json
import pathlib
import sys
import xml.etree.ElementTree as ET

ROOT = pathlib.Path(__file__).resolve().parents[1]
SOURCE = ROOT / "source"
OUT = ROOT / "h723.host-shape.def"
COMMIT = "7d1f1514ed5583ec5007ad91236b4e1d377295b1"
PARTS = (
    ("STM32H723VGT6", "STM32H723VGTx.xml", "LQFP100", 100, 82,
     "601987014A6E79245C9C6CA8F34B280935E20D1FE25BFBE18A9AD1A1FCD51116"),
    ("STM32H723ZGT6", "STM32H723ZGTx.xml", "LQFP144", 144, 114,
     "289DC09CBCD64209D7E3D44D0265057EAEF079AE167724372D3893B3A93B0242"),
)

parts = []
instances = []
for part, filename, package, physical_count, gpio_count, expected_hash in PARTS:
    path = SOURCE / filename
    raw = path.read_bytes()
    actual_hash = hashlib.sha256(raw).hexdigest().upper()
    if actual_hash != expected_hash:
        raise ValueError(f"{filename}: pinned source SHA-256 mismatch")
    root = ET.fromstring(raw)
    if root.get("Package") != package or root.get("RefName") != filename.removesuffix(".xml"):
        raise ValueError(f"{filename}: package/refname mismatch")
    pins = []
    for element in root.findall("{*}Pin"):
        position = element.get("Position")
        if position is None or not position.isdecimal():
            continue
        signals = [signal.get("Name") for signal in element.findall("{*}Signal")]
        pins.append({
            "position": int(position),
            "name": element.get("Name"),
            "type": element.get("Type"),
            "signals": signals,
            "isGpio": element.get("Type") == "I/O" and "GPIO" in signals,
        })
    pins.sort(key=lambda pin: pin["position"])
    instances.append({item.get("InstanceName") for item in root.findall("{*}IP")
                      if item.get("InstanceName")})
    if ([pin["position"] for pin in pins] != list(range(1, physical_count + 1))
            or sum(pin["isGpio"] for pin in pins) != gpio_count
            or len({pin["name"] for pin in pins if pin["isGpio"]}) != gpio_count):
        raise ValueError(f"{filename}: incomplete/duplicate bondout")
    parts.append({"part": part, "package": package, "source": filename,
                  "sourceSha256": actual_hash, "pins": pins})

common = sorted(set.intersection(*instances))
shape = {"formatVersion": 1, "family": "STM32H723", "sourceCommit": COMMIT,
         "commonInstances": [item for item in common
                             if item.startswith(("USART", "UART", "SPI", "FDCAN"))],
         "sourceLicense": "source/LICENSE.txt", "parts": parts}
if len(sys.argv) == 4 and sys.argv[1] == "--physical":
    selected = next((part for part in parts if part["part"] == sys.argv[2]), None)
    if selected is None:
        raise ValueError(f"unknown exact part {sys.argv[2]}")
    position = int(sys.argv[3])
    pin = next((pin for pin in selected["pins"] if pin["position"] == position), None)
    if pin is None:
        raise ValueError(f"{selected['part']} {selected['package']} physical position {position} "
                         f"outside 1..{len(selected['pins'])}; source {selected['source']} "
                         f"commit {COMMIT}")
    print(f"{selected['part']} {selected['package']} physical #{position} = {pin['name']} "
          f"({pin['type']}); source {selected['source']} commit {COMMIT}")
    sys.exit(0)
if len(sys.argv) != 1:
    raise ValueError("usage: import_pins.py [--physical <exact-part> <physical-position>]")
OUT.write_text(json.dumps(shape, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
print(OUT)
