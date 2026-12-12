# Contract: mg_oracle_smf new modes (MG-1037)

Existing modes (`EXPORT_DIR`, `--dump`, `--self-test`, `--flip-byte`) are unchanged byte for byte.

## --check FILE.mid
- Read: `ok: format F, division D, tracks N, chunk lengths L1 L2 ...` exit 0.
- Refused: `refused: <reason> at offset <N> (track <T>, status <S>)` exit 1; `<S>` is `0xHH` or `none`; `<T>` is -1
  for the header.

## --tuples FILE.mid
Canonical JSON, exit 0 when the file reads (flags do not change the exit code), 1 when refused (prints the `refused:`
line of `--check`). Layout (one entry per line):
```
{
 "ppq": 480,
 "tempo": [[0, 500000]],
 "meter": [[0, 4, 4]],
 "tuples": [
  {"track": "Piano", "index": 1, "program": 0, "pitch": 60, "onset": 0, "duration": 960, "velocity": 100}
 ],
 "flags": [
  {"flag": "unclosed_note", "track": 1, "tick": 0, "key": 60}
 ]
}
```
Empty arrays print as `[]`. `program` is a number or the string `"none"`. Strings escape `"` and `\` and bytes below
0x20 as `\u00XX`.

## --hex2mid IN.hex OUT.mid
Reads hex byte pairs; `#` starts a comment to end of line; whitespace and `|` separate. Writes the bytes. Exit 1 on
an odd digit count or a non-hex character, naming the line.

## --mutate FILE.mid SEED COUNT
COUNT copies, each with one byte XORed (LCG picks position and a non-zero mask). Prints
`mutate <file>: <COUNT> inputs, <R> read, <F> refused, <B> bad offsets` and exits 0 only when B = 0.

## --region FILE.mid START END
One line per tuple `<pitch> onset <onset>: in|out` by the half-open rule on the onset, then
`region [START, END): <n> in, <m> out`.

## --spans FILE.mid
Strict pairing (the unchanged `noteSpans`): one line per note `track T: on O off F key K vel V`, or
`refused: <reason>` (exit 1) for an open or unmatched note.

Refusal offsets lie in [0, file size]; the file size itself is used for faults found at the end (track count).
