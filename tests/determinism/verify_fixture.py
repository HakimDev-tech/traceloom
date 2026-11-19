#!/usr/bin/env python3
"""Compare a platform-built canonical TLER serialization against the checked-in golden fixture."""
import pathlib
import subprocess
import sys

exe = pathlib.Path(sys.argv[1])
fixture = pathlib.Path(sys.argv[2])
actual = subprocess.run([str(exe)], check=True, capture_output=True, text=True).stdout.strip()
expected = fixture.read_text(encoding="ascii").strip()
if actual != expected:
    print("Canonical TLER fixture mismatch", file=sys.stderr)
    print(f"expected: {expected}", file=sys.stderr)
    print(f"actual:   {actual}", file=sys.stderr)
    raise SystemExit(1)
print(f"Canonical TLER fixture matched ({len(actual)//2} bytes)")
