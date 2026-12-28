"""PlatformIO pre-build. Keep artist exports intact, pack only used pixels."""
from pathlib import Path
import struct
import zlib


def blocks(root):
    display = root / "src/Display/assets"
    screen = 320 * 240 * 2

    def read(name, expected):
        data = (display / (name + ".bin")).read_bytes()
        if len(data) != expected:
            raise ValueError(f"{name}: expected {expected} bytes, got {len(data)}")
        return data

    scenes = read("scenes", 6 * screen)
    yield scenes[:3 * screen] + read("game_bg", screen) + scenes[4 * screen:]
    yield read("countdown", 4 * screen)
    yield read("symbols", 9 * 92 * 92 * 3)
    yield read("../../Clock/assets/faces", 4 * screen + 10 * 70 * 70 * 2)
    yield read("home_assets", 3 * screen + 2 * 68 * 68 * 3 + 4 * 40 * 40 * 3 + 4 * 58 * 58 * 3 + 108 * 40 * 3 + 34 * 34 * 3)
    fonts = (display / "uiFonts.bin").read_bytes()
    if not 48 <= len(fonts) <= 2 * 1024 * 1024:
        raise ValueError("Unexpected font size")
    yield fonts


def pack(root):
    parts = list(blocks(root))
    raw = b"".join(parts)
    payload = struct.pack("<I", len(parts[-1])) + zlib.compress(raw, 9)
    target = root / ".pio/tv_assets.bin"
    target.parent.mkdir(exist_ok=True)
    if not target.exists() or target.read_bytes() != payload:
        target.write_bytes(payload)
    print(f"TV assets: {len(raw)} bytes in PSRAM, {len(payload)} bytes in flash")


if "Import" in globals():
    Import("env")
    pack(Path(env.subst("$PROJECT_DIR")))
elif __name__ == "__main__":
    pack(Path(__file__).resolve().parents[1])
