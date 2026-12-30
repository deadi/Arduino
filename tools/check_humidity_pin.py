#!/usr/bin/env python3
"""Verify that every sketch wires the humidity sensor (DHT or soil) to the same pin.

All sketches for one board read the same kind of humidity sensor on one physical pin.
The pin is compared per board type (Mega 2560, Pico W) and sensor kind (DHT, soil): the
Mega DHT11 sits on D2, an analog soil sensor needs an ADC pin (Mega A0, Pico W GP26).

A sketch that uses a DHT counts as DHT, any other humidity sensor as soil. Nothing in
the Arduino toolchain notices when one sketch's pin drifts out of sync with the
others -- each sketch compiles fine on its own -- so this script is the guardrail,
run from CI on every push and pull request.

How it works
------------
A *sketch* is a directory containing a ``.ino`` file. For each sketch:

1. Decide whether it uses a humidity sensor at all, by matching SENSOR_PATTERNS
   against the ``.ino`` only (not its sibling headers). A sketch folder can carry a
   vendored copy of ``dht_nonblocking.{h,cpp}`` without the sketch itself using it.
   Sketches with no match are skipped, never failed.
2. Extract the pin, searching the ``.ino`` plus any sibling ``.h`` / ``.hpp`` /
   ``.cpp`` / ``.c`` in the same folder, since the declaration may live in a local
   header. PIN_PATTERNS matches pin-named ``#define`` / ``const`` declarations,
   DHT constructor arguments, and ``dht.begin(...)`` / ``dht.setup(...)`` calls.
3. Resolve a symbolic argument (``DHT_nonblocking dht(DHT_SENSOR_PIN, ...)``)
   through a per-sketch table of integer ``#define`` and ``const`` values.

The run fails (exit 1) when sketches disagree on the pin, when a sketch that uses
the sensor declares no pin, or when a single sketch declares two different pins.

Assumptions and known limits
----------------------------
* Comments and string/char literals are blanked before matching, so a
  commented-out ``// #define DHTPIN 7`` does not count. Positions are preserved,
  so reported line numbers refer to the real file.
* Pin values must be literals somewhere: decimal, hex (``0x02``), or an analog
  name (``A0``). Values that only exist after arithmetic or build flags
  (``-DDHTPIN=...``) are not resolved and read as "no pin found".
* ``A0`` and ``14`` are the same physical pin on an Uno, but are compared as
  written -- the point is that the sketches agree textually, which is what keeps
  them easy to read side by side.
* The regex lists below are the extension points: add a pattern, keep the ``pin``
  named group, and the rest of the script needs no change.

Usage
-----
    python3 tools/check_humidity_pin.py [REPO_ROOT]

REPO_ROOT defaults to the repository containing this script.
"""

from __future__ import annotations

import os
import re
import sys

# --- extension point 1: does this sketch use a humidity sensor at all? --------
# Matched against the .ino source only.
SENSOR_PATTERNS = [
    re.compile(r'#\s*include\s*[<"]\s*(?:dht|DHT)[A-Za-z0-9_]*\.h\s*[>"]'),
    re.compile(r'#\s*include\s*[<"]\s*SimpleDHT\.h\s*[>"]'),
    re.compile(r"\bDHT_nonblocking\b"),
    re.compile(r"\bDHTesp\b"),
    re.compile(r"\bSimpleDHT\d*\b"),
    re.compile(r"\bDHT_SENSOR_TYPE\b"),
    re.compile(r"\breadHumidity\b"),
    re.compile(r"\bDHT(?:11|21|22)\b"),
    # analog soil moisture sensor, pin declared as SOIL_HUMIDITY_PIN or similar
    re.compile(r"\b\w*HUMIDITY_PIN\b"),
]

# A literal pin value, or an identifier to resolve through the symbol table.
_VALUE = r"(?:0[xX][0-9a-fA-F]+|\d+|A\d+|[A-Za-z_]\w*)"

# Identifiers that name a humidity-sensor pin.
PIN_NAME_RE = re.compile(
    r"(?:dht|hum|feucht)\w*_?pin|pin_?\w*(?:dht|hum|feucht)", re.IGNORECASE
)

# Class names whose first constructor argument is the data pin.
_DHT_CLASSES = r"(?:DHT_nonblocking|DHTesp|DHTNEW|SimpleDHT\d*|DHT)"

