#!/usr/bin/env python3

import argparse
import struct
import sys
import zlib
from pathlib import Path

PNG_SIGNATURE = b"\x89PNG\r\n\x1a\n"


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description="Verify a lesson PNG container.")
    parser.add_argument("path", type=Path)
    parser.add_argument("width", type=int)
    parser.add_argument("height", type=int)
    return parser.parse_args()


def verify_png(path: Path, expected_width: int, expected_height: int) -> None:
    data = path.read_bytes()
    if not data.startswith(PNG_SIGNATURE):
        raise ValueError("invalid PNG signature")

    offset = len(PNG_SIGNATURE)
    chunk_names: list[bytes] = []
    dimensions: tuple[int, int] | None = None

    while offset < len(data):
        if offset + 12 > len(data):
            raise ValueError("truncated PNG chunk")

        length = struct.unpack(">I", data[offset : offset + 4])[0]
        chunk_type = data[offset + 4 : offset + 8]
        chunk_end = offset + 12 + length
        if chunk_end > len(data):
            raise ValueError(f"truncated {chunk_type.decode('ascii', 'replace')} chunk")

        payload = data[offset + 8 : offset + 8 + length]
        stored_crc = struct.unpack(">I", data[offset + 8 + length : chunk_end])[0]
        actual_crc = zlib.crc32(chunk_type + payload) & 0xFFFFFFFF
        if stored_crc != actual_crc:
            raise ValueError(f"CRC mismatch in {chunk_type.decode('ascii', 'replace')}")

        chunk_names.append(chunk_type)
        if chunk_type == b"IHDR":
            if length != 13:
                raise ValueError("invalid IHDR length")
            dimensions = struct.unpack(">II", payload[:8])
        if chunk_type == b"IEND":
            if chunk_end != len(data):
                raise ValueError("data found after IEND")
            break
        offset = chunk_end

    if not chunk_names or chunk_names[0] != b"IHDR":
        raise ValueError("IHDR must be the first chunk")
    if b"IDAT" not in chunk_names or not chunk_names or chunk_names[-1] != b"IEND":
        raise ValueError("PNG must contain IDAT and end with IEND")
    if dimensions != (expected_width, expected_height):
        raise ValueError(
            f"expected {expected_width}x{expected_height}, got {dimensions}"
        )


def main() -> int:
    args = parse_args()
    try:
        verify_png(args.path, args.width, args.height)
    except (OSError, ValueError) as error:
        print(f"PNG verification failed: {error}", file=sys.stderr)
        return 1

    print(f"Verified PNG: {args.path} ({args.width}x{args.height})")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
