#!/usr/bin/env python3
"""Convert a simple SVG into a Pebble Draw Command image (.pdc).

Usage: python3 tools/svg2pdc.py resources/fish.svg resources/fish.pdc

Supports what Figma exports for straight-line art: <path> elements using the
absolute commands M, L, H, V and Z, with hex or "black"/"white" colours.
Anything else is an error, so art never gets dropped silently.
"""
import re
import struct
import sys
import xml.etree.ElementTree as ET

PRECISE_PATH = 3  # points are stored in 1/8 pixel
NAMED = {"black": "#000000", "white": "#FFFFFF"}


def colour(value):
    """Nearest Pebble colour as an ARGB byte; 0 is transparent."""
    if value in (None, "none"):
        return 0
    value = NAMED.get(value, value)
    if not re.fullmatch(r"#[0-9A-Fa-f]{6}", value):
        sys.exit(f"Unsupported colour: {value}")
    r, g, b = (round(int(value[i:i + 2], 16) / 85) for i in (1, 3, 5))
    return 0b11000000 | r << 4 | g << 2 | b


def subpaths(d):
    """Return [(points, is_closed)] for a path's d attribute."""
    tokens = re.findall(r"[A-Za-z]|-?(?:\d+\.?\d*|\.\d+)", d)
    paths, points, command, i = [], [], None, 0

    def number():
        nonlocal i
        i += 1
        return float(tokens[i - 1])

    while i < len(tokens):
        if tokens[i].isalpha():
            command = tokens[i]
            i += 1
            if command == "Z":
                if points[-1] == points[0]:
                    points.pop()  # Z already closes the shape
                paths.append((points, True))
                points = []
                continue
        if command == "M":
            if points:
                paths.append((points, False))
            points = [(number(), number())]
            command = "L"
        elif command == "L":
            points.append((number(), number()))
        elif command == "H":
            points.append((number(), points[-1][1]))
        elif command == "V":
            points.append((points[-1][0], number()))
        else:
            sys.exit(f"Unsupported path command: {command}")
    if points:
        paths.append((points, False))
    return paths


def join_lines(paths):
    """Join two open lines that start at the same point into one line."""
    out = []
    for points, closed in paths:
        if out and not closed and not out[-1][1] and out[-1][0][0] == points[0]:
            out[-1] = (out[-1][0][::-1] + points[1:], False)
        else:
            out.append((points, closed))
    return out


def main(source, target):
    root = ET.parse(source).getroot()
    commands = []  # [points, closed, fill, stroke, width]
    for node in root:
        if not node.tag.endswith("}path"):
            sys.exit(f"Unsupported element: {node.tag}")
        fill = colour(node.get("fill", root.get("fill")))
        stroke = colour(node.get("stroke"))
        width = round(float(node.get("stroke-width", 1))) if stroke else 0
        for points, closed in join_lines(subpaths(node.get("d"))):
            last = commands[-1] if commands else None
            if last and last[0] == points and not last[3] and not fill:
                last[1], last[3], last[4] = closed, stroke, width  # fill + outline
            else:
                commands.append([points, closed, fill, stroke, width])

    width, height = (round(float(v)) for v in root.get("viewBox").split()[2:])
    body = struct.pack("<BBhhH", 1, 0, width, height, len(commands))
    for points, closed, fill, stroke, stroke_width in commands:
        body += struct.pack("<BBBBBHH", PRECISE_PATH, 0, stroke, stroke_width,
                            fill, not closed, len(points))
        for x, y in points:
            body += struct.pack("<hh", round(x * 8), round(y * 8))
    with open(target, "wb") as f:
        f.write(b"PDCI" + struct.pack("<I", len(body)) + body)
    print(f"{target}: {len(commands)} draw commands, {len(body) + 8} bytes")


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    main(sys.argv[1], sys.argv[2])
