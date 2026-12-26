# Data model: file entries of a lineage record

| Field | `<folder>/result.json` | any other file |
|---|---|---|
| entry name | `r6:result/<folder>` | `r6:result/<path>` |
| `prov:type` | `r6:Result` | `r6:Result` |
| `r6:path` | the path in the run folder | the same |
| `r6:sha256` | hash of `content/<path>` in the bundle | the same |

Relations of each file: the render used it; the table derives from it; the run made it; it derives from the run's entry. The run's manifest, entry, fixtures, seeds and programs appear once for each run.
