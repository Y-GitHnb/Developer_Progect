import io
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from board_capture import capture, diagnostic


class CaptureTest(unittest.TestCase):
    def test_split_and_disconnect(self):
        class Port:
            parts = iter([b"ssid: private\n", b"[V4] ms=40 event=client_", b"",
                          b"join\r\n", b"\xff[V4] ms=9 event=boot reset=brownout code=9 elf=abc123fed456\n"])

            def read_until(self, size):
                return next(self.parts)

        out = io.StringIO()
        with self.assertRaises(StopIteration):
            capture(Port(), out)
        self.assertNotIn("private", out.getvalue())
        self.assertIn("client_join", out.getvalue())
        self.assertIn("reset=brownout", out.getvalue())
        self.assertTrue(out.getvalue().endswith("capture_end\n"))

    def test_filter(self):
        self.assertIsNone(diagnostic(b"[V4] ms=2 event=portal_post password=private\n"))
        for msg in ["BH1750=offline SHT40=ACK", "I2C SDA=4 SCL=5 PSRAM=8388608 bytes",
                    "ms=5000 event=restart_saved"]:
            line = "[V4] " + msg
            self.assertEqual(diagnostic(line.encode()), line)


if __name__ == "__main__":
    unittest.main()
