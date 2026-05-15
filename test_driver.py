#!/usr/bin/env python3
"""
test_driver.py — Automated test harness for mydriver
Tests all driver interfaces: read, write, ioctl, error paths
Author: Mir Adeem
"""

import os
import struct
import fcntl
import errno

# ── Device and ioctl constants (must match mydriver.h) ──────────
DEVICE      = "/dev/mydriver"
MAGIC       = ord('k')

# _IO / _IOR / _IOW encoding (matches kernel macros)
# _IOC(dir, type, nr, size)
# dir: 0=none, 1=write(user→kernel), 2=read(kernel→user)
def _IOC(direction, magic, nr, size):
    return (direction << 30) | (magic << 8) | (nr) | (size << 16)

IO_NONE  = 0
IO_READ  = 2
IO_WRITE = 1

def _IO(magic, nr):         return _IOC(IO_NONE,  magic, nr, 0)
def _IOR(magic, nr, size):  return _IOC(IO_READ,  magic, nr, size)
def _IOW(magic, nr, size):  return _IOC(IO_WRITE, magic, nr, size)

MYDRIVER_CLEAR    = _IO (MAGIC, 0)
MYDRIVER_GET_LEN  = _IOR(MAGIC, 1, struct.calcsize('i'))
MYDRIVER_SET_MODE = _IOW(MAGIC, 2, struct.calcsize('i'))

# ── Test framework ───────────────────────────────────────────────
passed = 0
failed = 0

def check(name, condition, detail=""):
    global passed, failed
    status = "PASS" if condition else "FAIL"
    marker = "✓" if condition else "✗"
    print(f"  [{status}] {marker} {name}" + (f" ({detail})" if detail else ""))
    if condition:
        passed += 1
    else:
        failed += 1

# ── Tests ────────────────────────────────────────────────────────
def run_tests():
    print("=" * 50)
    print("  mydriver Test Harness")
    print("=" * 50)

    # Open device
    try:
        fd = os.open(DEVICE, os.O_RDWR)
        check("Open /dev/mydriver", True)
    except OSError as e:
        check("Open /dev/mydriver", False, str(e))
        print("\nCannot open device — is the driver loaded?")
        return

    # ── Test 1: Write ────────────────────────────────────────────
    print("\n--- Read / Write ---")
    test_data = b"hello from python"
    try:
        n = os.write(fd, test_data)
        check("Write data to driver", n == len(test_data),
              f"wrote {n}/{len(test_data)} bytes")
    except OSError as e:
        check("Write data to driver", False, str(e))

    # ── Test 2: Read back ────────────────────────────────────────
    os.close(fd)
    fd = os.open(DEVICE, os.O_RDWR)   # reopen resets file position
    try:
        data = os.read(fd, 256)
        check("Read data back", data == test_data,
              f"got: {data!r}")
    except OSError as e:
        check("Read data back", False, str(e))

    # ── Test 3: GET_LEN ──────────────────────────────────────────
    print("\n--- ioctl commands ---")
    try:
        buf = struct.pack('i', 0)
        result = fcntl.ioctl(fd, MYDRIVER_GET_LEN, buf)
        length = struct.unpack('i', result)[0]
        check("GET_LEN returns correct length",
              length == len(test_data),
              f"expected {len(test_data)}, got {length}")
    except OSError as e:
        check("GET_LEN ioctl", False, str(e))

    # ── Test 4: SET_MODE ─────────────────────────────────────────
    try:
        buf = struct.pack('i', 42)
        fcntl.ioctl(fd, MYDRIVER_SET_MODE, buf)
        check("SET_MODE ioctl accepted", True, "mode=42")
    except OSError as e:
        check("SET_MODE ioctl", False, str(e))

    # ── Test 5: CLEAR ────────────────────────────────────────────
    try:
        fcntl.ioctl(fd, MYDRIVER_CLEAR)
        check("CLEAR ioctl accepted", True)
    except OSError as e:
        check("CLEAR ioctl", False, str(e))

    # ── Test 6: GET_LEN after clear ──────────────────────────────
    try:
        buf = struct.pack('i', 0)
        result = fcntl.ioctl(fd, MYDRIVER_GET_LEN, buf)
        length = struct.unpack('i', result)[0]
        check("GET_LEN is 0 after CLEAR", length == 0,
              f"got {length}")
    except OSError as e:
        check("GET_LEN after CLEAR", False, str(e))

    # ── Test 7: Oversized write (error path) ─────────────────────
    print("\n--- Error paths ---")
    try:
        big_data = b"X" * 300   # BUF_SIZE is 256 — driver should clamp it
        n = os.write(fd, big_data)
        check("Oversized write clamped safely",
              n <= 255,
              f"driver accepted {n} bytes (max 255)")
    except OSError as e:
        check("Oversized write handled", False, str(e))

    os.close(fd)

    # ── Summary ──────────────────────────────────────────────────
    print("\n" + "=" * 50)
    print(f"  Results: {passed} passed, {failed} failed")
    print("=" * 50)

if __name__ == "__main__":
    run_tests()