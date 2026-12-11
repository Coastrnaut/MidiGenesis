# dr-s10: missing and partly-done ideas by theme

Slice dr-s10, pin f91f77541. Sources: the RP-176 re-read audits C16 to C20 and the RP-179 wave-1 reviews (agents, ethics, hci, mir).

## Rhythm, groove and expression (generate)
- R-IDEA-41000 (partly done): swing ratio and downbeat delay depend on tempo. Today swing is a fixed template amount per genre, and R8 F18 (MG-1063) is the nearest open item.
- R-IDEA-41002 (partly done): per-role velocity and per-position microtiming controls. Today there is only one global humanize amount.
- R-IDEA-41001 (partly done): cross-part metrics shown next to a shuffled-pairing baseline. The groove metrics exist but have no chance baseline.

## Form, recurrence and tension (generate)
- R-IDEA-41006 (partly done): a recurrence floor, a late-song predictability flag and a copy-aware count. MG-671 sets only a ceiling.
- R-IDEA-41007 (partly done): bar-level re-ranking of candidates toward the declared tension curve. MG-673 realises and checks the curve but does not re-rank.
- R-IDEA-41043 (partly done): long-range recurrence on realised plans against a human reference. The self-similarity metric exists, but no comparison has been made.
- R-IDEA-41044 (partly done): a chance base rate for song-level motif recurrence. Only the album motif map has one (MG-703).

## Albums
- R-IDEA-41008 (partly done): a cross-album baseline for palette distance (extends MG-695).

## Metric validity and research measures
- R-IDEA-41041 (partly done): key adherence from the notes, stated with key-finder accuracy (waits on E52, MG-809).
- R-IDEA-41042 (partly done): outside reference groups (random floor, human corpus) for E43 (MG-800).
- R-IDEA-41022 (partly done): reviser guards limited to validated checks. Metric guards become advisory.

## AI provider, spend and roles
- R-IDEA-41018 (missing): grammar- or schema-constrained decoding on the local LM Studio path, with its accuracy trade-off measured.
- R-IDEA-41019 (partly done): split the failed local plan cells into syntactic and semantic failures (no spend; could go into E58, MG-813).
- R-IDEA-41020 (missing): check the preflight input estimate against provider-reported usage, and add cache-write pricing to the worst case.
- R-IDEA-41021 (partly done): a requested-versus-served model check on every call. A pinned selection exists (MG-657).
- R-IDEA-41023 (missing): a budget-matched roles arm with a declared resource vector and a sampled single-agent baseline. This needs an owner budget.
- R-IDEA-41024 (partly done): after a convergence stop, spend the remaining budget on fresh samples (extends MG-761).
- R-IDEA-41033 (missing): tokens per accepted plan and per repair turn, taken from recorded audits (no spend).

## Originality and provenance (export, recover)
- R-IDEA-41027 (missing): screen model-written plan motifs against a public melody corpus, as a lower bound on reproduced material.
- R-IDEA-41013 (partly done): a stored origin record (declarer, URL, date) for reference and licence declarations, exported with the song.
- R-IDEA-41034 (partly done): an AI-involvement and licence marking inside exported MIDI or MusicXML. Today this exists only at bundle level.
- R-IDEA-41011 (partly done): a provenance diff that names the first diverging step between two revisions. Engine version, seed and plan hash are already stored.
- R-IDEA-41015 (partly done): the portable archive manifest writes a wall-clock createdAt, so two archives of the same revision are not byte-identical.

## Studio interaction (edit, recover)
- R-IDEA-41037 (partly done): rebase, or keep as draft, after a stale or lock refusal.
- R-IDEA-41031 (partly done): show the active hand-set composite weight profile wherever candidates are ranked.

## Export interchange
- R-IDEA-41036 (partly done): record a DAW and a notation-editor import of a real export against the drop report (MG-774, MG-865 runners).

## Experiment tooling and records
- R-IDEA-41014 (partly done): check the hash of every file an experiment loads before the run (MG-790 is pending).
- R-IDEA-41017 (partly done): the Samuel 2024 evidence record still gives arXiv 2209.04308. The manuscript reference was fixed, but the record was not.
