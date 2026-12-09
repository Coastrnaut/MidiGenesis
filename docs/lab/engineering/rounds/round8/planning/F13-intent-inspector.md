# R8F13 planning note: actual-note intent and actionable inspector (with the F21 alias)

Status: static planning, no MG ids yet. Group G3 (predecessor of the hook checks and of F14/F18), slot-5, branch
round8/plan-g3-f19. Temporary note: folds into the feature specs when ids exist, then deleted on the branch.
Source: round8-master-plan.md §1.3, §3.2 reuse matrix, §6 R8F13, §6.1 (F21 -> F13), §6.2 F13 and F21 ACs; research
audit `docs/lab/research-review-audit/rev12-metric-validity.md` on origin/research/paper (read with git show).
Code read at e2e2415c6.

## 1. Scope

Handle: "Extend existing brief_adherence and diagnostics, no duplicate metric framework. Validate actual
notes/role/form/map against explicit constraints, label ambiguous/default/not applicable. Small actionable hard vs
advisory inspector, location and optional minimal repair preview/undo through F14. Intentional chromaticism/silence not
error." Exit: metadata traps, independent positive/error fixtures, actual event location, safe locked repair refusal
and undo, no universal score.

| AC | Short form | Slice |
|---|---|---|
| R8F13-AC01 (+R8F21-AC06) | Key metadata trap: notes fit other material; metadata alone must not satisfy; modal ambiguity reported | 1 |
| R8F13-AC02 | Tempo/meter trap: realized map differs from metadata; default/inferred labelled | 1 |
| R8F13-AC03 | Role/register: explicit hard range -> located failure; style suggestion advisory | 1 |
| R8F13-AC04 | Form: truncation/extra bars against requested sections; intentional intro silence allowed if specified | 1 |
| R8F13-AC05 | Ambiguous request (mood only, no key): no fabricated requirement, documented default | 1 |
| R8F13-AC06 | Intentional chromaticism: style-conditioned, not every out-of-key note invalid; hard bounds still enforced | 2 |
| R8F21-AC01 | Hanging note (missing note-off) located, hard; repair not silently saved | 2 (needs F11 reader) |
| R8F21-AC02 | Intentionally empty role in a breakdown: no false required-track error | 1 |
| R8F21-AC03 | Register clash measured as advisory | 2 |
| R8F21-AC04 | Repair inside protected scope refused or scope change asked; original exact | 3 (needs F14) |
| R8F21-AC05 (= R8F14-AC04) | Undo restores exact old revision; stale proposal rejected | 3 (needs F14) |

Plus, by lead assignment: the metric-relation ownership decision and the post-E41 accent_alignment fix (§6).

## 2. Current-code facts (file:line)

Finding-like types that already exist (five shapes, none with all fields F13 needs):
- `include/midigenesis/core/validate.h:10-19` `Severity {Info, Warning, Error}`, `Diagnostic {severity, code, message,
  trackId, noteId, tick}`; `validateComposition` `:30` (hard note/channel/overlap checks, `OverlapPolicy` `:22`).
- `include/midigenesis/analysis/analysis.h:81-83` `AdherenceItem {constraint, requested, actual, hard, satisfied}`,
  `AdherenceReport {items, score, hardViolations}`, `promptAdherence`. No location.
- `include/midigenesis/analysis/structure_adherence.h:38-66` `AdherenceRegion {sectionIndex, section, startBar,
  endBar, startTick, endTick, track, noteIds}`, `StructureAdherenceItem {constraint, hard, satisfied, requested,
  actual, region}`, report with `hardViolations`, `softViolations`, weighted `score` (hard 2, soft 1).
- `include/midigenesis/analysis/localization.h:42-45` `FlaggedSlice {slice, confidence, suggestion}` (advisory text).
- `include/midigenesis/mgl/diagnostic.h:12` a separate MGL `Severity {Error, Warning, Note}`.
- `include/midigenesis/shell/inspector.h:25-79` the Studio inspector (selection -> rows, `applyInspectorEdit`); not
  connected to adherence findings.

