#!/usr/bin/env python3
"""
CAN Traffic Generator for Waveshare USB-CAN-A
---------------------------------------------
Standalone variable-traffic sender for the Waveshare USB-CAN-A serial adapter.
It does not use SocketCAN (USB-CAN-A appears as /dev/ttyUSBx).

Install:
    python3 -m pip install pyserial

Safe preview (does not open the adapter or transmit):
    python3 can_traffic_generator.py --dry-run --profile mixed --count 20000

Transmit on an isolated test bus:
    python3 can_traffic_generator.py --transmit --device /dev/ttyUSB0 \
        --bitrate 500000 --profile random --count 20000 \
        --gap-min-ms 20 --gap-max-ms 500 --dlc-min 1 --dlc-max 8 --seed 1234

IMPORTANT:
  * --transmit is required; without it the program only previews the test.
  * Use only on an isolated test CAN bus, not a vehicle or safety-critical bus.
  * Classical CAN only: 11-bit standard IDs and 0..8 data bytes.
  * The adapter's serial port defaults to 2,000,000 baud, 8 data bits,
    no parity, 1 stop bits (8N1).
"""
from __future__ import annotations

import argparse
import random
import signal
import sys
import time
from dataclasses import dataclass

try:
    import serial
except ImportError:
    serial = None

SPEED_CODES = {
    1_000_000: 0x01, 800_000: 0x02, 500_000: 0x03,
    400_000: 0x04, 250_000: 0x05, 200_000: 0x06,
    125_000: 0x07, 100_000: 0x08, 50_000: 0x09,
    20_000: 0x0A, 10_000: 0x0B, 5_000: 0x0C,
}

@dataclass
class Stats:
    sent: int = 0
    errors: int = 0
    started: float = 0.0

def checksum(data: bytes) -> int:
    return sum(data) & 0xFF

def build_config_packet(bitrate: int) -> bytes:
    """Waveshare USB-CAN-A fixed-20-byte configuration packet."""
    if bitrate not in SPEED_CODES:
        raise ValueError(f"Unsupported adapter bitrate: {bitrate}")
    # AA 55 12 speed standard-frame filter(8) mode normal + reserved(5) checksum
    packet = bytearray([0xAA, 0x55, 0x12, SPEED_CODES[bitrate], 0x01])
    packet.extend([0x00] * 8)       # filter ID + mask ID
    packet.append(0x00)              # normal mode
    packet.extend([0x01, 0, 0, 0, 0])
    packet.append(checksum(packet[2:19]))
    assert len(packet) == 20
    return bytes(packet)

def build_data_packet(can_id: int, data: bytes) -> bytes:
    """Waveshare USB-CAN-A fixed-20-byte standard data-frame packet."""
    if not 0 <= can_id <= 0x7FF:
        raise ValueError("Standard CAN ID must be 0x000..0x7FF")
    if len(data) > 8:
        raise ValueError("Classical CAN payload cannot exceed 8 bytes")
    packet = bytearray([0xAA, 0x55, 0x01, 0x01, 0x01])
    packet.extend(can_id.to_bytes(4, byteorder="big"))
    packet.append(len(data))
    packet.extend(data)
    packet.extend([0x00] * (8 - len(data)))
    packet.append(0x00)              # reserved
    packet.append(checksum(packet[2:19]))
    assert len(packet) == 20
    return bytes(packet)

