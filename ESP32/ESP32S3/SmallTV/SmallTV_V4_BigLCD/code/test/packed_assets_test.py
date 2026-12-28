"""Run after pio run, from the code directory. No serial connection needed."""
from pathlib import Path
import struct
import zlib

display = Path("src/Display/assets")
clock = Path("src/Clock/assets")
firmware = Path(".pio/build/esp32-s3-devkitm-1/firmware.bin").read_bytes()
packed = Path(".pio/tv_assets.bin").read_bytes()
assert firmware.count(packed) == 1
for file in [display / "boot.bin", clock / "rain.bin"]:
    assert file.read_bytes() in firmware

size, = struct.unpack_from("<I", packed)
raw = zlib.decompress(packed[4:])
screen = 320 * 240 * 2
scenes = (display / "scenes.bin").read_bytes()
for index in range(6):
    start = index * screen
    expected = scenes[start:start + screen]
    if index == 3:
        expected = (display / "game_bg.bin").read_bytes()
    assert raw[start:start + screen] == expected
offset = 6 * screen
for path, length in [(display / "countdown.bin", 4 * screen),
                     (display / "symbols.bin", 9 * 92 * 92 * 3),
                     (clock / "faces.bin", 4 * screen + 10 * 70 * 70 * 2),
                     (display / "home_assets.bin", 564540),
                     (display / "uiFonts.bin", size)]:
    assert raw[offset:offset + length] == path.read_bytes()
    offset += length
assert offset == len(raw)
print(f"Firmware assets verified: {len(packed)} packed, {offset} decoded bytes")

# Verify glyphs used by the game overlay and the weather card, not just the file size.
fonts = (display / "uiFonts.bin").read_bytes()
for index, text in [(1, "温湿度霾"), (2, "距离下班"), (3, "暂停游戏结束新纪录!")]:
    table, = struct.unpack_from("<I", fonts, 4 * index)
    count, = struct.unpack_from("<I", fonts, table)
    available = {chr(struct.unpack_from("<H", fonts, table+8+i*12)[0]) for i in range(count)}
    assert set(text) <= available, (index, set(text)-available)
