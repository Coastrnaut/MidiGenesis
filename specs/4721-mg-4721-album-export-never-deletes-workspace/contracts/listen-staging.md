# Contract: `studio listen packet` staging folder (MG-4721)

- The render staging folder is `<key-dir>/staging-<16 hex>`, claimed exclusively by this run.
- It is removed when the build ends (success) and on every refusal after it was made; nothing else in the key folder is
  removed.
- A pre-existing `<key-dir>/staging` (or any other entry) is never read, written or removed, after a successful build or a
  failed one; a file in it named like a rendered item keeps its bytes.
- Packet files, `key.json`, `provenance.json`, `build.log` contents and all hashes are unchanged for the same inputs.
- New text (owner wording): when no fresh staging name is free after 8 tries, `listen.io` "no free name for the build's
  own staging folder in the key folder; nothing was written" (J4721c). No other new text.
