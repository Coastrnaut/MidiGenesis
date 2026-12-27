# Contract: the tempo line of `generate --prompt TEXT --read-back`

| Tempo word | Line |
|------------|------|
| slow, slowly, laid-back, laid back, largo, adagio | `read-back tempo: 80 BPM (inferred from "slow", the 60-80 BPM range, preset progressive_trance)` |
| fast, quick, uptempo, up-tempo, allegro, presto | `read-back tempo: 130 BPM (inferred from "fast", the 130-160 BPM range, preset lofi_hiphop)` |
| upbeat | `read-back tempo: N BPM (inferred from "upbeat", the 110-130 BPM range, preset P)` |
| mid-tempo, midtempo, medium tempo, moderate, moderato, andante | `read-back tempo: N BPM (inferred from "mid-tempo", default of preset P)` |

- N is the tempo that `generate` writes for the same brief.
- With `--json` the tempo field keeps its five members: `field`, `value`, `source` ("inferred"), `span` (the word) and `preset`.
- This replaces the "low end" and "high end" wording of `specs/3329-mg-3329-full-review-group-draft-02a/contracts/read-back-cli.md`. That file
  stays as the record of its own feature.
