#!/usr/bin/env python3
"""Bettet web/index.html als C++-String in source/webui.h ein.

Aufruf (im Repo-Root):  python3 tools/embed_web.py
Die erzeugte Datei source/webui.h wird mit eingecheckt, damit der Switch-Build
kein Python braucht. Nach jeder Änderung an web/index.html neu ausführen.
"""
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
SRC = ROOT / "web" / "index.html"
DST = ROOT / "source" / "webui.h"
DELIM = "PNXHTML"


def main() -> int:
    html = SRC.read_text(encoding="utf-8")
    if f"){DELIM}\"" in html:
        print(f"Fehler: Trennzeichen {DELIM} kommt im HTML vor", file=sys.stderr)
        return 1

    size = len(html.encode("utf-8"))
    out = (
        "// GENERIERT von tools/embed_web.py aus web/index.html. Nicht von Hand ändern.\n"
        "#pragma once\n"
        "#include <cstddef>\n\n"
        f"static const char kIndexHtml[] = R\"{DELIM}({html}){DELIM}\";\n"
        f"static const size_t kIndexHtmlSize = {size};\n"
        "static_assert(sizeof(kIndexHtml) - 1 == kIndexHtmlSize, \"HTML-Größe stimmt nicht\");\n"
    )
    DST.write_text(out, encoding="utf-8")
    print(f"{DST.relative_to(ROOT)} geschrieben ({size} Bytes HTML)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
