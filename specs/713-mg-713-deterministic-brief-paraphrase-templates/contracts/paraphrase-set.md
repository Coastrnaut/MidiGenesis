# Contract: paraphrase set (MG-713)

## Command line (`python -I scripts/experiments/validity.py paraphrase <action>`)

| action | effect | CTest |
|---|---|---|
| `write` | regenerate tests/r6/metamorphic/briefs/main-NN.json and manifest.json (authoring) | - |
| `check-set [--self-test]` | regenerate in memory; every file equals the committed bytes (LF); manifest hashes and set hash match; prints `paraphrase set: OK` | `governance.r6_paraphrase_set` |
| `check-targets [--self-test]` | every record's targets equal its sidecar; audit clean; 10 distinct per brief; prints `paraphrase targets: OK` | `governance.r6_paraphrase_targets` |
| `check-typology [--self-test]` | one used class per template; README lists every unused class with a reason; prints `paraphrase typology: OK` | `governance.r6_paraphrase_typology` |

Exit 0 on OK, 1 with one `FAIL <problem>` line per problem.

## main-NN.json (`midigenesis.r6.paraphrase_set.v1`)

```json
{
  "schema": "midigenesis.r6.paraphrase_set.v1",
  "brief_id": "main-01",
  "source": "tests/fixtures/r6/main/briefs/main-01.md",
  "source_sha256": "<sha256 of the LF brief file>",
  "sidecar": "tests/fixtures/r6/main/sidecars/main-01.targets.json",
  "seed": 20261203001,
  "original": "<brief text>",
  "paraphrases": [
    {"id": "main-01-p01", "draw": 3, "templates": [{"id": "fw_key_of", "class": "function_word_variation"}],
     "text": "...", "targets": {"...": "the sidecar object, unchanged"}}
  ]
}
```

`draw` is the index of the accepted draw in the brief's stream. Keys sorted, indent 1, LF, trailing newline.

## manifest.json (`midigenesis.r6.paraphrase_manifest.v1`)

`files` {name: sha256 of LF bytes} for the 24 JSON files and README.md, `set_sha256` (sha256 of the sorted
`name sha256` lines), `generator` (`scripts/experiments/validity.py`), `generator_version` 1, `count` 240.
