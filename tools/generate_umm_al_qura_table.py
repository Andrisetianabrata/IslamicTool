"""Regenerate src/UmmAlQuraData.h from the upstream go-hijri table.

Usage:
    python tools/generate_umm_al_qura_table.py
    python tools/generate_umm_al_qura_table.py --source ../go-hijri/ummalqura.go
    python tools/generate_umm_al_qura_table.py --output src/UmmAlQuraData.h

Without --source the script looks for a sibling checkout at
../go-hijri/ummalqura.go and otherwise downloads the pinned upstream file.
"""

import argparse
import re
import urllib.request
from pathlib import Path

UPSTREAM_URL = (
    "https://raw.githubusercontent.com/hablullah/go-hijri/"
    "4f010674d55f2c24b0429a7a5dd70034f3b775ec/ummalqura.go"
)

EXPECTED_COUNT = 1741
EXPECTED_MIN = 28607
EXPECTED_MAX = 79990

MARKER = "var ummalQuraLunationMCJDN = []int64{"


def read_source(path):
    if path is not None:
        return path.read_text(encoding="utf-8")

    sibling = Path(__file__).resolve().parents[2] / "go-hijri" / "ummalqura.go"
    if sibling.is_file():
        print(f"reading {sibling}")
        return sibling.read_text(encoding="utf-8")

    print(f"downloading {UPSTREAM_URL}")
    with urllib.request.urlopen(UPSTREAM_URL) as response:
        return response.read().decode("utf-8")


def parse_values(source):
    block = source.split(MARKER, 1)[1].split("}", 1)[0]
    values = [int(v) for v in re.findall(r"\d+", block)]
    if len(values) != EXPECTED_COUNT:
        raise SystemExit(f"expected {EXPECTED_COUNT} values, found {len(values)}")
    if values[0] != EXPECTED_MIN or values[-1] != EXPECTED_MAX:
        raise SystemExit(
            f"unexpected range {values[0]}..{values[-1]}, "
            f"expected {EXPECTED_MIN}..{EXPECTED_MAX}"
        )
    if values != sorted(values) or len(set(values)) != len(values):
        raise SystemExit("table is not strictly increasing")
    return values


def pack_lengths(values):
    """Pack lunation lengths into 1 bit per lunation plus rare exceptions.

    Almost every lunation is 29 or 30 days, so one bit (30 = 1) describes
    most of the table. Lunations of any other length (there is one 28-day
    lunation in the upstream data) go into a small exception table:
    (index, days) pairs. ``values`` includes a final sentinel start, so
    there are ``len(values) - 1`` lengths to pack.
    """
    lengths = [b - a for a, b in zip(values, values[1:])]
    bits = bytearray((len(lengths) + 7) // 8)
    exceptions = []
    for i, length in enumerate(lengths):
        if length == 30:
            bits[i >> 3] |= 1 << (i & 7)
        elif length != 29:
            exceptions.append((i, length))
    if len(exceptions) > 16:
        raise SystemExit(
            f"too many non-29/30 lunations ({len(exceptions)}); "
            "the 1-bit encoding needs revisiting"
        )
    return bits, exceptions


def render(values):
    base = values[0]
    bits, exceptions = pack_lengths(values)
    lunations = len(values) - 1  # lengths exclude the final sentinel start
    lines = [
        "// Generated from ummalqura.go in hablullah/go-hijri by Radhi Fadlillah (MIT).",
        "// Table owner: Radhi Fadlillah. Part of IslamicTool by Andri Setianabrata.",
        "// Do not edit by hand.",
        "// Regenerate with tools/generate_umm_al_qura_table.py.",
        "#ifndef ISLAMICTOOL_UMMALQURA_DATA_H",
        "#define ISLAMICTOOL_UMMALQURA_DATA_H",
        "",
        "#include <stdint.h>",
        "#include <stddef.h>",
        "",
        "// PROGMEM must come from the platform header, not the fallback below:",
        "// defining it empty here would put the table in RAM on AVR.",
        "#if defined(__AVR__)",
        "#include <avr/pgmspace.h>",
        "#elif defined(ESP8266)",
        "#include <pgmspace.h>",
        "#endif",
        "",
        "#ifndef PROGMEM",
        "#define PROGMEM",
        "#endif",
        "",
        "namespace islamictool {",
        "namespace detail {",
        "",
        "// Start of the first Umm al-Qura lunation as Modified Chronological",
        "// Julian Day Number. Every later start is this base plus the summed",
        "// lengths of the lunations before it, so only lengths are stored.",
        f"static const int32_t kUmmAlQuraLunationBase = {base};",
        "",
        f"// Number of lunation starts in the upstream table, including the",
        f"// final sentinel start after the last lunation ({lunations} lengths).",
        f"static const size_t kUmmAlQuraLunationCount = {len(values)};",
        "",
        "// One bit per lunation, least-significant bit first: 1 = 30 days,",
        f"// 0 = 29 days. exceptions below override individual lunations.",
        "// At 1 bit per lunation the whole table is "
        f"{len(bits)} bytes instead of {len(values) * 2} bytes "
        f"({len(values)} uint16_t offsets).",
        "static const uint8_t kUmmAlQuraDays30Bits[] PROGMEM = {",
    ]

    for i in range(0, len(bits), 16):
        chunk = bits[i:i + 16]
        lines.append("    " + ", ".join(f"0x{b:02X}" for b in chunk) + ",")

    lines.extend(
        [
            "};",
            "",
            "// Lunations whose length is neither 29 nor 30 days, as",
            "// (lunation index, length in days) pairs.",
            f"static const size_t kUmmAlQuraExceptionCount = {len(exceptions)};",
            "static const uint16_t kUmmAlQuraExceptionIndex[] PROGMEM = {"
            + (", ".join(f"{i}U" for i, _ in exceptions) if exceptions else "0U")
            + "};",
            "static const uint8_t kUmmAlQuraExceptionDays[] PROGMEM = {"
            + (", ".join(f"{d}U" for _, d in exceptions) if exceptions else "0U")
            + "};",
            "",
            "}  // namespace detail",
            "}  // namespace islamictool",
            "",
            "#endif  // ISLAMICTOOL_UMMALQURA_DATA_H",
            "",
        ]
    )
    return "\n".join(lines)


def main():
    default_output = Path(__file__).resolve().parents[1] / "src" / "UmmAlQuraData.h"
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path, help="path to ummalqura.go")
    parser.add_argument("--output", type=Path, default=default_output)
    args = parser.parse_args()

    values = parse_values(read_source(args.source))
    args.output.write_text(render(values), encoding="utf-8", newline="\n")
    print(f"wrote {args.output} ({len(values)} entries)")


if __name__ == "__main__":
    main()
