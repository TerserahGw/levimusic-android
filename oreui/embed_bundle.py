#!/usr/bin/env python3
"""Embed the audited Ore UI JavaScript as a C++ string literal."""
from pathlib import Path
import sys


def main() -> None:
    source = Path(sys.argv[1]).read_text(encoding="utf-8")
    target = Path(sys.argv[2])
    target.parent.mkdir(parents=True, exist_ok=True)
    delimiter = "LM_OREUI_BUNDLE"
    if f"){delimiter}\"" in source:
        raise SystemExit("raw-string delimiter occurs in JavaScript")
    target.write_text(
        "#pragma once\n"
        "inline constexpr const char lmOreUIBundle[] = R\""
        + delimiter
        + "("
        + source
        + ")"
        + delimiter
        + "\";\n",
        encoding="utf-8",
    )


if __name__ == "__main__":
    main()
