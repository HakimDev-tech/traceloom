#!/usr/bin/env python3
"""Capture the canonical fixture generator's stdout without shell encoding transformations."""
import pathlib
import subprocess
import sys

if len(sys.argv) != 3:
    raise SystemExit("usage: capture_fixture.py EXECUTABLE OUTPUT")
process = subprocess.run([sys.argv[1]], check=True, capture_output=True)
pathlib.Path(sys.argv[2]).write_bytes(process.stdout)
print(f"Captured {len(process.stdout)} bytes to {sys.argv[2]}")
