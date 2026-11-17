#!/usr/bin/env python3
"""Run host regression tests and, optionally, real ESP32 builds without editing settings."""
import argparse
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
VARIANTS = {
    "default": {},
    "mic_left_calibrated": {
        "microphoneEnabled": "true", "emptyScaleCounts": "420000", "countsPerKg": "60000.0",
    },
    "mic_right_j10_source": {
        "microphoneEnabled": "true", "microphoneUsesRightSlot": "true",
        "gpsUsesJ10Data": "true", "revisionABatterySense": "false",
        "emptyScaleCounts": "420000", "countsPerKg": "-60000.0",
    },
    "load_disabled": {"loadCellEnabled": "false", "revisionABatterySense": "false"},
}
CASES = (
    "gps_gga_loss", "gps_rmc_loss", "gps_sentence_order", "gps_checksum",
    "gps_freshness", "gps_rollover", "sht_recovery", "load_counts",
    "load_calibration", "load_missing", "hx_reset", "adc_scaling",
    "microphone", "microphone_failure", "loop_pause", "report_rollover",
)


def copy_sketch(destination, overrides):
    sketch = destination / "BuzzwiserHub"
    shutil.copytree(ROOT / "firmware" / "BuzzwiserHub", sketch)
    settings = sketch / "Settings.h"
    text = settings.read_text()
    for name, value in overrides.items():
        text, count = re.subn(rf"(constexpr\s+\w+\s+{name}\s*=\s*)[^;]+;",
                              rf"\g<1>{value};", text)
        if count != 1:
            raise ValueError(f"Expected exactly one setting named {name}")
    settings.write_text(text)
    return sketch


def valid_json(line):
    def reject(value):
        raise ValueError(f"Non-JSON number: {value}")
    record = json.loads(line, parse_constant=reject)
    expected = {"uptime_s", "temperature_c", "humidity_pct", "solar_v", "battery_v",
                "hx711_counts", "mass_kg", "mic_rms_fs", "gps", "latitude_deg", "longitude_deg"}
    if set(record) != expected:
        raise ValueError("Missing or unexpected telemetry keys")
    if record["gps"] != "fix" and (record["latitude_deg"] is not None or record["longitude_deg"] is not None):
        raise ValueError("Coordinates must be null without a fix")
    return record


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--tinygps", type=Path, help="TinyGPSPlus 1.0.3 src directory (required for host tests)")
    parser.add_argument("--cxx", default=os.environ.get("CXX", "c++"), help="Host C++17 compiler")
    parser.add_argument("--no-sanitize", action="store_true", help="Omit address/undefined-behavior sanitizers")
    parser.add_argument("--arduino-cli", help="Also compile each variant for ESP32 using this CLI executable")
    parser.add_argument("--config-file", type=Path, help="Optional Arduino CLI configuration")
    parser.add_argument("--skip-native", action="store_true", help="Run only ESP32 builds")
    parser.add_argument("--variant", action="append", choices=VARIANTS, help="Limit variants (repeatable)")
    parser.add_argument("--case", action="append", choices=CASES, help="Limit native cases (repeatable)")
    args = parser.parse_args()
    if args.skip_native and not args.arduino_cli:
        parser.error("--skip-native requires --arduino-cli")
    if not args.skip_native and (not args.tinygps or not (args.tinygps / "TinyGPS++.cpp").is_file()):
        parser.error("Provide --tinygps pointing to the installed TinyGPSPlus 1.0.3 src directory")
    variants = args.variant or list(VARIANTS)
    cases = args.case or CASES
    failures = 0
    total = 0
    with tempfile.TemporaryDirectory(prefix="buzzwiser-check-") as temporary:
        for name in variants:
            destination = Path(temporary) / name
            destination.mkdir()
            sketch = copy_sketch(destination, VARIANTS[name])
            if not args.skip_native:
                binary = destination / "firmware-test"
                command = [args.cxx, "-std=c++17", "-g", "-DARDUINO=10819", "-DCONFIG_IDF_TARGET_ESP32=1",
                           "-I", str(ROOT / "tests" / "fakes"), "-I", str(sketch),
                           "-I", str(args.tinygps.resolve()), str(ROOT / "tests" / "firmware_test.cpp"),
                           str(args.tinygps.resolve() / "TinyGPS++.cpp"), "-o", str(binary)]
                if not args.no_sanitize:
                    command += ["-fsanitize=address,undefined", "-fno-omit-frame-pointer"]
                subprocess.run(command, check=True)
                passed = 0
                for case in cases:
                    total += 1
                    result = subprocess.run([str(binary), case], capture_output=True, text=True)
                    if result.returncode:
                        failures += 1
                        print(f"{name}: {result.stdout}{result.stderr}", flush=True)
                        continue
                    for line in result.stdout.splitlines():
                        if line.startswith("JSON "):
                            record = valid_json(line[5:])
                            if case == "gps_gga_loss" and record["gps"] != "no_fix":
                                raise ValueError("GGA fix loss must appear in JSON")
                    passed += 1
                print(f"{name}: {passed}/{len(cases)} native cases passed", flush=True)
            if args.arduino_cli:
                command = [args.arduino_cli]
                if args.config_file:
                    command += ["--config-file", str(args.config_file.resolve())]
                command += ["compile", "--fqbn", "esp32:esp32:esp32", "--warnings", "all",
                            "--build-path", str(destination / "build"), str(sketch)]
                print(f"ESP32 build: {name}", flush=True)
                subprocess.run(command, check=True)
    if failures:
        raise SystemExit(f"FAILED: {failures}/{total} native cases")
    if total:
        print(f"PASS: {total}/{total} native cases; JSON records parsed successfully", flush=True)


if __name__ == "__main__":
    main()
