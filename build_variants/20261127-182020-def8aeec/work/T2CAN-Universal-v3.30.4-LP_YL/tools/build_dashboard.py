#!/usr/bin/env python3
from pathlib import Path
import gzip
import re

try:
    import zopfli.gzip as zopfli_gzip
except ImportError:
    zopfli_gzip = None

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "dashboard_source.html"
HEADER = ROOT / "index_html.h"
MAX_EMBEDDED_GZIP_BYTES = 100_000

def minify_css(css: str) -> str:
    out = []
    i = 0
    quote = None
    while i < len(css):
        c = css[i]
        if quote is not None:
            out.append(c)
            if c == "\\" and i + 1 < len(css):
                i += 1
                out.append(css[i])
            elif c == quote:
                quote = None
            i += 1
            continue
        if c in ("'", '"'):
            quote = c
            out.append(c)
            i += 1
            continue
        if c == "/" and i + 1 < len(css) and css[i + 1] == "*":
            end = css.find("*/", i + 2)
            i = len(css) if end < 0 else end + 2
            continue
        if c.isspace():
            if out and out[-1] not in " {}:;,":
                out.append(" ")
            i += 1
            while i < len(css) and css[i].isspace():
                i += 1
            continue
        if c in "{}:;,":
            if out and out[-1] == " ":
                out.pop()
            out.append(c)
            i += 1
            while i < len(css) and css[i].isspace():
                i += 1
            continue
        out.append(c)
        i += 1
    return "".join(out).strip()


def minify_dashboard(html: str) -> str:
    parts = []
    last = 0
    for m in re.finditer(r"<style([^>]*)>(.*?)</style>", html, re.S | re.I):
        parts.append(html[last:m.start()])
        parts.append("<style" + m.group(1) + ">" + minify_css(m.group(2)) + "</style>")
        last = m.end()
    parts.append(html[last:])
    html = "".join(parts)

    lines = []
    for line in html.splitlines():
        stripped = line.strip()
        if not stripped:
            continue
        if stripped.startswith("<!--") and stripped.endswith("-->"):
            continue
        # Standalone JavaScript comments are useful in the editable source but
        # do not belong in the flash-resident dashboard payload.
        if stripped.startswith("//"):
            continue
        lines.append(stripped)
    embedded = "\n".join(lines) + "\n"
    # Whitespace between adjacent HTML tags has no rendered meaning and costs
    # precious firmware bytes. Keep JavaScript line boundaries intact.
    embedded = re.sub(r">\n<", "><", embedded)

    # HTML permits quotes to be omitted when an attribute value contains only
    # this conservative safe character set. Skip script/style bodies so source
    # code is never rewritten as if it were markup.
    blocks = re.split(
        r"(<(?:script|style)\b[^>]*>.*?</(?:script|style)>)",
        embedded, flags=re.S | re.I)
    for i in range(0, len(blocks), 2):
        blocks[i] = re.sub(
            r' ([A-Za-z_:][-A-Za-z0-9_:.]*)="([A-Za-z0-9_./:#-]+)"(?!\s*/>)',
            r' \1=\2', blocks[i])
    return "".join(blocks)


def render_header(payload: bytes, raw_len: int, minified_len: int, source_name: str,
                  symbol: str, include_locales: bool) -> str:
    rows = []
    for i in range(0, len(payload), 16):
        rows.append("  " + ", ".join(f"0x{b:02X}" for b in payload[i:i+16]) + ",")
    return (
        "#pragma once\n#include <Arduino.h>\n\n"
        f"// Generated from {source_name}. Do not edit this byte array directly.\n"
        f"// Raw HTML: {raw_len} bytes | embedded minified HTML: {minified_len} bytes | gzip: {len(payload)} bytes\n"
        f"static const uint8_t {symbol}[] PROGMEM = {{\n"
        + "\n".join(rows)
        + "\n};\n"
        + f"static const size_t {symbol}_LEN = {len(payload)};\n"
        + ('\n#include "index_html_zh.h"\n#include "index_html_tw.h"\n' if include_locales else "")
    )


def build_dashboard(source_path: Path, header: Path, symbol: str = "INDEX_HTML_GZ",
                    include_locales: bool = False) -> None:
    source = source_path.read_text(encoding="utf-8")
    embedded = minify_dashboard(source)
    embedded_bytes = embedded.encode("utf-8")
    # Zopfli produces a fully standard deterministic gzip stream but usually
    # saves several KiB versus zlib -9 on this large static dashboard. Keep a
    # stdlib fallback so the source package remains rebuildable everywhere.
    payload = (zopfli_gzip.compress(embedded_bytes) if zopfli_gzip is not None
               else gzip.compress(embedded_bytes, compresslevel=9, mtime=0))
    compressor = "zopfli" if zopfli_gzip is not None else "zlib-9"
    if len(payload) >= MAX_EMBEDDED_GZIP_BYTES:
        raise SystemExit(
            f"{source_path.name} gzip={len(payload)} must stay below {MAX_EMBEDDED_GZIP_BYTES} bytes "
            f"with {compressor}; install tools/requirements-dashboard.txt"
        )
    raw_length = len(source.encode("utf-8"))
    header.write_text(render_header(payload, raw_length, len(embedded_bytes),
                                    source_path.name, symbol, include_locales), encoding="utf-8")
    print(f"{source_path.name}: source={raw_length} minified={len(embedded_bytes)} "
          f"gzip={len(payload)} compressor={compressor}")


def main() -> None:
    build_dashboard(ROOT / "zh-CN/dashboard_source.zh-CN.html", ROOT / "index_html_zh.h",
                    "INDEX_HTML_ZH_GZ")
    build_dashboard(ROOT / "zh-TW/dashboard_source.zh-TW.html", ROOT / "index_html_tw.h",
                    "INDEX_HTML_TW_GZ")
    build_dashboard(SOURCE, HEADER, include_locales=True)


if __name__ == "__main__":
    main()
