# b152: bind log, alloc-research.md table A into docs/lab/paper/ledger.json

Doc-only research agent, 2026-12-10 (EST). Source: `C:/GIT/MidiGenesis-tmp/alloc-research.md` table A (52 rows).
Only `docs/lab/paper/ledger.json` changed (uncommitted). There is no `docs/lab/paper/status.md`, so no status line was added.

## Ids added
- RP-188..RP-238: 51 new features, appended after RP-187. Features 181 -> 232 (181 + 51). All ids unique.
- RP-031 (existing): id, title, status, evidence, blockers_history and history are unchanged. The acceptance string keeps
  its old text, with the stage-2 acceptance appended after " | Added 2026-12-10 (rescope ...): ". `progress` gains a key
  `rescope_2026_12_10` holding the rescope title, scope, predecessor (T6), priority and state.
- History: 52 events dated 2026-12-10, one "opened: ..." per new id and one "rescoped" event for RP-031.

## Field mapping (the shape of the RP-185..187 entries when opened)
- Keys, in order: id, title, kind ("research"), priority (P0..P3 from the table), acceptance, status ("pending", the
  ledger's word for not started), evidence ([]), blockers, spec, description.
- blockers: "predecessors: <table text>" when the row names any. Rows marked "none (now)" get []. PARKED rows RP-228..232
  also get "PARKED until after rc.2 (owner 18:19); never deleted in a doc restructure" in blockers, description and history.
- description: the scope text, then "Origin/state: <column 7>", then the note "bound 2026-12-10 from alloc-research.md
  (owner 18:05 'Draft and bind tonight'); steer.md 844e3741f".
- The `\|` escapes and `**` bold marks from the markdown table were removed. Every other character is copied as written.
- Priorities of the new ids: P0 9, P1 11, P2 12, P3 19. With RP-031 (P1) this gives the table's count of 9/12/12/19.

## Byte preservation
- Before inserting, the original file was round-tripped with json indent=1, ensure_ascii=False, a trailing newline and
  CRLF line endings (as in the working tree; core.autocrlf=true). The result was byte-identical.
- In the diff, the only removed lines are RP-031's acceptance line and its `progress.audit` line. The audit line changed
  only because a comma was added before the new key. Everything else in the diff is an insertion: the 51 features and 52
  history events. The top-level `current` and `next_action` fields are unchanged.
- New file sha256 (CRLF working copy): 3528997ec0ca5f325abf260bb23a694b43f729eabfdac585b2f74ed951ac7f5f.

## Validation (python -I, stdlib)
- JSON parses. There are 232 features, all ids unique.
- Every RP id named in a predecessor string exists in the ledger. Runs such as "RP-190, 196, 197" were expanded before
  checking. Missing: 0.
- Validator: none exists for this ledger. Of the docs/lab and scripts .py files that mention "ledger.json", all read
  `.autonomy/ledger.json` or the Round 6 proposal, and none checks docs/lab/paper/ledger.json. No CMake or C++ test
  references it either. So no validator was run.

## Fields that could not be filled as specified, and decisions made
- The schema has no `predecessors` field, so predecessors were put in `blockers`, as earlier pending entries did with
  their start conditions. Predecessors that are not RP ids (MG ids, B25-B30, T6, X06, owner decisions) are kept as text.
- `spec`: no spec folders exist yet. Each new id gets a proposed path `specs/rp-NNN-<first title words>`, as RP-185..187
  did when opened. Rename freely at specify time. RP-031 still has no `spec` key; the table says it needs a new
  `specs/rp-031-<slug>/`, and no slug was chosen.
- Spec Kit column: every row reads "RP (research Spec Kit feature)". It is not stored per entry because kind="research"
  carries it.
- `next_action` still says "allocate the features proposed in ...ledger-audit-2026-12-09.md". It was left unchanged
  under the byte-preservation rule, and the lead may update it.