Metadata traps that exist today (AC01/AC02 evidence, to reproduce first):
- `src/analysis/analysis.cpp:557-561` `promptAdherence` key item: `satisfied` compares the request with **`c.key`
  (metadata)**; the note-based estimate (`estimateKey(c, KeyEvidence::NotesOnly)`) is only printed in `actual`. So
  metadata alone satisfies a key constraint. This is the AC01 trap.
- `analysis.cpp:556` tempo uses `bpmAt(0)` only and `:562` meter uses `meterAtBar(0)` only; a later map change or an
  undeclared default is not labelled (AC02).
- `src/analysis/structure_adherence.cpp:180-189` `section.key_estimate` already uses notes only and reports
  "flat pitch-class distribution" as unsatisfied: good base for AC01's ambiguity case.
- `src/analysis/brief_adherence.cpp` (1238 lines) wraps both into `briefAdherenceJson` (`brief_adherence.h:55`); its
  JSON has `score` and `hard_violations` per part.

Metrics and relations:
- `src/analysis/metric_registry.cpp` cards (124 metrics; "diagnostic, not quality"); `:148` the accent_alignment spec;
  `:250` its card is `Unchecked`.
- `src/analysis/analysis.cpp:408-409` `rhythm.accent_alignment = 0.5 + (mean on-beat velocity - mean off-beat
  velocity) / 64`, clamped.
- `src/analysis/metric_relations_data.cpp` MG-712 relation table, "frozen by its sha256 (E41 entry); an edit changes the
  hash and needs a deviation entry there" (header comment, lines 1-11). Reason `mg287_vel_acc` at `:121` declares
  velocity x0.82 **invariant, tolerance 0.05**; row `:169` assigns it to `rhythm.accent_alignment`. Consumers:
  `src/analysis/metric_cards.cpp`, `metric_registry.cpp`, `src/cli/studio_validity.cpp`,
  `tests/r6/metamorphic/relation_declarations_check.cpp`, `tests/r6/metric_cards/metric_cards_check.cpp`.

## 3. The finding type (what hook checks, F14 repair and F18 diagnostics build on)

One new header `include/midigenesis/analysis/findings.h` in mg_core (Qt-free). Existing types keep their fields and
JSON; F13 adds adapters into `Finding`, so no current output changes.

```cpp
namespace mg::analysis {
enum class FindingClass { Hard, Advisory, NotApplicable };
// Where the requirement came from. Only Explicit can make a Hard finding.
enum class Basis { Explicit, Default, Inferred, Ambiguous };
struct FindingLocation {
    int track = -1;                          // index into Composition::tracks, -1 = song level
    StableId trackId = 0;
    Tick start = -1, end = -1;               // half-open score-tick span; -1 = no time location
    int startBar = -1, endBar = -1;          // derived from the realized time map, end exclusive
    std::string section;                     // matched section label, may be empty
    std::vector<StableId> noteIds;           // sorted; the events the finding is about
};
struct RepairHint {                          // proposal only; F14 performs and undoes it
    std::string op;                          // e.g. "transpose_octave", "clip_to_range", "regenerate_region"
    FindingLocation scope;                   // the minimal scope the repair would touch
    bool touchesProtected = false;           // true -> F14 refuses or asks for a scope change (R8F21-AC04)
};
struct Finding {
    std::string code;                        // stable, product-facing, e.g. "range.outside_hard", "key.metadata_only"
    FindingClass cls = FindingClass::Advisory;
    Basis basis = Basis::Explicit;
    bool satisfied = false;                  // NotApplicable findings are never "satisfied"
    std::string requested, actual;           // human-readable, from actual events
    double confidence = 1.0;                 // 0..1, evidence strength (not quality); 1 for exact checks
    FindingLocation where;
    std::optional<RepairHint> repair;
    std::string text;                        // one plain sentence; no quality words
};
struct FindingReport {
    std::vector<Finding> findings;           // order: Hard, Advisory, NotApplicable; then track, start, code
    int hardFailed = 0, advisoryFlagged = 0, notApplicable = 0;   // counts only, no combined score
};
Json findingJson(const Finding&);  Json findingReportJson(const FindingReport&);  // schema midigenesis.findings/1
}
```

