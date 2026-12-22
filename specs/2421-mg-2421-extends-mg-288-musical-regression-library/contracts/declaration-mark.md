# Contract: declaration mark (song marks, MG-2421)

```text
mg:declare tensions 2,9
mg:declare swing 0.666667
mg:declare style electronic
```

- Written only when the export asks for song marks and the song has the declaration.
- First track (conductor), tick 0, before end of track; after the chord marks of the same track.
- Import: recognised as a song mark (not an unsupported meta), applied to metadata; invalid ones warn
  `import.declaration_text_ignored` and are left out.
