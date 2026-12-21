# Contract: issue text with positions

Line = the MG-1144 line (`<code> <path>: <message>`, sorted by code, path and message, first 20) followed by:

```text
 (counted from 0: <entry> <i>[, section <s>][; track <name>][; counted from 1: bar <b>[, beat <n>]])
```

`<entry>` is `added note`, `removed note`, `changed note` or `finding`. An issue without an entry in the draft has nothing
appended. A draft that is not JSON gives `ingest.json: the draft is not valid JSON`.

As sent, after the privacy layer (path withheld, private track name replaced by its alias):

```text
ingest.range [path] pitch must be 0..127 (counted from 0: added note 13, section 2; track Track 1; counted from 1: bar 17, beat 1)
```

Same bytes in the P+ feedback turn and in the `issues` of `window_check_draft`. The repair turn stays codes-only.

Hash: SHA-256 of the lines of a fixed set of issues and a fixed draft, joined by newlines; frozen in the tests from the built
program's output. `--issue-text-sha256` compares with it; another value exits 7 before anything is written.
`window_check_draft` behaviour version: 3.