Rules:
- Hard only with `Basis::Explicit` (the user or brief declared it hard). Default and Inferred requirements give
  Advisory at most (AC03 negative, AC05).
- `Basis::Ambiguous` gives NotApplicable plus text (AC01 modal ambiguity, AC05 mood-only brief).
- Location is computed from actual events and the realized map, never from metadata.
- No numeric total. The old adherence `score` fields stay where they are for compatibility and are not shown by the
  inspector (open question Q3).
- Hook checks (G3 note) use `Finding` directly: their `hook.*` codes become Finding codes and `HookReport` keeps only
  the facts struct.

Adapters: `findingsFrom(const AdherenceReport&)`, `findingsFrom(const StructureAdherenceReport&)`,
`findingsFrom(const std::vector<Diagnostic>&)` (Error -> Hard/Explicit, Warning -> Advisory, Info -> dropped).

## 4. Slice 1 checks (actual events)

- Key: new `key.metadata_only` when metadata matches the request but the note estimate does not (Hard if the key was
  explicit); `key.ambiguous` NotApplicable for a flat distribution or two close modes. The existing `key` item is kept
  unchanged for compatibility; the inspector shows the new finding.
- Tempo/meter: compare request against every map event, not only tick 0; `tempo.default` / `meter.default` with
  Basis::Default when nothing was declared (AC02).
- Range/role: per-note located `range.outside_hard` for explicit ranges; `range.outside_style` advisory for profile
  lanes (AC03).
- Form: reuse `section.bars`, `section.exists`; add `form.extra_bars` / `form.truncated` from the last event end vs the
  requested total; declared silent sections and roles produce no finding (AC04, R8F21-AC02).
- Mood-only brief: no key/tempo finding; one NotApplicable `brief.no_explicit_key` (AC05).

## 5. File ownership

