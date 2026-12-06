# Deterministic brief paraphrases (MG-713, R6-141)

Ten paraphrases of each of the 24 frozen R6-004 briefs (`tests/fixtures/r6/main/briefs`, targets in
`tests/fixtures/r6/main/sidecars`), 240 in all, made by rewrite templates without any model. Each paraphrase applies 1
to 3 templates drawn by seed (seed family 20261203: seed = 20261203000 + brief number) and keeps its brief's sidecar
targets, so the relation "same explicit targets" holds by construction. English only; numbers in words up to two
hundred. Offline, 0 USD.

The templates were written from the typology below and the sidecar fields only, before any parser was read: no file
under `src/ai/` or any other parser source was opened for this set. Its sha256 manifest is committed here before R6-142
(MG-716), the first feature that runs the parser; E42 freezes that hash.

## Typology

Classes come from the quasi-paraphrase typology of Bhagat and Hovy 2013, "What Is a Paraphrase?", Computational
Linguistics 39(3), doi:10.1162/coli_a_00166 (25 classes, written here in snake case). Only classes that are strictly
meaning-preserving for explicit targets are used (lead decision D4). Every template carries exactly one used class,
or one scope form the typology has no class for (below). Class names, order and definitions were checked against the
paper (section 2 pp. 464-469; Table 1 p. 470); see the change log for the generator version 2 retagging.

### Used classes

