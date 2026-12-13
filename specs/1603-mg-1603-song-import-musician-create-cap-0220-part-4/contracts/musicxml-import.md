# Contract: MusicXML import

Accepted wherever `midigenesis` takes a song file: `.musicxml`, `.xml`.

| Code | Meaning |
|---|---|
| `musicxml.syntax` | not well-formed, with line |
| `musicxml.encoding` | not UTF-8 |
| `musicxml.doctype`, `musicxml.entity` | own declarations or an unknown entity |
| `musicxml.too_large`, `musicxml.too_deep` | over a limit |
| `musicxml.not_partwise` | another kind of file |
| `musicxml.no_notes` | nothing to import |

`midigenesis score-check FILE` lists what was not taken over.
