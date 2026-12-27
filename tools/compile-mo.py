#!/usr/bin/env python3
"""Compile a gettext .po file into a GNU .mo catalog.

This small, dependency-free compiler lets the project build translation
catalogs without requiring the gettext tools (msgfmt) to be installed.
Supported PO features: comments, msgid/msgstr singular entries with
multi-line and adjacent quoted strings, and standard C escapes.
"""
import struct
import sys


def parse_quoted(text):
    text = text.strip()
    if not text.startswith('"') or not text.endswith('"'):
        raise ValueError("expected quoted string: %r" % text)
    body = text[1:-1]
    out = []
    i = 0
    while i < len(body):
        ch = body[i]
        if ch != "\\":
            out.append(ch)
            i += 1
            continue
        i += 1
        if i >= len(body):
            raise ValueError("dangling escape")
        esc = body[i]
        i += 1
        mapping = {
            "n": "\n", "t": "\t", "r": "\r", '"': '"', "\\": "\\",
            "a": "\a", "b": "\b", "f": "\f", "v": "\v",
        }
        if esc in mapping:
            out.append(mapping[esc])
        elif esc in "01234567":
            digits = esc
            for _ in range(2):
                if i < len(body) and body[i] in "01234567":
                    digits += body[i]
                    i += 1
                else:
                    break
            out.append(chr(int(digits, 8)))
        elif esc == "x":
            digits = ""
            while i < len(body) and body[i] in "0123456789abcdefABCDEF":
                digits += body[i]
                i += 1
            if not digits:
                raise ValueError("bad hex escape")
            out.append(chr(int(digits, 16)))
        else:
            out.append(esc)
    return "".join(out)


def parse_po(text):
    entries = []
    block = []

    def flush():
        nonlocal block
        if not block:
            return
        msgid = None
        msgstr = None
        mode = None
        for line in block:
            line = line.strip()
            if not line or line.startswith("#"):
                continue
            if line.startswith("msgid "):
                if msgid is not None:
                    break
                msgid = parse_quoted(line[6:])
                mode = "id"
            elif line.startswith("msgstr "):
                msgstr = parse_quoted(line[7:])
                mode = "str"
            elif line.startswith('"'):
                if mode == "id":
                    msgid += parse_quoted(line)
                elif mode == "str":
                    msgstr += parse_quoted(line)
            elif line.startswith(("msgctxt ", "msgid_plural ", "msgstr[")):
                # Plural/context entries are not used by this project.
                mode = "skip"
        if msgid and msgstr:
            entries.append((msgid, msgstr))
        block = []

    for raw in text.splitlines():
        if raw.strip() == "":
            flush()
        else:
            block.append(raw)
    flush()
    return entries


def compile_mo(entries, path):
    # GNU .mo catalogs require msgids sorted bytewise.
    entries = sorted(entries, key=lambda item: item[0].encode("utf-8"))
    # Drop duplicates, keeping the last definition.
    dedup = {}
    for msgid, msgstr in entries:
        dedup[msgid] = msgstr
    entries = sorted(dedup.items(), key=lambda item: item[0].encode("utf-8"))

    n = len(entries)
    orig_table_off = 28
    trans_table_off = orig_table_off + 8 * n
    data_off = trans_table_off + 8 * n

    orig_table = bytearray()
    trans_table = bytearray()
    payload = bytearray()

    for msgid, msgstr in entries:
        id_bytes = msgid.encode("utf-8") + b"\0"
        str_bytes = msgstr.encode("utf-8") + b"\0"
        id_off = data_off + len(payload)
        payload += id_bytes
        str_off = data_off + len(payload)
        payload += str_bytes
        orig_table += struct.pack("<II", len(id_bytes) - 1, id_off)
        trans_table += struct.pack("<II", len(str_bytes) - 1, str_off)

    header = struct.pack(
        "<7I", 0x950412DE, 0, n, orig_table_off, trans_table_off,
        0, 0)
    with open(path, "wb") as fh:
        fh.write(header)
        fh.write(orig_table)
        fh.write(trans_table)
        fh.write(payload)


def main():
    if len(sys.argv) != 3:
        sys.stderr.write("usage: compile-mo.py INPUT.po OUTPUT.mo\n")
        return 2
    with open(sys.argv[1], "r", encoding="utf-8") as fh:
        entries = parse_po(fh.read())
    compile_mo(entries, sys.argv[2])
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
