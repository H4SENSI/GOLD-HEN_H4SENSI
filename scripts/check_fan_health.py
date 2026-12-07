#!/usr/bin/env python3
"""Static safety checks for the read-only PS4 fan/thermal probe."""

from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "diagnostics" / "fan-health" / "main.c"
MAKEFILE = ROOT / "diagnostics" / "fan-health" / "Makefile"
README = ROOT / "diagnostics" / "fan-health" / "README.md"

errors = []
for path in (SOURCE, MAKEFILE, README):
    if not path.is_file():
        errors.append(f"missing required file: {path.relative_to(ROOT)}")

if errors:
    print("\n".join("ERROR: " + item for item in errors))
    sys.exit(1)

source = SOURCE.read_text(encoding="utf-8")
readme = README.read_text(encoding="utf-8")

required = (
    'open(FAN_DEVICE, O_RDONLY, 0)',
    'sceKernelGetCpuTemperature(&celsius)',
    'fopen(FAN_CONFIG, "r")',
    "SENSOR_SAMPLES",
    "NO FAN SETTINGS WILL BE CHANGED",
)
for token in required:
    if token not in source:
        errors.append(f"fan probe is missing required read-only check: {token}")

for forbidden in (
    "ioctl(",
    "O_WRONLY",
    "O_RDWR",
    "sceKernelIccSetFanServoConfig",
    "set_threshold(",
    "write_threshold(",
    "unlink(",
    "remove(",
    "mkdir(",
):
    if forbidden in source:
        errors.append(f"fan probe contains a forbidden write/control operation: {forbidden}")

if "read-only" not in readme.lower() or "not a fan controller" not in readme.lower():
    errors.append("fan probe documentation must state that it is read-only and not a controller")

if errors:
    print("\n".join("ERROR: " + item for item in errors))
    sys.exit(1)

print("OK: thermal sensor probe uses read-only checks and contains no fan-control writes.")
