# Research: Deterministic brief paraphrase templates (MG-713)

## D1 Typology

- Decision: the 25 quasi-paraphrase classes of Bhagat and Hovy 2013 (doi:10.1162/coli_a_00166), written in snake case:
  synonym_substitution, antonym_substitution, converse_substitution, change_of_voice, change_of_person,
  pronoun_coreferent_substitution, repetition_ellipsis, function_word_variation, actor_action_substitution,
  verb_semantic_role_noun_substitution, manipulator_device_substitution, general_specific_substitution,
  metaphor_substitution, part_whole_substitution, verb_noun_conversion, verb_adjective_conversion,
  verb_adverb_conversion, noun_adjective_conversion, verb_preposition_noun_substitution, change_of_tense,
  change_of_aspect, change_of_modality, semantic_implication, approximate_numerical_equivalences, external_knowledge.
- Used (frozen): synonym_substitution, function_word_variation, change_of_voice, verb_noun_conversion. These cannot
  change an explicit target when the rewrite keeps the target value (lead decision D4: strictly meaning-preserving).
- Excluded: the other 21, each with its reason in the README (they can drop, change or blur a target, or need
  inference to recover it). Limitation: the class list is transcribed from the paper; research may verify the names
  against the published table (a rename changes no template).

## D2 Templates (written from the typology and the R6-004 sidecar fields only)

| id | class | field | rewrite |
|---|---|---|---|
| syn_tempo_words | synonym_substitution | tempo | `124 BPM` -> `one hundred twenty-four beats per minute` |
| syn_tempo_unit | synonym_substitution | tempo | `124 BPM` <-> `124 beats per minute`; `tempo 120` -> `120 BPM` |
| fw_tempo_of | function_word_variation | tempo | `124 BPM` -> `a tempo of 124 BPM` |
| syn_metre | synonym_substitution | metre | `4/4` <-> `four-four time`; `common time`, `four beats to the bar` -> `4/4`; 3/4 and 6/8 likewise |
| syn_key_spelling | synonym_substitution | key | `Bb` <-> `B-flat`, `F#` <-> `F-sharp` in a key mention |
| fw_key_of | function_word_variation | key | `in C major` -> `in the key of C major` |
| vn_length | verb_noun_conversion | length | `should last 44 bars` -> `should have a length of 44 bars`; `lasting`, `running`, `run` likewise |
| syn_bar_numerals | synonym_substitution | length, sections | `8 bars`, `4-bar` -> `eight bars`, `four-bar` |
| syn_lex_* | synonym_substitution | none | song -> track, piece -> composition, melody -> tune, gentle -> soft, relaxed -> laid-back, calm -> peaceful, hip-hop -> hip hop |
| fw_filler | function_word_variation | none | prefix `Here is my brief. ` |
| voice_passive | change_of_voice | none | `Write a X.` -> `A X is to be written.`; `Keep it ...` -> `It should be kept ...` |

The three tempo templates are mutually exclusive in one paraphrase (they rewrite the same span). Templates apply in
table order, voice last.

## D3 Selection

- seed = 20261203000 + brief number; per brief, draw k in 1..3, draw k distinct applicable templates, reject a draw
  with two tempo templates, an unchanged text or a duplicate; stop at 10 paraphrases (fail after 2000 draws).

## D4 Audit without a parser

- Canonical mentions: metre forms -> `metre:N/D`; key mentions -> `key:<letter><#|b> <mode>`; integers written as digits
  or English words up to two hundred; genre words; section words. The multisets must be equal between original and
  paraphrase, and every target field the sidecar marks `stated_in_text` must still have a mention with its value.
- Self-tests plant a changed tempo, a dropped metre and a changed key and require each to be reported.

## D5 Python, not C++

- Decision: Python in scripts/experiments/validity.py, as the R6-141 plan prompt prescribes; the owner's 2026-12-05 rule
  allows Python for the experiment and paper-evidence pipeline in that folder. Alternatives: C++ tool (rejected: the
  prompt names the file, and the theory fixtures of MG-725 set the pattern).