# --- extension point 2: where a pin can be declared --------------------------
# Every pattern must expose a named group `pin`. Patterns with a `name` group are
# only treated as pin declarations when `name` matches PIN_NAME_RE.
PIN_PATTERNS = [
    # #define DHTPIN 2
    (
        "#define",
        re.compile(
            r"^[ \t]*#[ \t]*define[ \t]+(?P<name>\w+)[ \t]+(?P<pin>" + _VALUE + r")\b",
            re.MULTILINE,
        ),
    ),
    # static const int DHT_SENSOR_PIN = 2;   /   byte dhtPin = 2;
    (
        "variable",
        re.compile(
            r"\b(?:static\s+|constexpr\s+|const\s+|volatile\s+|unsigned\s+)*"
            r"(?:int|uint8_t|uint16_t|byte|short|long)\s+"
            r"(?P<name>\w+)\s*=\s*(?P<pin>" + _VALUE + r")\b"
        ),
    ),
    # DHT_nonblocking dht_sensor(DHT_SENSOR_PIN, DHT_SENSOR_TYPE);
    (
        "constructor",
        re.compile(
            r"\b" + _DHT_CLASSES + r"\s+\w+\s*[({]\s*(?P<pin>" + _VALUE + r")\s*[,)}]"
        ),
    ),
    # dht.begin(2);  /  dht.setup(2, DHTesp::DHT11);
    (
        "begin/setup",
        re.compile(
            r"\b\w*(?:dht|hum|feucht)\w*\s*(?:\.|->)\s*(?:begin|setup)\s*\(\s*"
            r"(?P<pin>" + _VALUE + r")\s*[,)]",
            re.IGNORECASE,
        ),
    ),
]

# Integer constants, used to resolve a symbolic pin argument.
SYMBOL_PATTERNS = [
    re.compile(
        r"^[ \t]*#[ \t]*define[ \t]+(?P<name>\w+)[ \t]+(?P<value>" + _VALUE + r")\b",
        re.MULTILINE,
    ),
    re.compile(
        r"\b(?:static\s+|constexpr\s+|const\s+|volatile\s+|unsigned\s+)*"
        r"(?:int|uint8_t|uint16_t|byte|short|long)\s+"
        r"(?P<name>\w+)\s*=\s*(?P<value>" + _VALUE + r")\b"
    ),
]

SIBLING_SUFFIXES = (".h", ".hpp", ".cpp", ".c", ".ino")
SKIP_DIRS = {".git", ".github", "tools", "libraries", "build"}
_LITERAL_RE = re.compile(r"^(?:0[xX][0-9a-fA-F]+|\d+|A\d+)$")


def strip_comments(src: str) -> str:
    """Blank out comments and string/char literals, preserving every position."""
    out: list[str] = []
    state = None  # None | 'line' | 'block' | 'str' | 'char'
    i, n = 0, len(src)
    while i < n:
        c = src[i]
        nxt = src[i + 1] if i + 1 < n else ""
        if state is None:
            if c == "/" and nxt == "/":
                state, i = "line", i + 2
                out.append("  ")
            elif c == "/" and nxt == "*":
                state, i = "block", i + 2
                out.append("  ")
            elif c in '"\'':
                state, i = ("str" if c == '"' else "char"), i + 1
                out.append(" ")
            else:
                out.append(c)
                i += 1
            continue
        if state == "line":
            if c == "\n":
                state = None
                out.append("\n")
            else:
                out.append(" ")
            i += 1
            continue
        if state == "block":
            if c == "*" and nxt == "/":
                state, i = None, i + 2
                out.append("  ")
            else:
                out.append("\n" if c == "\n" else " ")
                i += 1
            continue
        # inside a string or char literal
        if c == "\\":
            out.append("  ")
            i += 2
            continue
        if (state == "str" and c == '"') or (state == "char" and c == "'"):
            state = None
            out.append(" ")
            i += 1
            continue
        out.append("\n" if c == "\n" else " ")
        i += 1
    return "".join(out)


def normalise(value: str) -> str:
    """Canonical form of a literal pin value, or '' if it is not a literal."""
    if not _LITERAL_RE.match(value):
        return ""
    if value[0] in "Aa" and value[1:].isdigit():
        return value.upper()
    return str(int(value, 0))


BOARD_HINTS = [
    ("Pico W", re.compile(r"Raspberry Pi Pico|arduino-pico|<WiFi\.h>", re.IGNORECASE)),
]


def detect_board(ino_raw: str) -> str:
    """Board type of a sketch, from hints in the raw .ino (comments included)."""
    for board, pattern in BOARD_HINTS:
        if pattern.search(ino_raw):
            return board
    return "Mega 2560"


# Any DHT pattern marks a sketch as DHT; the last SENSOR_PATTERNS entry is the generic
# HUMIDITY_PIN name, which soil sensors share.
def detect_sensor(ino_text: str) -> str:
    """Sensor kind of a sketch: 'DHT' or 'soil'."""
    return "DHT" if any(p.search(ino_text) for p in SENSOR_PATTERNS[:-1]) else "soil"


def line_of(text: str, offset: int) -> int:
    return text.count("\n", 0, offset) + 1


def find_sketches(root: str) -> list[str]:
    """Directories holding a .ino file, as paths relative to root."""
    sketches = []
    for dirpath, dirnames, filenames in os.walk(root):
        dirnames[:] = sorted(
            d for d in dirnames if d not in SKIP_DIRS and not d.startswith(".")
        )
        if any(f.endswith(".ino") for f in filenames):
            sketches.append(os.path.relpath(dirpath, root))
    return sorted(sketches)


def read(path: str) -> str:
    with open(path, encoding="utf-8", errors="replace") as fh:
        return strip_comments(fh.read())


