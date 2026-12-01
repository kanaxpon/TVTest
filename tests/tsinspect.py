# SPDX-License-Identifier: GPL-2.0-or-later
"""Synthetic fixtures only; no broadcast data is stored or redistributed."""
import pathlib
import subprocess
import sys
import tempfile

executable = sys.argv[1]
with tempfile.TemporaryDirectory() as directory:
    path = pathlib.Path(directory) / "試験 stream.ts"
    packet = bytes([0x47, 0x1f, 0xff, 0x10]) + bytes([0xff]) * 184
    cases = [(packet * 3, 0, "packets=3 errors=0"),
             (packet * 257, 0, "packets=257 errors=0"),
             (b"", 1, "No TS packets"),
             (packet[:-1], 1, "Truncated"),
             (packet + b"x", 1, "Truncated"),
             (bytes(188), 1, "packets=1 errors=1")]
    for data, status, text in cases:
        path.write_bytes(data)
        result = subprocess.run([executable, str(path)], capture_output=True, text=True)
        assert result.returncode == status, result
        assert text in result.stdout + result.stderr, result
    assert subprocess.run([executable, str(path) + ".missing"], capture_output=True).returncode == 2
    assert subprocess.run([executable], capture_output=True).returncode == 2

    # POSIX open can succeed for a directory; read must still report an I/O error.
    result = subprocess.run([executable, directory], capture_output=True, text=True)
    assert result.returncode == 2 and "Input read failed" in result.stderr, result