- `synonym_substitution` (used): a word or form replaced by one with the same meaning; here also a numeral and its
  spelled form, a metre or key written another way, and a value restated with its content noun ("a tempo of 124
  BPM", "in the key of C major", "a length of 40 bars").
- `change_of_voice` (used): active imperative to passive. `voice_passive` also writes "Keep it ..." as "It should be
  kept ...", which adds the modal "should" (`change_of_modality`, excluded below); the requirement and every target
  still hold, so the template keeps its one class.

Template uses over the 240 paraphrases (generator version 2): `synonym_substitution` 379, `filler_insertion` 87,
`change_of_voice` 19 (485 uses; a paraphrase applies 1 to 3 templates).

### Excluded classes

- `antonym_substitution`: negated antonyms can flip a stated quality and need inference to recover it.
- `converse_substitution`: swaps the roles of two participants; briefs state parts and targets, a swap can move a
  constraint from one part to another.
- `change_of_person`: rewrites who speaks; can turn a requirement into a description and blur whether it is a target.
- `pronoun_coreferent_substitution`: replaces a stated value by a reference to it; recovering the target needs
  resolution.
- `repetition_ellipsis`: drops repeated material; can drop a target (for example a repeated section length).
- `function_word_variation`: changes only function words; no template does only that (the version 1 tags on
  `fw_filler`, `fw_tempo_of` and `fw_key_of` were wrong: they add a sentence or a content noun).
- `actor_action_substitution`: replaces an action by its actor; changes what is asked for.
- `verb_semantic_role_noun_substitution`: rephrases through a role noun; can blur which part a constraint applies to.
- `manipulator_device_substitution`: names the instrument instead of the player or the reverse; can change the
  arrangement target.
- `general_specific_substitution`: a more general or more specific term changes the target (genre, mode, section).
- `metaphor_substitution`: figurative wording needs inference to recover the target.
- `part_whole_substitution`: a part for the whole changes the scope of a constraint (a section for the song).
- `verb_noun_conversion`: no template turns a brief verb into its own nominalisation ("length" is not a nominalisation
  of "last" or "run"; the version 1 tag on `vn_length` was wrong).
- `verb_adjective_conversion`: no meaning-preserving form found for the brief vocabulary without changing a
  qualifier; excluded rather than written ad hoc.
- `verb_adverb_conversion`: same reason as verb_adjective_conversion.
- `noun_adjective_conversion`: same reason; "40 bars long" to "a length of 40 bars" is covered by verb/noun forms.
- `verb_preposition_noun_substitution`: can change how a constraint attaches (for example "over 8 bars").
- `change_of_tense`: a past or future brief can read as a description, not a request.
- `change_of_aspect`: progressive or perfective forms can blur whether a length or order is required.
- `change_of_modality`: "could", "might" weaken a requirement into an option.
- `semantic_implication`: an implied target needs inference (for example a genre implying a tempo).
- `approximate_numerical_equivalences`: "about 120", "two minutes" for bars blur or change a number (unit conversion
  such as bars versus minutes is excluded here).
- `external_knowledge`: needs knowledge to recover the target (for example "waltz time" for 3/4).

### Scope forms without a typology class

- `clause_and_constraint_reorder`: named in the R6-141 scope, but the typology has no class for it; not used so that
  every template carries a typology class (lead decision, reversible).
- `filler_insertion`: used by `fw_filler` (prefix "Here is my brief."). Named in the R6-141 scope, but an added
  sentence is not a typology class (function word variation changes only function words); it adds no target.

## Templates

Application order is the table order; at most one tempo template per paraphrase. Template ids keep their version 1
prefixes (`fw_`, `vn_`) so paraphrase records stay comparable; the class column is authoritative.

| Template | Class | Target touched | Rewrite |
|---|---|---|---|
| `fw_filler` | filler_insertion (untyped) | none | prefix "Here is my brief." |
| `syn_lex_song` | synonym_substitution | none | song -> track |
| `syn_lex_piece` | synonym_substitution | none | piece -> composition |
| `syn_lex_melody` | synonym_substitution | none | melody -> tune |
| `syn_lex_gentle` | synonym_substitution | none | gentle -> soft |
| `syn_lex_relaxed` | synonym_substitution | none | relaxed -> laid-back |
| `syn_lex_calm` | synonym_substitution | none | calm -> peaceful |
| `syn_lex_hip_hop` | synonym_substitution | none | hip-hop -> hip hop |
| `syn_tempo_words` | synonym_substitution | tempo | 124 BPM -> one hundred twenty-four beats per minute |
| `syn_tempo_unit` | synonym_substitution | tempo | 124 BPM <-> 124 beats per minute; tempo 120 -> 120 BPM |
| `fw_tempo_of` | synonym_substitution | tempo | 124 BPM -> a tempo of 124 BPM |
| `syn_metre` | synonym_substitution | metre | 4/4 <-> four-four time; common time, four beats to the bar -> 4/4 (3/4, 6/8 likewise) |
| `fw_key_of` | synonym_substitution | key | in C major -> in the key of C major |
| `syn_key_spelling` | synonym_substitution | key | Bb <-> B-flat, F# <-> F-sharp in a key mention |
| `vn_length` | synonym_substitution | length | should last / run N bars, lasting / running N bars -> (with / should have) a length of N bars |
| `syn_bar_numerals` | synonym_substitution | length, sections | 8 bars, 4-bar -> eight bars, four-bar |
| `voice_passive` | change_of_voice | none | Write / Compose / Make a X. -> A X is to be written / composed / made.; Keep it ... -> It should be kept ... |

Wording that is approximate or needs knowledge ("around 170", "waltz time", "triple meter") is never rewritten.

## Files and checks

- `main-NN.json` (`midigenesis.r6.paraphrase_set.v1`): the original text, its hash, the seed and 10 records (id, draw,
  templates with classes, text, targets equal to the sidecar). `manifest.json`: sha256 of every file and this README,
  and the set hash.
- `governance.r6_paraphrase_set`: regenerates the set; every file and hash must match byte for byte (LF).
- `governance.r6_paraphrase_targets`: targets equal the sidecar; the audit (numbers, metres, keys, genre and section
  words, stated tempo) shows no dropped, added or changed constraint; 10 distinct per brief.
- `governance.r6_paraphrase_typology`: one used class (or one untyped scope form) per template; every excluded class
  and scope form listed here with a reason.

Each check runs planted-defect self-tests first. Regenerate only after an intended template change (bump the
generator version):

```text
python -I scripts/experiments/validity.py paraphrase write
```

## Change log

- Generator version 2 (2026-12-05, post-merge correction of MG-713): research checked the templates against Bhagat and
  Hovy 2013 (section 2 pp. 464-469; Table 1 p. 470; research/paper 13d53346, `redteam-verification.md`, section
  "MG-713 source check"). The 25 class names and their order were right; four tags were not: `fw_filler` moved from
  `function_word_variation` to the untyped scope form `filler_insertion`; `fw_tempo_of` and `fw_key_of` (add the
  content nouns "tempo"/"key") and `vn_length` ("length" is not a nominalisation of "last"/"run") retagged
  `synonym_substitution`; `voice_passive` gained the modality note above. `function_word_variation` and
  `verb_noun_conversion` are now excluded. Paraphrase texts, draws, seeds and targets are unchanged; only the class
  fields, the generator version and the hashes changed. Version 1 hashes: `set_sha256`
  8d816496a69587e7639c091613837f240c9d8d87219045110d3fb515c72951e7, `manifest.json` sha256
  d974cd51e0535d50e19448dcc585b652420ce2824bb1e1141d64ea6cdb248533. Version 2 hashes: see `manifest.json` and
  `specs/713-mg-713-deterministic-brief-paraphrase-templates/post-merge-correction.md`.
