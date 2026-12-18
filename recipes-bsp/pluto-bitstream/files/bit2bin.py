#!/usr/bin/env python3
"""Convert a Xilinx .bit file to the .bin format of the Linux Zynq FPGA manager.

The Zynq FPGA manager (drivers/fpga/zynq-fpga.c) needs the configuration data
without the .bit header and with the bytes of each 32-bit word in reverse
sequence. The sync word AA 99 55 66 then reads 66 55 99 AA.

Usage: bit2bin.py INPUT.bit OUTPUT.bin
"""
import struct
import sys

SYNC_BIN = b"\x66\x55\x99\xaa"


def read_bit(path):
    """Return the header fields and the configuration data of a .bit file."""
    with open(path, "rb") as f:
        data = f.read()

    # Field 1: 2-byte length and a fixed 9-byte value.
    # Field 2: 2-byte length (value 1). Then the keyed fields 'a' to 'e'.
    (len1,) = struct.unpack(">H", data[0:2])
    pos = 2 + len1
    pos += 2

    fields = {}
    while pos < len(data):
        key = chr(data[pos])
        pos += 1
        if key == "e":
            (size,) = struct.unpack(">I", data[pos:pos + 4])
            pos += 4
            return fields, data[pos:pos + size]
        (size,) = struct.unpack(">H", data[pos:pos + 2])
        pos += 2
        fields[key] = data[pos:pos + size].rstrip(b"\x00").decode(errors="replace")
        pos += size

    raise ValueError("no configuration data field ('e') in " + path)


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)

    fields, config = read_bit(sys.argv[1])
    if len(config) % 4:
        sys.exit("configuration data length is not a multiple of 4")

    swapped = bytearray(len(config))
    for i in range(0, len(config), 4):
        swapped[i:i + 4] = config[i:i + 4][::-1]

    if SYNC_BIN not in swapped[:1024]:
        sys.exit("sync word not found in the converted data")

    with open(sys.argv[2], "wb") as f:
        f.write(swapped)

    print("design: %s, part: %s, date: %s %s, size: %d bytes" % (
        fields.get("a", "?"), fields.get("b", "?"),
        fields.get("c", "?"), fields.get("d", "?"), len(swapped)))


if __name__ == "__main__":
    main()
