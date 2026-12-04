# mg_ledger writer corpus (MG-837, R6-261)

`writer-corpus.json` holds the value shapes the real ledger lacks: non-canonical spacing, floats in fixed and
exponent form, overflow to infinity, NaN/Infinity, negative zero, a 30-digit integer, control characters, raw and
escaped non-ASCII text, an astral character as raw UTF-8 and as a surrogate pair, lone surrogates, quotes and
backslashes, empty and nested containers, and duplicate keys.

`writer-corpus.expected.json` is what ledger.py's writer (`json.dumps(d, indent=2) + "\n"`, LF line ends) makes of
it. It was written once with:

```
python -I -c "import json; t=open('writer-corpus.json',encoding='utf-8').read(); open('writer-corpus.expected.json','wb').write((json.dumps(json.loads(t),indent=2)+'\n').encode('ascii'))"
```

`governance.r6_ledger_cpp_roundtrip` requires `mg_ledger roundtrip` to reproduce it byte for byte. `compact.json` is
the negative input of `governance.r6_ledger_cpp_negative`: it is not in the writer's form, so a round trip must
change it.

`utf8-bom.bin` (MG-838) is the three bytes of the UTF-8 byte order mark (EF BB BF); record case 05 prefixes a gate
manifest with it (CMake cannot write those bytes from a string literal).
