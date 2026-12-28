"""Capture V4 diagnostic lines from code/ with PlatformIO Python."""
import argparse
from datetime import datetime
from pathlib import Path
import re

import serial


def diagnostic(raw):
    # ROM output or a partial line can precede the first boot marker.
    match = re.search(rb'\[V4\] (?:ms=\d+ event=\w+(?: reset=\w+ code=\d+ elf=[0-9a-f]{12})?|'
                      rb'BH1750=(?:ACK|offline) SHT40=(?:ACK|offline)|'
                      rb'I2C (?:init failed|SDA=\d+ SCL=\d+ PSRAM=\d+ bytes))\r?\n?$', raw)
    return match.group().decode("ascii").strip() if match else None


def capture(port, log):
    def record(message):
        line = datetime.now().isoformat(timespec="milliseconds") + " " + message
        print(line, file=log, flush=True)
        print(line)

    pending = b""
    try:
        while True:
            chunk = port.read_until(size=256)
            if not chunk:
                continue
            pending = (pending + chunk)[-512:]
            if pending.endswith(b"\n"):
                message = diagnostic(pending)
                if message:
                    record(message)
                pending = b""
    finally:
        record("capture_end")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("port")
    parser.add_argument("board", choices=["1", "2"])
    parser.add_argument("--cable", required=True)
    parser.add_argument("--orientation", required=True)
    args = parser.parse_args()
    folder = Path(".pio/board-logs")
    folder.mkdir(parents=True, exist_ok=True)
    path = folder / f"board{args.board}-{datetime.now():%Y%m%d-%H%M%S-%f}.log"
    try:
        with serial.Serial(baudrate=115200, timeout=0.5) as port:
            port.dtr = port.rts = False
            port.port = args.port
            port.open()
            with path.open("x", encoding="utf-8") as log:
                print(path)
                print(f"board={args.board} port={args.port} cable={args.cable} "
                      f"orientation={args.orientation}", file=log, flush=True)
                capture(port, log)
    except KeyboardInterrupt:
        pass
    except (serial.SerialException, OSError) as exc:
        raise SystemExit(str(exc))
