"""Generate a local release manifest. This is integrity metadata, not a signature."""
import argparse
import hashlib
import json
import struct
from pathlib import Path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("image", type=Path)
    parser.add_argument("--version", help="Optional expected version; must match embedded app descriptor")
    parser.add_argument("--output", required=True, type=Path)
    args = parser.parse_args()
    content = args.image.read_bytes()
    if args.image.suffix != ".bin" or not 1024 <= len(content) <= 0x600000:
        parser.error("Expected an OTA application .bin, 1 KiB to 6 MiB")
    # ESP image header (24), first segment header (8), then esp_app_desc_t.
    if content[0] != 0xE9 or struct.unpack_from("<I", content, 32)[0] != 0xABCD5432:
        parser.error("Not an ESP application image with an app descriptor")
    version = content[48:80].split(b"\0", 1)[0].decode("utf-8")
    project = content[80:112].split(b"\0", 1)[0].decode("utf-8")
    if project != "s3-trican-rev-a":
        parser.error("Image project does not match s3-trican-rev-a")
    if args.version is not None and args.version != version:
        parser.error("Requested version does not match embedded firmware version")
    manifest = {
        "schema_version": 1,
        "board": "s3-trican-rev-a",
        "version": version,
        "artifact": args.image.name,
        "size": len(content),
        "sha256": hashlib.sha256(content).hexdigest(),
    }
    args.output.write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
