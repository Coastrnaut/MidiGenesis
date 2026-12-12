# mg_ledger writer corpus (MG-837, R6-261)

What this is: the writer corpus and other fixtures of the `mg_ledger` tests.
How to run it: nothing to run here; the ledger tests read them (run with `ctest --preset windows-msvc-release`).

`writer-corpus.json` holds the value shapes the real ledger lacks: non-canonical spacing, floats in fixed and
exponent form, overflow to infinity, NaN/Infinity, negative zero, a 30-digit integer, control characters, raw and
escaped non-ASCII text, an astral character as raw UTF-8 and as a surrogate pair, lone surrogates, quotes and
backslashes, empty and nested containers, and duplicate keys.

`writer-corpus.expected.json` is what the writer of the retired scripts/ledger.py (deleted by MG-870) (`json.dumps(d, indent=2) + "\n"`, LF line ends) makes of
it. It was written once with:

```
python -I -c "import json; t=open('writer-corpus.json',encoding='utf-8').read(); open('writer-corpus.expected.json','wb').write((json.dumps(json.loads(t),indent=2)+'\n').encode('ascii'))"
```

`governance.r6_ledger_cpp_roundtrip` requires `mg_ledger roundtrip` to reproduce it byte for byte. `compact.json` is
the negative input of `governance.r6_ledger_cpp_negative`: it is not in the writer's form, so a round trip must
change it.

`utf8-bom.bin` (MG-838) is the three bytes of the UTF-8 byte order mark (`EF BB BF`); record case 05 prefixes a gate
manifest with it (CMake cannot write those bytes from a string literal).

`gate-manifest-MG-828.json` and `gate-manifest-MG-137.json` (owner 2026-12-05) are byte copies of the recorded gate
manifests `.autonomy/evidence/MG-828/20261204T213846Z/manifest.json` (MG-836's first evidence entry, used by the record,
set and lint cases through `_mg838.cmake`, and by the MG-870 commands cases through `_mg870.cmake`) and `.autonomy/evidence/MG-137/20261130T154128Z/manifest.json` (MG-144's,
used by validate cases 15-17). `.autonomy/evidence/` is local only (not in git), so the cases read these copies.
