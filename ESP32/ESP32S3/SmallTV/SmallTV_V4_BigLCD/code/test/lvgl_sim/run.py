"""Run from the project root with Python, GCC, G++ and PlatformIO dependencies installed."""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

lvgl = Path(".pio/libdeps/esp32-s3-devkitm-1/lvgl")
stubs = Path("test/lvgl_sim")
flags = ["-DLV_CONF_INCLUDE_SIMPLE", "-Iconfig", "-Isrc", "-I" + str(lvgl), "-I" + str(stubs)]
if not (lvgl / "lvgl.h").exists():
    raise SystemExit("Run pio run before this test.")

# All generated previews are disposable and stay out of the source art.
if "--kitten" in sys.argv or "--preview" in sys.argv:
    Path(".pio/previews").mkdir(parents=True, exist_ok=True)

with TemporaryDirectory(dir=".pio") as tmp:
    def compile_c(src):
        obj = Path(tmp) / (src.name + ".o")
        subprocess.run(["gcc", "-c", *flags, src, "-o", obj], check=True)
        return str(obj)

    with ThreadPoolExecutor(6) as pool:
        objects = list(pool.map(compile_c, (lvgl / "src").rglob("*.c")))
    library = Path(tmp) / "lv.a"
    binary = Path(tmp) / "screen.exe"
    subprocess.run(["ar", "rcs", library, *objects], check=True)
    subprocess.run(["g++", "-std=c++11", *flags, stubs / "main.cpp",
                    "src/Display/ui.cpp", "src/Display/bootMenu.cpp", library, "-o", binary], check=True)
    subprocess.run([binary], check=True)

    subprocess.run(["g++", "-std=c++11", *flags, stubs / "countdown.cpp",
                    "src/Display/ui.cpp", "src/Display/paint.cpp", "src/Clock/face.cpp",
                    "src/Love/panel.cpp", "src/Love/home.cpp", library, "-o", binary], check=True)
    subprocess.run([binary] + (["--schedule"] if "--kitten" in sys.argv else []), check=True)

    subprocess.run(["g++", "-std=c++11", *flags, stubs / "arcade_room.cpp",
                    "src/Display/ui.cpp", "src/Display/paint.cpp", "src/Love/home.cpp",
                    library, "-o", binary], check=True)
    subprocess.run([binary], check=True)

    if "--kitten" in sys.argv:
        for option in ("--walk", "--run", "--chase"):
            subprocess.run([binary, option], check=True)
        subprocess.run(["node", stubs / "kitten.js"], check=True)

    subprocess.run(["g++", "-std=c++11", *flags, stubs / "companion.cpp",
                    "src/Love/companion.cpp", "-o", binary], check=True)
    subprocess.run([binary], check=True)

    if "--preview" in sys.argv:
        subprocess.run(["g++", "-std=c++11", *flags, stubs / "preview.cpp",
                        "src/Display/ui.cpp", "src/Display/paint.cpp", "src/Clock/face.cpp",
                        "src/Love/panel.cpp", library, "-o", binary], check=True)
        motion = "--motion" in sys.argv
        subprocess.run([binary] + (["--motion"] if motion else []), check=True)
        subprocess.run(["powershell.exe", "-NoProfile", "-ExecutionPolicy", "Bypass", "-File",
                        stubs / "sheets.ps1", "clocks", "menus", "panels", "game", "more", "couple", "replies"], check=True)
        if motion:
            subprocess.run(["node", stubs / "motion.js"], check=True)
