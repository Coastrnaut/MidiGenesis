"""ledger.py's writer form of a JSON file (MG-837, R6-261): json.dumps(json.loads(text), indent=2) + "\n", with the
input's line ending kept (plan A1). Used by roundtrip.cmake to build the expected bytes for the live ledger, which is
not always in writer form (a hand edit may leave raw non-ASCII text). Run with python -I.
usage: writer_form.py IN OUT"""
import json
import sys

raw = open(sys.argv[1], "rb").read()
text = raw.decode("utf-8")
crlf = b"\n" in raw and raw[raw.index(b"\n") - 1:raw.index(b"\n")] == b"\r"
out = json.dumps(json.loads(text), indent=2) + "\n"
if crlf:
    out = out.replace("\n", "\r\n")
open(sys.argv[2], "wb").write(out.encode("ascii"))