def parse_args():
    p = argparse.ArgumentParser(
        description="Variable CAN traffic generator for Waveshare USB-CAN-A"
    )
    p.add_argument("--device", default="/dev/ttyUSB0", help="USB-CAN-A serial device")
    p.add_argument("--serial-baud", type=int, default=2_000_000,
                   help="Adapter serial baud rate (default: 2000000)")
    p.add_argument("--bitrate", type=int, choices=sorted(SPEED_CODES),
                   default=500_000, help="CAN bus bitrate (default: 500000)")
    p.add_argument("--profile", choices=("steady", "random", "burst", "mixed"),
                   default="mixed")
    p.add_argument("--count", type=int, default=20_000,
                   help="Total frames; 0 means unlimited when --duration is set")
    p.add_argument("--duration", type=float, default=0,
                   help="Maximum runtime in seconds; 0 disables duration limit")
    p.add_argument("--steady-gap-ms", type=float, default=400)
    p.add_argument("--gap-min-ms", type=float, default=20)
    p.add_argument("--gap-max-ms", type=float, default=500)
    p.add_argument("--dlc-min", type=int, default=1)
    p.add_argument("--dlc-max", type=int, default=8)
    p.add_argument("--id-min", type=lambda s: int(s, 0), default=0x100)
    p.add_argument("--id-max", type=lambda s: int(s, 0), default=0x7FF)
    p.add_argument("--burst-min", type=int, default=10)
    p.add_argument("--burst-max", type=int, default=100)
    p.add_argument("--burst-gap-ms", type=float, default=5)
    p.add_argument("--idle-min-ms", type=float, default=500)
    p.add_argument("--idle-max-ms", type=float, default=3000)
    p.add_argument("--seed", type=int, default=None,
                   help="Random seed; same seed reproduces the generated pattern")
    p.add_argument("--report-every", type=int, default=1000)
    p.add_argument("--transmit", action="store_true",
                   help="Actually open the adapter and transmit frames")
    p.add_argument("--dry-run", action="store_true",
                   help="Preview generated traffic (default; no adapter access)")
    a = p.parse_args()

    if a.count < 0 or a.duration < 0 or (a.count == 0 and a.duration == 0):
        p.error("Set a positive --count or a positive --duration")
    if a.transmit and a.dry_run:
        p.error("Choose either --transmit or --dry-run, not both")
    if not (1 <= a.dlc_min <= a.dlc_max <= 8):
        p.error("--dlc-min/--dlc-max must be within 1..8 for this test tool")
    if not (0 <= a.id_min <= a.id_max <= 0x7FF):
        p.error("Standard CAN IDs must be within 0x000..0x7FF")
    for lo, hi, name in (
        (a.gap_min_ms, a.gap_max_ms, "random gap"),
        (a.idle_min_ms, a.idle_max_ms, "idle gap"),
    ):
        if lo < 0 or hi < lo:
            p.error(f"Invalid {name} range")
    if min(a.steady_gap_ms, a.burst_gap_ms) < 0:
        p.error("Gaps cannot be negative")
    if a.burst_min < 1 or a.burst_max < a.burst_min:
        p.error("Invalid burst size range")
    if a.report_every < 1:
        p.error("--report-every must be >= 1")
    return a

