# Data model: MG-3674

## DirectiveType (catalogue)

| Field | Meaning |
|---|---|
| id | Stable id, `<family>.<name>`, e.g. `header.swing`, `pat.bend`, `section.use.fade`, `take.empty` |
| family | header, pattern, section or take |
| funk, industrial | Whether the catalogue lists the type for that dialect |
| min_version, max_version | The chart versions (1..3) for which it is listed |

## Manifest `mg.nollm.fixtures/1`

```text
schema, generator {id "mg.nollm.gen", version 1, sha256}, seed (decimal string), count,
catalogue [ {id, family, funk, industrial, min_version, max_version} ],
charts [ {fixture "F0001", chart_seed (decimal string), file "F0001.chart", sha256, bytes, dialect, version,
          directives [ {n, id, family, line, in_place} ],
          edits [ {n, class repitch|add|remove|replace|empty, section, lane, params{...}} ] } ]
```

Seeds are decimal strings, so 64-bit values survive JSON readers.

## Run `mg.nollm.run/1`

```text
schema, outcomes_sha256, manifest_sha256, generator_sha256, engine, note_index_rule "((k-1) mod n)+1",
rows [ {fixture, chart_sha256,
        check  <checkJson verbatim> | "no product report",
        build  {code, message} | {smf_sha256, smf_bytes, file "midi/F0001.mid"} | "no product report",
        edits  [ {n, class,
                  extract {code, message} | {notes, locked_notes} | "no product report",
                  write   {code, message} | {chart_sha256, file "edits/F0001-e1.chart", note_count} | "no product report"} ] } ]
```

## Forbidden keys

The manifest and run records must never contain these keys at any depth:

`expected`, `expect`, `expectation`, `verdict`, `pass`, `fail`, `outcome`, `should`, `correct`, `grade`, `score`.
