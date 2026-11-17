#!/usr/bin/env python3
"""Check a Buzzwiser revision and regenerate its fabrication and placement outputs."""
import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
from zipfile import ZipFile, ZIP_DEFLATED

ROOT = Path(__file__).resolve().parents[1]
HARDWARE = ROOT / "hardware"
STEM = "Buzzwiser"
BOARD = HARDWARE / f"{STEM}.kicad_pcb"
SCHEMATIC = HARDWARE / f"{STEM}.kicad_sch"
LAYERS = "F.Cu,B.Cu,F.Mask,B.Mask,F.Silkscreen,B.Silkscreen,F.Paste,B.Paste,Edge.Cuts"


def find_kicad():
    cli = os.environ.get("KICAD_CLI") or shutil.which("kicad-cli")
    mac = Path("/Applications/KiCad/KiCad.app/Contents/MacOS/kicad-cli")
    if cli:
        return cli
    if mac.is_file():
        return str(mac)
    raise SystemExit("Set KICAD_CLI to the KiCad 10 kicad-cli executable.")


def main():
    cli = find_kicad()

    def run(*args):
        subprocess.run([cli, *map(str, args)], check=True)

    with tempfile.TemporaryDirectory() as tmp:
        stage = Path(tmp)
        gerbers = stage / "gerbers"
        gerbers.mkdir()
        run("sch", "erc", "--exit-code-violations", "-o", stage / "electrical-rules.rpt", SCHEMATIC)
        run("pcb", "drc", "--schematic-parity", "--exit-code-violations",
            "--refill-zones", "-o", stage / "board-rules.rpt", BOARD)
        run("pcb", "export", "gerbers", "-l", LAYERS, "--no-protel-ext",
            "--use-drill-file-origin", "--check-zones", "-o", gerbers, BOARD)
        run("pcb", "export", "drill", "--format", "excellon", "--drill-origin", "plot",
            "--excellon-units", "mm", "--excellon-zeros-format", "decimal",
            "--excellon-separate-th", "-o", gerbers, BOARD)
        run("pcb", "export", "ipcd356", "-o", stage / "Buzzwiser.d356", BOARD)
        run("pcb", "export", "pos", "--format", "csv", "--side", "front",
            "--units", "mm", "--smd-only", "--exclude-dnp", "--use-drill-file-origin",
            "-o", stage / "positions-top.csv", BOARD)
        run("pcb", "export", "stats", "--format", "json", "--units", "mm",
            "-o", stage / "stats.json", BOARD)
        jobfile = next(gerbers.glob("*.gbrjob"))
        job = json.loads(jobfile.read_text())
        # Gerber outline strokes have finite width. Use the board's centerline
        # dimensions in the optional job metadata, as on the mechanical drawing.
        stats = json.loads((stage / "stats.json").read_text())["board"]
        job["GeneralSpecs"]["Size"] = {key: float(stats[axis].split()[0])
                                        for key, axis in (("X", "width"), ("Y", "height"))}
        jobfile.write_text(json.dumps(job, indent=2) + "\n")
        revision = job["GeneralSpecs"]["ProjectId"]["Revision"]
        archive_name = f"Buzzwiser-Rev{revision}-Gerbers.zip"
        with ZipFile(stage / archive_name, "w", compression=ZIP_DEFLATED) as archive:
            for path in sorted(gerbers.iterdir()):
                archive.write(path, path.name)
        for filename, folder in ((archive_name, "fabrication"), ("Buzzwiser.d356", "fabrication"),
                                 ("positions-top.csv", "assembly"), ("electrical-rules.rpt", "checks"),
                                 ("board-rules.rpt", "checks")):
            target = ROOT / folder
            target.mkdir(exist_ok=True)
            shutil.copy2(stage / filename, target / filename)


if __name__ == "__main__":
    main()