def main() -> int:
    a = parse_args()
    rng = random.Random(a.seed)
    stats = Stats(started=time.monotonic())
    stop = False

    def stop_handler(_sig, _frame):
        nonlocal stop
        stop = True

    signal.signal(signal.SIGINT, stop_handler)
    signal.signal(signal.SIGTERM, stop_handler)

    preview = not a.transmit
    port = None
    if a.transmit:
        if serial is None:
            print("Missing dependency: python3 -m pip install pyserial", file=sys.stderr)
            return 2
        try:
            port = serial.Serial(
                a.device, baudrate=a.serial_baud, bytesize=serial.EIGHTBITS,
                parity=serial.PARITY_NONE, stopbits=serial.STOPBITS_ONE,
                timeout=1, write_timeout=2
            )
            time.sleep(0.15)
            port.reset_input_buffer()
            port.write(build_config_packet(a.bitrate))
            port.flush()
            time.sleep(0.10)
        except Exception as exc:
            if port:
                port.close()
            print(f"Adapter setup failed: {exc}", file=sys.stderr)
            return 2

    def limits_reached() -> bool:
        if stop:
            return True
        if a.count and stats.sent >= a.count:
            return True
        if a.duration and (time.monotonic() - stats.started) >= a.duration:
            return True
        return False

    def send_one() -> bool:
        can_id = rng.randint(a.id_min, a.id_max)
        dlc = rng.randint(a.dlc_min, a.dlc_max)
        payload = bytes(rng.randrange(256) for _ in range(dlc))
        packet = build_data_packet(can_id, payload)
        try:
            if port:
                written = port.write(packet)
                if written != len(packet):
                    raise IOError(f"short serial write: {written}/20 bytes")
            stats.sent += 1
            if stats.sent == 1 or stats.sent % a.report_every == 0:
                elapsed = time.monotonic() - stats.started
                rate = stats.sent / elapsed if elapsed > 0 else 0
                mode = "PREVIEW" if preview else "TX"
                print(f"{mode} {stats.sent:,} | ID=0x{can_id:03X} | "
                      f"DLC={dlc} | DATA={payload.hex(' ').upper()} | "
                      f"{rate:.2f} frames/s")
            return True
        except Exception as exc:
            stats.errors += 1
            print(f"\nTransmit error at frame {stats.sent + 1}: {exc}", file=sys.stderr)
            return False

    print(f"CAN Traffic Generator | {a.profile.upper()} | "
          f"{a.bitrate:,} bit/s | device={a.device}")
    print(f"Frames={a.count:,} | DLC={a.dlc_min}..{a.dlc_max} | "
          f"IDs=0x{a.id_min:03X}..0x{a.id_max:03X} | "
          f"seed={a.seed if a.seed is not None else 'random'}")
    if preview:
        print("PREVIEW ONLY — no adapter opened and no CAN frames transmitted.")
    else:
        print("TRANSMIT MODE — use only on an isolated test CAN bus.")

    try:
        while not limits_reached():
            if a.profile == "steady":
                delay_ms = a.steady_gap_ms
                if not send_one():
                    break
                time.sleep(delay_ms / 1000)
            elif a.profile == "random":
                if not send_one():
                    break
                delay_ms = rng.uniform(a.gap_min_ms, a.gap_max_ms)
                if delay_ms:
                    time.sleep(delay_ms / 1000)
            elif a.profile == "burst":
                burst_n = rng.randint(a.burst_min, a.burst_max)
                for idx in range(burst_n):
                    if limits_reached() or not send_one():
                        break
                    if idx + 1 < burst_n and a.burst_gap_ms:
                        time.sleep(a.burst_gap_ms / 1000)
                if not limits_reached():
                    idle = rng.uniform(a.idle_min_ms, a.idle_max_ms)
                    if idle:
                        time.sleep(idle / 1000)
            else:  # mixed: random phase selection; seed makes it repeatable
                phase = rng.choice(("steady", "random", "burst"))
                if phase == "steady":
                    if not send_one():
                        break
                    time.sleep(a.steady_gap_ms / 1000)
                elif phase == "random":
                    if not send_one():
                        break
                    time.sleep(rng.uniform(a.gap_min_ms, a.gap_max_ms) / 1000)
                else:
                    burst_n = rng.randint(a.burst_min, a.burst_max)
                    for idx in range(burst_n):
                        if limits_reached() or not send_one():
                            break
                        if idx + 1 < burst_n and a.burst_gap_ms:
                            time.sleep(a.burst_gap_ms / 1000)
                    if not limits_reached():
                        time.sleep(rng.uniform(a.idle_min_ms, a.idle_max_ms) / 1000)
    finally:
        if port:
            port.close()

    elapsed = time.monotonic() - stats.started
    avg = stats.sent / elapsed if elapsed > 0 else 0
    print(f"\nComplete: frames={stats.sent:,}, errors={stats.errors}, "
          f"elapsed={elapsed:.1f}s, average={avg:.2f} frames/s")
    return 0 if stats.errors == 0 else 1

if __name__ == "__main__":
    raise SystemExit(main())
