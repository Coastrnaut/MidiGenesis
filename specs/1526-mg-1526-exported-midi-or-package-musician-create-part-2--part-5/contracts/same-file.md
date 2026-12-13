# Contract: same file

For a song with a title, whose tracks all hold a note or a controller, and of which the export moved no note start:

```text
export(song) = export(import(export(song)))
```

For every song the equality holds from the first import on.
