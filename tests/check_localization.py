"""Check the catalog on any host. Optionally run the Windows tests in an isolated directory."""
import argparse
import json
import re
import shutil
import struct
import subprocess
import tempfile
from pathlib import Path

SRC = Path(__file__).resolve().parents[1] / "MIDI++"
LANGUAGE = SRC / "Localization/zh-CN.json"


def unique(pairs):
    result = {}
    for key, value in pairs:
        if key in result:
            raise ValueError(f"Duplicate key: {key!r}")
        result[key] = value
    return result


def check_catalog():
    catalog = json.loads(LANGUAGE.read_text(encoding="utf-8"), object_pairs_hook=unique)
    for key, value in catalog.items():
        if not isinstance(value, str) or not key or not value or "\0" in key + value:
            raise ValueError(f"Invalid translation: {key!r}")
        specifiers = r"%(?:%|s|ls|c|d|\+d|zu|\.[012]f)"
        if (re.findall(specifiers, key) != re.findall(specifiers, value)
                or "%" in re.sub(specifiers, "", key + value)):
            raise ValueError(f"Invalid printf arguments: {key!r}")
    # Detect new literals at common entry points. Menus and composed messages also need review.
    missing = set()
    for path in SRC.glob("*.cpp"):
        source = re.sub(r'"\s*\n\s*L?"', "", path.read_text(encoding="utf-8"))
        for literal in re.findall(r'\b(?:loc::tr|loc::format|say|button|CreateButton|panel)\(L?("(?:[^"\\]|\\.)*")', source):
            text = json.loads(literal)
            if text not in catalog and text not in {"-", "+", "Midi2Key", "MidiConnect"}:
                missing.add(text)
    if missing:
        raise ValueError(f"Review missing translations: {sorted(missing)}")
    print(f"Checked {len(catalog)} translations")


def track(name, program, note):
    data = bytes([0, 255, 3, len(name)]) + name + bytes([
        0, 192, program, 0, 144, note, 90, 96, 128, note, 0, 0, 255, 47, 0])
    return b"MTrk" + struct.pack(">I", len(data)) + data


def run_tests(exe, wine):
    with tempfile.TemporaryDirectory(dir=exe.resolve().parent) as folder:
        work = Path(folder)
        lang = work / "bin/Localization/zh-CN.json"
        lang.parent.mkdir(parents=True)
        app = shutil.copyfile(exe, work / "bin/test.exe")
        shutil.copyfile(SRC / "config.json", work / "config.json")
        shutil.copyfile(LANGUAGE, work / "expected.json")
        (work / "Play.mid").write_bytes(b"MThd" + struct.pack(">IHHH", 6, 1, 2, 96)
                                      + track(b"Play", 0, 60) + track(b"", 40, 64))
        command = ([wine] if wine else []) + [str(app)]
        partial = {"Play": "播放🎹", "Type": 4, "Empty": "", "Nul": "x\0y",
                   "%s": "%d", "%d": "%n", "Test": "%s", "%.1f": "%.2f",
                   "%zu %%": "%zu", "%s %d": "%d %s"}
        for mode, data in [("fallback", None), ("fallback", b"{"), ("fallback", b"[]"),
                           ("fallback", b'{"Play":"\xff"}'), ("partial", json.dumps(partial).encode()),
                           ("full", LANGUAGE.read_bytes())]:
            if data is not None:
                lang.write_bytes(data)
            subprocess.run(command + [mode], cwd=work, check=True, timeout=60)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("exe", nargs="?", type=Path, help="Path to LocalizationTests.exe")
    parser.add_argument("--wine", help="Wine executable for cross testing")
    args = parser.parse_args()
    check_catalog()
    if args.exe:
        run_tests(args.exe, args.wine)