def symbol_table(sources: dict[str, str]) -> dict[str, str]:
    table: dict[str, str] = {}
    for text in sources.values():
        for pattern in SYMBOL_PATTERNS:
            for m in pattern.finditer(text):
                table.setdefault(m.group("name"), m.group("value"))
    return table


def resolve(value: str, table: dict[str, str]) -> str:
    """Follow identifiers through the symbol table to a literal pin, or ''."""
    seen: set[str] = set()
    while True:
        literal = normalise(value)
        if literal:
            return literal
        if value in seen or value not in table:
            return ""
        seen.add(value)
        value = table[value]


def pins_in_sketch(sources: dict[str, str]) -> list[tuple[str, str, int, str]]:
    """(pin, relative file, line, how it was found) for every pin declaration."""
    table = symbol_table(sources)
    found = []
    for name, text in sorted(sources.items()):
        for kind, pattern in PIN_PATTERNS:
            for m in pattern.finditer(text):
                groups = m.groupdict()
                if "name" in groups and not PIN_NAME_RE.search(groups["name"]):
                    continue
                pin = resolve(m.group("pin"), table)
                if pin:
                    found.append((pin, name, line_of(text, m.start()), kind))
    return found


def main(argv: list[str]) -> int:
    root = os.path.abspath(
        argv[1]
        if len(argv) > 1
        else os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    )
    if not os.path.isdir(root):
        print(f"error: not a directory: {root}", file=sys.stderr)
        return 2

    checked: list[tuple[str, str, str, int, str]] = []  # sketch, pin, file, line, kind
    boards: dict[str, str] = {}  # sketch -> board type and sensor kind
    skipped: list[str] = []
    missing: list[str] = []
    internal_conflicts: list[tuple[str, list[tuple[str, str, int, str]]]] = []

    for sketch in find_sketches(root):
        sketch_dir = os.path.join(root, sketch)
        sources = {
            f: read(os.path.join(sketch_dir, f))
            for f in sorted(os.listdir(sketch_dir))
            if f.endswith(SIBLING_SUFFIXES)
            and os.path.isfile(os.path.join(sketch_dir, f))
        }
        ino_text = "\n".join(t for f, t in sources.items() if f.endswith(".ino"))
        if not any(p.search(ino_text) for p in SENSOR_PATTERNS):
            skipped.append(sketch)
            continue

        found = pins_in_sketch(sources)
        if not found:
            missing.append(sketch)
            continue
        distinct = sorted({pin for pin, _, _, _ in found})
        if len(distinct) > 1:
            internal_conflicts.append((sketch, found))
            continue
        pin, where, line, kind = found[0]
        checked.append((sketch, pin, where, line, kind))
        ino_raw = "".join(
            open(os.path.join(sketch_dir, f), encoding="utf-8", errors="replace").read()
            for f in sorted(os.listdir(sketch_dir))
            if f.endswith(".ino")
        )
        boards[sketch] = f"{detect_board(ino_raw)} {detect_sensor(ino_text)}"

    print(f"Humidity sensor pin check -- {root}")
    print()
    if checked:
        width = max(len(s) for s, *_ in checked)
        print("Sketches using a humidity sensor:")
        for sketch, pin, where, line, kind in checked:
            print(
                f"  {sketch:<{width}}  {boards[sketch]:<14} pin {pin:<4} "
                f"({where}:{line}, {kind})"
            )
        print()
    if skipped:
        print(f"Skipped (no humidity sensor): {', '.join(skipped)}")
        print()

    failed = False
    # The pin must agree within one board type and sensor kind.
    for board in sorted(set(boards.values())):
        on_board = [(sk, p) for sk, p, *_ in checked if boards[sk] == board]
        board_pins = sorted({p for _, p in on_board})
        if len(board_pins) > 1:
            failed = True
            print(
                f"FAIL: {board} sketches disagree on the humidity sensor pin: "
                f"{', '.join(board_pins)}"
            )
            for pin in board_pins:
                users = [sk for sk, p in on_board if p == pin]
                print(f"  pin {pin}: {', '.join(users)}")
            print()

    for sketch, found in internal_conflicts:
        failed = True
        print(f"FAIL: {sketch} declares more than one humidity sensor pin:")
        for pin, where, line, kind in found:
            print(f"  pin {pin} at {where}:{line} ({kind})")
        print()

    for sketch in missing:
        failed = True
        print(
            f"FAIL: {sketch} uses a humidity sensor but declares no pin "
            f"this script can resolve."
        )
    if missing:
        print()

    if failed:
        print("Humidity sensor pin check failed.")
        return 1

    if not checked:
        print("No sketch uses a humidity sensor -- nothing to compare.")
        return 0

    summary = ", ".join(
        f"{board} pin {sorted({p for sk, p, *_ in checked if boards[sk] == board})[0]}"
        for board in sorted(set(boards.values()))
    )
    print(
        f"OK: all {len(checked)} sketch(es) using a humidity sensor "
        f"agree per board ({summary})."
    )
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
