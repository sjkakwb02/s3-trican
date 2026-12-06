"""Exercise release metadata against valid and mismatched embedded descriptors."""
import hashlib
import json
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import unittest

SCRIPT = Path(__file__).resolve().parents[1] / "release_manifest.py"


class ManifestTests(unittest.TestCase):
    def setUp(self):
        self.directory = tempfile.TemporaryDirectory()
        self.addCleanup(self.directory.cleanup)
        self.image = Path(self.directory.name) / "app.bin"
        self.output = Path(self.directory.name) / "manifest.json"
        self.content = bytearray(2048)
        self.content[0] = 0xE9
        struct.pack_into("<I", self.content, 32, 0xABCD5432)
        self.content[48:53] = b"0.1.0"
        self.content[80:95] = b"s3-trican-rev-a"

    def run_tool(self, *arguments):
        self.image.write_bytes(self.content)
        return subprocess.run(
            [sys.executable, str(SCRIPT), str(self.image), "--output", str(self.output), *arguments],
            capture_output=True, text=True, check=False,
        )

    def test_manifest_uses_embedded_version_and_actual_bytes(self):
        result = self.run_tool()
        self.assertEqual(result.returncode, 0, result.stderr)
        manifest = json.loads(self.output.read_text(encoding="utf-8"))
        self.assertEqual(manifest["version"], "0.1.0")
        self.assertEqual(manifest["size"], 2048)
        self.assertEqual(manifest["sha256"], hashlib.sha256(self.content).hexdigest())

    def test_rejects_incorrect_release_version(self):
        result = self.run_tool("--version", "9.9.9")
        self.assertNotEqual(result.returncode, 0)
        self.assertFalse(self.output.exists())

    def test_rejects_wrong_board_application(self):
        self.content[80] = ord("X")
        result = self.run_tool()
        self.assertNotEqual(result.returncode, 0)
        self.assertFalse(self.output.exists())

    def test_rejects_non_application_binary(self):
        self.content[32:36] = b"\0\0\0\0"
        self.assertNotEqual(self.run_tool().returncode, 0)


if __name__ == "__main__":
    unittest.main()
