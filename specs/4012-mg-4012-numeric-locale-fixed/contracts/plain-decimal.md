# Contract: plain decimals and the number format

1. `readPlainDecimal(text, out)` returns true and sets `out` only for a plain decimal read to its last character, under every
   locale; otherwise false and `out` unchanged.
2. Money, cap and limit options listed in plan Design §3 use (1) and keep their existing messages; a refused value pins and
   sends nothing.
3. `useCNumberFormat()` sets only LC_NUMERIC to "C"; it is called on the line after each application object in the six files.
4. `factory plan --cap-usd-eq 10 --cell-worst-usd-eq 1.90` pins 10 and 1.9 under a comma locale (AC-6).
5. Windows output is byte for byte unchanged; no new text.
