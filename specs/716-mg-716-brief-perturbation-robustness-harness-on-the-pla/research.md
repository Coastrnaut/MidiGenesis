# Research: MG-716 brief-perturbation robustness harness

## R1 Where the plan step's field values are read

- Decision: run `studio song create --until generate --plan-out <cell>.mgl` on a prose-only brief and read TEMPO,
  METER, KEY and SECTION lines of the generation plan; genre from `result.genre.used`.
- Rationale: `--until plan` returns only `plan.attempt|source|status|text_sha256|divergences` (src/cli/studio_song.cpp
  planJson), no field values. The review step restores only explicit structured brief fields (tempo, metre, key,
  sections given as fields); a prose-only `mg.composer.brief/1` has none, so the generation plan equals the plan
  step's draft. The harness asserts `result.review.restored == []`.
- Alternatives: `studio plan show` (shows the plan of a revision; nothing is attached at the plan step); a new product
  option printing the fields at the plan step (src change, out of scope per P2; proposed to the lead); calling the
  prose parser through the legacy `midigenesis` CLI (not the studio path the prompt names).

## R2 What the offline plan path reads from prose

- Decision: measure, do not assume. The code path (read only to choose the harness inputs): tempo and metre are read
  from the prose when the brief has no explicit field (composer brief to plan brief), key, genre, mood and duration by
  the lead composer's prose compilation; defaults: tempo 120, metre 4/4, genre profile default.
- Rationale: the harness must report what the path does, including silent defaults; a default probe on a neutral
  text records the defaults the build uses.

## R3 Mock arm prerequisites

- Decision: a project directory from `midigenesis_ws import <song> --into <dir>`, then `studio consent record --scope
  mock --i-agree` and `studio budget set --session studio --max-requests N`; authored reply `{"mgl": ...}` in an
  `mg.mock_script` file (format of tests/cli/studio/song/song_cli_check.cpp).
- Rationale: the mock provider needs consent for scope mock and an open budget session (MG-685); an in-memory
  `--input` has no persistent consent.
- Alternatives: none offline; the replay arm does not exist for these briefs (Clarifications Q1).

## R4 Planted defect

- Decision: template `syn_tempo_words` (tempo spelled in words, 45 uses over the 240 paraphrases), defect = the tempo
  of every paraphrase that applied it set to the default 120 in a perfect extraction built from the frozen targets.
- Rationale: matches the acceptance wording "one template's tempo form ignored"; built from targets, so the self-test
  is deterministic and needs no binary (a governance test).
