"""Regenerate src/JavaneseData.h from the pustaka-javanese-calendar sources.

Usage:
    python tools/generate_javanese_table.py
    python tools/generate_javanese_table.py --source ../pustaka-javanese-calendar

Without --source the script looks for a sibling checkout at
../pustaka-javanese-calendar and otherwise downloads the pinned upstream
files from https://github.com/Andrisetianabrata/pustaka-javanese-calendar.

The Javanese "abadi" month-start formulas are 12 months x 8 windu years of
(dino, pasaran) offset pairs, with dino in 1..7 and pasaran in 1..5. Each
pair packs into one byte: ((dino - 1) << 3) | (pasaran - 1). The whole
table is therefore 96 bytes.
"""

import argparse
import re
import urllib.request
from pathlib import Path

UPSTREAM_REPO = "https://github.com/Andrisetianabrata/pustaka-javanese-calendar"
PINNED_COMMIT = "3ecc4bf8ae8ffb681197b55dbca34355288be9be"

MONTHS = [
    "mukarom",
    "sapar",
    "robiulawal",
    "robiulakir",
    "jumadilawal",
    "jumadilakir",
    "rojab",
    "sakban",
    "romadon",
    "sawal",
    "dulkodah",
    "dulkijah",
]
WINDU = ["alip", "ehe", "jimawal", "je", "dal", "be", "wawu", "jimakir"]


def rumus_filename(month):
    return f"rumus_apalan_awal_bulan_{month}_abadi.ts"


def read_source(source, month):
    name = rumus_filename(month)
    if source is not None:
        path = source / "src" / name
        if not path.is_file():
            raise SystemExit(f"missing {path}")
        return path.read_text(encoding="utf-8")
    sibling = Path(__file__).resolve().parents[2] / "pustaka-javanese-calendar"
    sibling_file = sibling / "src" / name
    if sibling_file.is_file():
        return sibling_file.read_text(encoding="utf-8")
    url = f"{UPSTREAM_REPO.replace('github.com', 'raw.githubusercontent.com')}/{PINNED_COMMIT}/src/{name}"
    print(f"downloading {url}")
    with urllib.request.urlopen(url) as response:
        return response.read().decode("utf-8")


def parse_month(source_text, month):
    """Return {(dino, pasaran) by windu index} parsed from one rumus file."""
    rumus = {}
    for var, dino, pasaran in re.findall(
        r"const\s+(\w+)\s*=\s*\{[^}]*?dino:\s*(\d+),\s*pasaran:\s*(\d+),",
        source_text,
        flags=re.DOTALL,
    ):
        rumus[var] = (int(dino), int(pasaran))
    if len(rumus) != 8:
        raise SystemExit(f"{month}: expected 8 rumus values, found {len(rumus)}")

    by_windu = {}
    for taun_symbol, rumus_var in re.findall(
        r"taun:\s*ARANING_TAHUN_SEWINDU\.get\(_(\w+)\),\s*rumus:\s*(\w+),",
        source_text,
    ):
        taun_name = taun_symbol.lower()
        if taun_name not in WINDU:
            raise SystemExit(f"{month}: unexpected windu year {taun_symbol}")
        if rumus_var not in rumus:
            raise SystemExit(f"{month}: unknown rumus {rumus_var}")
        by_windu[WINDU.index(taun_name)] = rumus[rumus_var]
    if sorted(by_windu) != list(range(8)):
        raise SystemExit(f"{month}: windu mapping incomplete: {sorted(by_windu)}")
    return [by_windu[i] for i in range(8)]


def pack(pairs):
    dino, pasaran = pairs
    if not (1 <= dino <= 7 and 1 <= pasaran <= 5):
        raise SystemExit(f"rumus out of range: {pairs}")
    return ((dino - 1) << 3) | (pasaran - 1)


def render(table):
    lines = [
        "// Generated from pustaka-javanese-calendar (Andrisetianabrata fork of",
        "// kalenderjawa/pustaka by KalenderJawa.Dev), MIT.",
        "// Formula owner: KalenderJawa.Dev. Part of IslamicTool by Andri Setianabrata.",
        "// Do not edit by hand.",
        f"// Pinned upstream commit: {PINNED_COMMIT}.",
        "// Regenerate with tools/generate_javanese_table.py.",
        "#ifndef ISLAMICTOOL_JAVANESE_DATA_H",
        "#define ISLAMICTOOL_JAVANESE_DATA_H",
        "",
        "#include <stdint.h>",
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
        "namespace javanese {",
        "namespace detail {",
        "",
        "// Eternal month-start formulas: packed (dino, pasaran) offset pair for",
        "// each of the 12 months x 8 windu years, month-major order. One byte",
        "// per pair: ((dino - 1) << 3) | (pasaran - 1), dino in 1..7 and",
        "// pasaran in 1..5. The whole table is 96 bytes.",
        "static const uint8_t kMonthStartRumus[] PROGMEM = {",
    ]
    flat = [pack(pair) for row in table for pair in row]
    for i in range(0, len(flat), 16):
        chunk = flat[i:i + 16]
        lines.append("    " + ", ".join(f"0x{b:02X}" for b in chunk) + ",")
    lines.extend(
        [
            "};",
            "",
            "}  // namespace detail",
            "}  // namespace javanese",
            "}  // namespace islamictool",
            "",
            "#endif  // ISLAMICTOOL_JAVANESE_DATA_H",
            "",
        ]
    )
    return "\n".join(lines)


def main():
    default_output = Path(__file__).resolve().parents[1] / "src" / "JavaneseData.h"
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path, help="path to pustaka-javanese-calendar checkout")
    parser.add_argument("--output", type=Path, default=default_output)
    args = parser.parse_args()

    table = [parse_month(read_source(args.source, month), month) for month in MONTHS]
    args.output.write_text(render(table), encoding="utf-8", newline="\n")
    print(f"wrote {args.output} (12 months x 8 windu years = 96 packed rumus)")


if __name__ == "__main__":
    main()
