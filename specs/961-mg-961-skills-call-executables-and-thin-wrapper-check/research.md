# Research: MG-961

## R1. Direct executable calls in the skills
- Decision: skills call `mg_evidence op|run` directly (drift 2026-12-08: no interpreter prefix; MG_EVIDENCE_PYTHON, default python).
- Rationale: plan scope "call mg_evidence and the studio programs instead of the Python orchestration"; MG-956's
  interpreter comes from MG_EVIDENCE_PYTHON, else python on PATH (drift 2026-12-08).
- Alternatives: keep studio.py and forward (that is MG-963's wrapper; the skills would still depend on Python).

## R2. Teaching the existing skills check
- Decision: extend the embedded check in skills_common.cmake: recognise `mg_evidence op <verb>` and `mg_evidence run`,
  validate verbs and options against the op option table (the VERB_OPTIONS equivalents in MG-956..959 contracts) and,
  when mg_evidence is built, against `mg_evidence --help --json`; a leftover studio.py op or run_experiment.py line is a
  finding. Names, labels and pass regex unchanged (T2).

## R3. Logic-site categories and their patterns
- Decision: categories hash (`hashlib`, `sha256(`), zip (`zipfile`), schema (`jsonschema`, `schema_problem`,
  `value_problem`), journal (`.jsonl` writes, `prev_sha256`), transcript (`chain`, `append(` on session records),
  render (`result.md`, `deviations.md`, `README`, markdown table builders `"| "`), canonical write (`json.dumps(` with
  `sort_keys` to a file), freeze/holdout (`frozen.json`, `sealed.sha256`).
- Rationale: these are the logic the plan lists ("no hashing, zip, schema, journal, transcript or rendering logic").

## R4. Retained set
- Decision: eNN/*.py, theory_reference/, citations.py, stats.py (until parity covers every method), studio.py client
  region (marker `client (MG-752)` through `# END generated studio api`), and research's residual items (corpus.py
  `load_stored`, MG-940 W5) in thin_wrappers_retained.txt with reasons.

## R5. Exit 1
- Decision: listed in O9 with reason "internal error, no command-line path reaches it", not planted.
- Rationale: planting would need a product test hook; research confirms at merge.

## R6. Transcript skill hashes
- Decision: declared 5.3 code-identity field for new sessions.
- Rationale: studio.py `skill_hashes()` records .claude/skills/r6-*/SKILL.md sha256 in every header.
