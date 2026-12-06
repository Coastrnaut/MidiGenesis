# MG-713 post-merge correction: Bhagat-Hovy class tags (generator version 2)

Date: 2026-12-05. Scoped chore on branch `chore/mg-713-bh-class-tags`; no new MG id (MG-713 was merged at 5d11ef85 and
not yet recorded, so its recording gate covers this correction). FR and SC ids are unchanged.

## Source check

Research compared the templates with Bhagat and Hovy 2013, "What is a paraphrase?", Computational Linguistics
39(3):463-472, doi:10.1162/COLI_a_00166 (ACL Anthology J13-3001), section 2 pp. 464-469 and Table 1 p. 470
(research/paper 13d53346, `redteam-verification.md`, section "MG-713 source check"; source register S1259). The 25
class names and their order in `BH_CLASSES` and the README match the paper. Four template tags did not fit the
paper's definitions:

| Template | Version 1 tag | Version 2 tag | Reason |
|---|---|---|---|
| `fw_filler` | function_word_variation | `filler_insertion` (untyped scope form) | class 8 changes only function words; "Here is my brief." adds a sentence |
| `fw_tempo_of` | function_word_variation | synonym_substitution | adds the content noun "tempo" |
| `fw_key_of` | function_word_variation | synonym_substitution | adds the content noun "key" |
| `vn_length` | verb_noun_conversion | synonym_substitution | "length" is not a nominalisation of "last" or "run" |

`voice_passive` keeps `change_of_voice`; the README notes that "It should be kept" also adds a modal (class 22,
`change_of_modality`, excluded) while the requirement and targets still hold.

Effects: `USED_CLASSES` is now synonym_substitution and change_of_voice; `function_word_variation` and
`verb_noun_conversion` move to the README's excluded list with reasons; `UNTYPED_SCOPE_FORMS` gains `filler_insertion`
(beside `clause_and_constraint_reorder`), and the typology check accepts one used class or one untyped scope form per
template. FR-005 reads "one class from the frozen used-class list"; `fw_filler` now carries an untyped scope form
instead, which FR-006 already provides for (scope forms without a typology class are listed in the README). The
contract example in `contracts/paraphrase-set.md` and the table in `research.md` show the version 1 tags and are kept
as the historical record.

Paraphrase texts, draws, seeds and targets are unchanged (only the `class` fields and `generator_version` changed in
the 24 files). Template ids keep their version 1 prefixes.

## Hashes

| | Version 1 (merge 5d11ef85) | Version 2 |
|---|---|---|
| manifest `set_sha256` | 8d816496a69587e7639c091613837f240c9d8d87219045110d3fb515c72951e7 | 77c8ba408cd90073381a9e373717085da03aec13fedd78ef608acdc396d0c788 |
| `manifest.json` sha256 (LF) | d974cd51e0535d50e19448dcc585b652420ce2824bb1e1141d64ea6cdb248533 | cfb22572a5441b6baf335cd631409aa00449870017e458e0fe3c790904e71cf9 |

The version 2 `manifest.json` keeps every version 1 hash under `previous_versions` with the reason, since the pins
manifest classes it `determinism` (a pinned value never changes in place); the generator carries that block forward
from the committed manifest. Regenerated with `python -I scripts/experiments/validity.py paraphrase write`; `tests/fixtures/pins-manifest.json`
regenerated with `cmake -DCLASS=pins -P cmake/goldens_update.cmake`.
