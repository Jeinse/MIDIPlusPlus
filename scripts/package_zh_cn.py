"""Package a built x64 runtime without collecting local preferences or MIDI files."""
import argparse
import struct
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile

ROOT = Path(__file__).resolve().parents[1]


def package(output, archive):
    files = {
        "MIDI++.exe": output / "MIDI++.exe",
        "Localization/zh-CN.json": output / "Localization/zh-CN.json",
        "config.json": ROOT / "MIDI++/config.json",
        "LICENSE": output / "LICENSE",
    }
    # A user's existing config is retained by MSBuild. Ship only the repository default.
    if not (output / "config.json").is_file():
        raise FileNotFoundError(output / "config.json")
    for name, original in (("LICENSE", ROOT / "LICENSE"),
                           ("Localization/zh-CN.json", ROOT / "MIDI++/Localization/zh-CN.json")):
        if files[name].read_bytes() != original.read_bytes():
            raise ValueError(f"Missing or stale runtime file: {name}")
    with files["MIDI++.exe"].open("rb") as exe:
        if exe.read(2) != b"MZ":
            raise ValueError("Invalid MIDI++.exe")
        exe.seek(0x3C)
        exe.seek(struct.unpack("<I", exe.read(4))[0])
        if exe.read(6) != b"PE\0\0\x64\x86":
            raise ValueError("Expected an x64 PE executable")
    with ZipFile(archive, "w", ZIP_DEFLATED) as package:
        for name, path in files.items():
            package.write(path, name)
    with ZipFile(archive) as package:
        if set(package.namelist()) != set(files) or package.testzip() is not None:
            raise ValueError(f"Invalid ZIP: {archive}")
    print(f"{archive}: {', '.join(files)}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path, help="MSBuild output directory")
    parser.add_argument("archive", type=Path, help="Destination .zip file")
    args = parser.parse_args()
    package(args.output, args.archive)