Owns: `include/midigenesis/analysis/findings.h`, `src/analysis/findings.cpp`, new F13 checks in
`src/analysis/brief_adherence.cpp` and `src/analysis/structure_adherence.cpp` (F13 is the single writer of both),
`tests/core_standalone/findings_check.cpp`, F13 fixtures. Metric relation fix (§6): `metric_relations_data.cpp`,
`metric_registry.cpp` card text, `tests/r6/metamorphic/relation_declarations_check.cpp` (moves under F24's layout).
Touches with coordination: `src/analysis/analysis.cpp` (only if the existing key item changes, see Q2),
`include/midigenesis/shell/inspector.h` + `src/shell/inspector.cpp` (show findings; F23 also edits the UI),
`src/cli/adherence_cli.cpp` / `studio_adherence.cpp` (an opt-in `--findings` JSON). Does not touch edit.cpp (F14).

## 6. Metric relations: ownership and the accent_alignment fix

**Decision (recommended): F13 owns metric definitions, cards and the relation table** as product analysis contract
(`src/analysis/metric_*`), because the inspector reads metric cards and the relation table describes the formulas F13
maintains. **R8F31 owns the E41 entry** (whether it stays a kit consumer, its disposition, its frozen hash and
historical results). R8F33/R8F34 stay out: they are independent oracles, not product metric code. Any F13 change to
the table is a new table version; F31 records how E41's historical run relates to it.

The defect (research REV-12 §4, §5.3, §7.4): `mg287_vel_acc` declares accent_alignment near-invariant (tol 0.05) under
velocity x0.82, but the formula is linear in the on/off velocity difference d: value = 0.5 + d/64, so scaling by 0.82
moves it by 0.18 x |d| / 64 (before clamping and integer rounding). The move exceeds 0.05 whenever |d| > ~17.8
velocity steps. MG-287 saw max 0.046 on its songs; X6 saw 13 of 24 pieces move more than 0.05. The declaration, not the
formula, is wrong for what the formula is meant to measure (velocity accents).

Plan (post-window only; **no change before E41 runs and the window closes**; the table is hash-frozen by E41):
1. Fix the relation, keep the metric. New reason `vel_acc_shrink`: known-change, direction "toward 0.5", with an exact
   expected map: `|v' - 0.5| = 0.82 x |v - 0.5|` within integer-rounding tolerance derived from the velocity grid
   (one velocity step per note mean, i.e. at most 1/64 plus clamping). Metric formula, id and values unchanged, so no
   golden, card value or historical result changes; only the declaration and its card text change, as a new relation
   table version.
2. Alternative (not recommended now): a scale-free metric (e.g. (on - off) / (on + off)) under a **new id**; never
   change accent_alignment's formula in place. Only if a consumer needs scale-free accent strength
   (`rhythm.metric_accent_alignment` already uses the scale-free `v_corr` relation, row `:228`).
3. Independent planted cases (hand-computed by a reviewer, not via product code): (a) 8 onsets, on-beat 100 / off-beat
   60 (d = 40): v = 1.125 -> clamped 1.0; after x0.82 (82 / 49): d' = 33, v' = 1.0156 -> 1.0, moves 0 (clamp case);
   (b) on 80 / off 60 (d = 20): v = 0.8125; x0.82 -> 66 / 49 (rounded), d' = 17, v' = 0.7656, move 0.0469, within;
   (c) on 100 / off 70 (d = 30): v = 0.96875; -> 82 / 57, d' = 25, v' = 0.890625, move 0.078 (> 0.05: the old
   declaration fails, the new map holds within rounding); (d) all notes on the beat: 0.5 with confidence 0.2 both
   times (invariant); (e) negative d (off-beats louder): shrinks toward 0.5 from below. Exact rounding rule taken from
   the velocity-scaling code in the relation harness and written into the table text.
4. Re-run the relation check on dev fixtures only; E41's frozen results stay as recorded; the next E41-style run uses
   the new version. Card stays `Unchecked` until a run records evidence.
5. While there: research §7.4 also lists key-relative invariance assuming the key/chord map moves with the notes;
   F13 adds that assumption to those reasons' text (no kind change) in the same version. Nothing else in the table.

## 7. Predecessors

F06 baseline (current adherence output), F07 fixtures location, F08 helpers, F10 bounded parsers (brief JSON), F11
independent SMF reader (R8F21-AC01 hanging note is a reader-level fact). F14 for repair/undo slice 3. E41 run and
window close for §6.

## 8. Independent oracle and tests

- Hand fixtures (reviewer-written): D-minor metadata with notes in E major (AC01: `key.metadata_only` Hard when the
  brief key is explicit); a tempo change at bar 5 under a "128 4/4" brief (AC02: located at bar 5); bass range 28..55
  with planted 60 and 26 (AC03: two located Hard findings with note ids); requested 8+16+8 with 36 actual bars and a
  truncated last section (AC04); mood-only brief (AC05: no key/tempo finding); empty breakdown role declared silent
  (R8F21-AC02: none) and a missing required role elsewhere (Hard).
- Adapter parity: for every existing adherence fixture, the adapters give findings whose satisfied/hard counts equal the
  old report counts; old JSON byte-identical.
- No-score guard: the findings JSON schema has no numeric aggregate (test reads the schema).

## 9. Risks

- Sixth finding type. Mitigation: it replaces none by force but is the only one the inspector and new checks use;
  adapters cover the others; no new metric framework.
- Changing the old `key` item would move historical adherence numbers; keep it, add the new finding (Q2).
- Relation table edits collide with the E41 freeze; mitigated by post-window timing and a version bump.

## 10. Open questions (recommended default in bold)

- Q1 Metric relations owner: **F13 (product analysis); F31 owns the E41 entry disposition.**
- Q2 Fix the existing `key` item's metadata comparison in place? **No: add `key.metadata_only` beside it**; revisit at
  F41 with research, since adherence numbers appear in recorded evidence.
- Q3 Old adherence `score`: **keep in JSON, not shown by the inspector**; removal needs a consumer map (F24/F31).
- Q4 accent_alignment: **fix the relation (known-change toward 0.5), keep the metric id and formula**.
- Q5 Confidence field: **keep, defined as evidence strength (1 for exact checks)**, never a quality value.
