"""Authenticated local OTA uploader; standard library only. Never prints credentials."""
import argparse
import getpass
import hashlib
import http.client
from pathlib import Path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("image", type=Path)
    args = parser.parse_args()
    if args.image.suffix != ".bin" or not 1024 <= args.image.stat().st_size <= 0x600000:
        parser.error("Expected an application .bin, 1 KiB to 6 MiB (not a merged image)")
    digest = hashlib.sha256(args.image.read_bytes()).hexdigest()
    token = getpass.getpass("Device API token: ").strip()
    if len(token) != 48 or any(c not in "0123456789abcdef" for c in token):
        parser.error("Invalid token")
    connection = http.client.HTTPConnection("192.168.4.1", timeout=120)
    try:
        with args.image.open("rb") as image:
            connection.request("POST", "/api/v1/ota", body=image, headers={
                "Authorization": f"Bearer {token}",
                "Content-Type": "application/octet-stream",
                "Content-Length": str(args.image.stat().st_size),
                "X-Board-Model": "s3-trican-rev-a",
                "X-Firmware-SHA256": digest,
            })
        response = connection.getresponse()
        print(f"HTTP {response.status}: {response.read(4096).decode('utf-8', errors='replace')}")
        if response.status != 200:
            raise SystemExit(1)
    finally:
        connection.close()


if __name__ == "__main__":
    main()
