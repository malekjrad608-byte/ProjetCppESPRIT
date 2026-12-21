#!/usr/bin/env python3
"""
Bridge Wokwi RFC2217 TCP serial <-> one com0com virtual COM endpoint.

Install:
    py -m pip install pyserial

Example:
    py bridge_wokwi_com.py --tcp-port 4000 --virtual-port COM10 --baud 9600

Configure com0com as a pair, for example COM10 <-> COM11:
- This script opens COM10.
- ANIWORLD opens COM11.
"""

import argparse
import threading
import time

import serial


def copy_bytes(source, destination, stop_event, label):
    while not stop_event.is_set():
        try:
            waiting = source.in_waiting
            data = source.read(waiting if waiting > 0 else 1)
            if data:
                destination.write(data)
                destination.flush()
        except (serial.SerialException, OSError) as exc:
            print(f"[{label}] Serial error: {exc}")
            stop_event.set()
            return


def main():
    parser = argparse.ArgumentParser(description="Wokwi RFC2217 to virtual COM bridge")
    parser.add_argument("--tcp-host", default="127.0.0.1")
    parser.add_argument("--tcp-port", type=int, default=4000)
    parser.add_argument("--virtual-port", required=True,
                        help="One side of the com0com virtual COM pair, e.g. COM10")
    parser.add_argument("--baud", type=int, default=9600)
    args = parser.parse_args()

    url = f"rfc2217://{args.tcp_host}:{args.tcp_port}"
    stop_event = threading.Event()

    try:
        print(f"Connecting to Wokwi serial server: {url}")
        tcp_serial = serial.serial_for_url(
            url, baudrate=args.baud, timeout=0.05, write_timeout=1
        )
        print(f"Opening virtual port: {args.virtual_port}")
        virtual_serial = serial.Serial(
            args.virtual_port, baudrate=args.baud, timeout=0.05, write_timeout=1
        )
    except (serial.SerialException, OSError) as exc:
        print(f"Cannot open the serial bridge: {exc}")
        return 1

    print("Bridge active. Keep the Wokwi simulator visible. Press Ctrl+C to stop.")
    threads = [
        threading.Thread(
            target=copy_bytes,
            args=(tcp_serial, virtual_serial, stop_event, "Wokwi -> COM"),
            daemon=True,
        ),
        threading.Thread(
            target=copy_bytes,
            args=(virtual_serial, tcp_serial, stop_event, "COM -> Wokwi"),
            daemon=True,
        ),
    ]

    for thread in threads:
        thread.start()

    try:
        while not stop_event.is_set():
            time.sleep(0.2)
    except KeyboardInterrupt:
        print("\nStopping bridge...")
    finally:
        stop_event.set()
        tcp_serial.close()
        virtual_serial.close()

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
