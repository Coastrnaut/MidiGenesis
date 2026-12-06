# Implementation Plan: Deterministic brief paraphrase templates

**Branch**: `feat/mg-669-originality-screen` (group branch) | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/713-mg-713-deterministic-brief-paraphrase-templates/spec.md`

## Summary

Add a `paraphrase` area to `scripts/experiments/validity.py` (standard library, `python -I`): a table of rewrite
templates, each tagged with exactly one Bhagat-Hovy 2013 quasi-paraphrase class from a frozen used-class list, applied
1 to 3 at a time by a seeded draw (RandomStream, 20261203 family) to the 24 R6-004 briefs until each has 10 distinct
paraphrases. Each paraphrase record keeps the brief's sidecar targets and lists its templates. An audit that does not
use any parser compares canonical mentions (numbers, metres, keys, genre and section words) between original and
paraphrase. Files under `tests/r6/metamorphic/briefs/` (24 JSON files, README, manifest). Three governance CTests.

## Technical Context

**Language/Version**: Python 3 standard library (`python -I`), in the experiment pipeline folder (owner rule 2026-12-05)
**Primary Dependencies**: `scripts/experiments/stats.py` RandomStream (xoshiro256**, same draws as mg::RandomStream)
**Storage**: committed JSON and Markdown under tests/r6/metamorphic/briefs/
**Testing**: CTest `governance.r6_paraphrase_set`, `governance.r6_paraphrase_targets`, `governance.r6_paraphrase_typology`
**Target Platform**: any (Windows CI); LF bytes, sorted keys
**Project Type**: experiment fixture generator plus checks
**Performance Goals**: each check under 10 s
**Constraints**: offline, no model, no parser source read (src/ai/ excluded), deterministic bytes
**Scale/Scope**: 24 briefs x 10 = 240 paraphrases

## Constitution Check

- Qt-free core untouched: no src/ change; only a CMake test registration. PASS
- Python only in scripts/experiments, `python -I`, added to an existing file. PASS
- Offline, 0 USD, no model; mocks not involved. PASS
- No copied music or text: inputs are the project's own R6-004 briefs. PASS
- Research independence: templates written from the typology and sidecar fields only; no parser source read. PASS

## Project Structure

```text
specs/713-mg-713-deterministic-brief-paraphrase-templates/  plan, research, data-model, quickstart, contracts/, checklists/
scripts/experiments/validity.py          # + paraphrase area (generate, write, check set|targets|typology)
tests/governance/CMakeLists.txt          # + the three CTests
tests/r6/metamorphic/briefs/README.md    # used classes, every excluded class with its reason, template list
tests/r6/metamorphic/briefs/main-NN.json # 10 paraphrase records per brief
tests/r6/metamorphic/briefs/manifest.json
```

**Structure Decision**: one new section in validity.py (as MG-725 did for theory fixtures); no new Python file.

## Known issues / decisions

- "Clause and constraint reorder" from the R6-141 scope has no class in the Bhagat-Hovy list, so it is not used and is
  listed in the README under scope forms without a typology class (every template must carry a typology tag; lead
  decision, reversible). Numeral spelling is tagged synonym substitution (a numeral and its spelled form denote the same
  number); filler insertion is tagged function word variation, as the scope pairs them.
- Measured (generator version 1): 240 paraphrases; template uses fw_filler 87, syn_metre 65, syn_tempo_unit 53,
  syn_bar_numerals 52, fw_key_of 47, fw_tempo_of 47, syn_tempo_words 45, voice_passive 19, syn_lex_melody 17,
  syn_key_spelling 13, vn_length 13, syn_lex_hip_hop 11, syn_lex_piece 6, syn_lex_gentle 4, syn_lex_relaxed 3,
  syn_lex_calm 2, syn_lex_song 1. All four used classes occur. The class list is transcribed from the paper; research
  may verify the names against the published table (a rename changes no template).
- Lexicon fix during implement: relaxed -> laid-back instead of easygoing (kept the article "a" grammatical).
