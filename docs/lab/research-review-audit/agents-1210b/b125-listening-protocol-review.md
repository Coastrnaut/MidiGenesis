# B125: review of b119 (LP1 listening packet protocol)

Reviewer: research doc-only agent acting as non-writer, 2026-12-10. Outcome-blind: no song, run output, cells file or
MidiGenesis-out folder opened; no build, binary, token or paid call. Rulings read only at §34, §44, §50, §66, §67.

Sources checked against: `agents-1210b/b119-listening-packet-protocol.md` (170 lines); b5 Revision 2
(`agents-1210b/b5-listening-packet-spec.md` §1-§11); runbook `agents-1210b/b64/runbook.md` (§1-§6, §9, §10);
`rulings-2026-12-10.md` §34 (lines 604-656), §44 (884-891), §50 (954-966), §66 (1205-1221), §67 (1222-1242); protocol O
amendment O4 (`midi-frozen-vs-optimised-draft.md:152-170`); manuscript limitation item 16 (`paper/manuscript.md:1355-1357`);
MG-1140 on `round8/specs-mg1140` at c43d9a8a0 (`spec.md`, `tasks.md`, `contracts/draw-and-digests.md`, via `git show`).

## Verdict

**FAIL on traceability (three major findings, all wording fixes); PASS on the fixtures.** No blocker. Seeds,
loudness, selection, exclusions, order, unblinding and the golden fixtures trace to their sources and reproduce. Three
statements go beyond or against a source text, and the brief's test was "no added rule". After the fixes below b119
passes without another fixture run (none of the fixes touches section 10's values).

## Findings

| # | Sev. | Location | Finding | Fix |
|---|---|---|---|---|
| F1 | major | b119 lead item 3; §6 | "the key stays outside the listener folder and every git repo". The sources put the key, draw key and build log at `C:/GIT/MidiGenesis-out/listening/LP1/` (b5 §7 layout; b64 §3 table; b64 steps 6, 7, 13), which is in the private MidiGenesis-out repo's folder, uncommitted until unblinding. No source says "outside every git repo". An operator following b119 literally would move the key from the path the tool (`--key-dir`) and step 9 expect. | Replace with: "the key stays outside the listener folder, at `C:/GIT/MidiGenesis-out/listening/LP1/` (b5 §7, b64 §3), uncommitted; only hashes are committed before listening (b64 step 10); key, log, draw key and sheet are committed to MidiGenesis-out after unblinding (b5 §10 item 6)". |
| F2 | major | §10 "Coverage", last two sentences | "no seed search is owed ... S1 plants a stream that repeats a code". MG-1140 `tasks.md` T004 says "search seeds for a set E whose order stream hits a code collision and pin it", and SC-001 requires "a code-collision case" among the sets where the tool equals the oracle. US1 scenario 4 ("a planted generator state") supports the planted route, but T004 and SC-001 do not. b119 sets a rule for engineering that its spec does not hold. The 2M-seeds estimate is right (30 codes, 435 pairs, 31^6 = 887,503,681 codes: p about 4.9e-7 per seed). | Move to §11 as an open point for engineering: either amend T004/SC-001 to a planted-stream test (the oracle cannot take a planted state, so it is then a code-only test, not an oracle comparison), or research runs the seed search with draw_codes.py and supplies a G6 set. Until then say "owed by T004 as written". |
| F3 | major | §1 bullet 2 | "validates no metric, unless a later study registered before its data exist says otherwise". The exception clause has no source. O4 item 5 says agreement with metrics "is described only"; manuscript item 16 says "validates no metric", with no exception. | Delete ", unless a later study registered before its data exist says otherwise". |
| F4 | minor | §3 Part A, "complete" | Omits "both are indexed `.mid` files" (§34 O-d; b64 step 2). draw_codes.py also refuses a complete row that is not `.mid`. | Add "and both are indexed `.mid` files (§34 O-d)". |
| F5 | minor | §3, pool.csv bullet | "tool refuses a mismatch, §66 G5": §66 G5 says pool.csv must be derived from the index files and step 9 checks the rows agree. The refusal `listen.pool_mismatch` is from MG-1140 tasks T017, not §66. | Cite "§66 G5; refusal per MG-1140 T017". |
| F6 | minor | §5 Level row | Silent handling missing: at or below -119 dBFS RMS kept as silence, gain 0, flag `silent`; no notes gives 45 s of silence and `no_notes`; LUFS undefined (b5 §5, §5.1; b64 §5; spec FR). It matters because `garbage` includes "silent". | Add one row "Silence" as in b64 §5. |
| F7 | minor | §7, `time_est` | b5 §9 accepts `HH:MM:SS` or `HH:MM` (24 h, Eastern), and a malformed or out-of-order time is counted (`time_invalid`, `time_order_break`), not refused. b119 gives `HH:MM:SS` only. The README line asks for HH:MM:SS, so the instruction is right, but the parser rule is narrowed. | "`HH:MM:SS` asked (README); `HH:MM` accepted; bad or out-of-order times are counted, never refused (b5 §9)". |
| F8 | minor | §4, digests | "`selection_sha256` (songs)": part A enters as `pair_id` strings, not song hashes. draw_codes.py uses `{"part_a": sorted pair_id strings, "part_b": sorted sha256}` with `json.dumps(sort_keys=True)`. The sort is a string sort (`"10"` before `"2"`), which G1/G2 pin (pair ids above 9). The MG-1140 contract writes only `[..]`. | State the exact content: part A = `pair_id` strings in code-point order, part B = source sha256 strings sorted; default `", "` / `": "` separators. |
| F9 | minor | §10, set names | MG-1140 T003 names sets A-E (A 20 briefs 14/4/2; B 25 briefs; C 6-lane pool with a one-song lane, a cross-lane duplicate and non-`.mid` rows; D pool of 7 songs; E collision). b119 names G1-G5 and gives no mapping, and the G4 pool has 7 `.mid` rows (6 distinct songs after the duplicate). SC-001 also wants codes, sides and order equal to the oracle key; b119 gives these in full for G4 only. | Add one line: G1 = A (and C's pool), G2 = B, G4 = D (7 `.mid` rows, 6 kept), G3 and G5 extra, E open (F2). Say that the per-item values for G1-G3 and G5 come from the oracle key at the pinned commit (T004). |
| F10 | nit | §9 | "No test, p-value, interval, effect size, ranking or pooling": "effect size" is not in a source. It is implied by "counts only" (O4 item 5) and "ranking" by §34 (no MG-632 ranking). | Optional: cite O4 item 5 and §34 beside the list. |

## Checks that passed (each traced)

- **Seeds:** draw 20261210 (songs only) and order 20261211 (sides, order, codes): §34 O-h, §44, b5 §2 item 3, b64 step 6.
  Not picked at packet time; a refusal never gives new seeds (b64 §9 with step 6 "do not pass other values").
- **Loudness:** RMS to -23.0 dBFS with a -1.0 dBFS ceiling and `peak_limited` (§34, b5 §5); BS.1770-5 logged only,
  flag at > 1.0 LU, an undefined side flagged, never re-gained (b5 §5.1, §44, §50; b64 §5); K-weighting at 44.1 kHz,
  gates -70 / -10 LU, 0.01 LU storage (b5 §5.2, §7); tone check within 0.1 LU (§67; SC-002); 0.05 dB RMS (SC-004).
- **Excerpt and format:** 45 s from the first bar at or after 30% of L, bar 1 under 60 s, padding without moving the
  start, 662-frame fade-in (G7 open), 1 s fade-out, 1,984,500 frames, 7,938,044 bytes = 4 x 1,984,500 + 44 (b5 §4, §7).
- **Selection and exclusions:** at most 20 pairs, one per brief, `below(2)`, partial draw over 20 then re-sort; part B
  lanes M/T1/T1b/T2/RR/O-prod, M = every frozen-build `midi/M*` batch with a committed song, undrawn other-arm songs
  out (§66 G2); O comparison and O-min out (§34); RR folders and no O production (§67); part A songs and repeated
  sha256 dropped; non-`.mid` skipped (b5 §3, b64 §6, FR-006/007).
- **Blinding and custody, apart from F1:** neutral names; key outside the packet (`listen.key_inside`); operator never
  plays a WAV or reads the key (b64 §2); pre-listening hash commit list (b64 step 10); lock line and texts check before
  unblinding (b5 §10, b64 step 13); `--of-record` refuses a non-owner-run sheet (FR-022, Clarifications Q4).
- **Reporting limits:** counts with n, halves, side A, per-lane part B, LUFS-flagged and same-section pairs, session
  facts; label and unchanged limitation line; `garbage` as a process-defect follow-up (O4 item 5, b5 §10, b64 step 5).
- **Round8 build:** copied-out binaries with a bin-manifest sha256, own tests passing, label, and provenance in the key
  folder (§67, Clarifications Q1). b119 §11 already lists the §67 "packet manifest" reading as open. Agreed.
- **Oracle pin:** `b64/draw_codes.py` sha256 `a58c07ce…98e3837` equals the working tree. It equals the file at
  2b53c3a4d, which is an ancestor of HEAD. Last changed in 9c030d28e.

## Fixture reproduction (G1-G5)

Method: I wrote my own generator in scratch from b119 §10's formulas only (it does not import `test_draw_codes.py`):
`h(x)` = sha256 of UTF-8 x, CSV written as UTF-8 with LF line ends and no BOM. Then I ran
`python -I -B b64/draw_codes.py --pairs … --pool … --key <scratch>/key.json --packet-dir <scratch>/packet
--draw-seed 20261210 --order-seed S`. Every run exited 0. All 40 values match (8 per set).

| Set | counts n / O on A / m / lanes / dups (exp = got) | pairs.csv | pool.csv | selection | mapping | oracle key |
|---|---|---|---|---|---|---|
| G1 | 18/9/10/6/0 = 18/9/10/6/0 | `5c416479…196b28` match | `c2c274c6…00dedc` match | `95a5f923…392c6e` match | `dac92107…de6a52` match | `e2c9fa3f…f55995a` match |
| G2 | 20/10/10/6/0 = same | `ede967a1…f3c47` match | as G1, match | `d2a55bdf…af681c` match | `0f179fc1…3fa0a75` match | `1ba95aa5…85172` match |
| G3 | 18/9/10/6/0 = same | as G1, match | as G1, match | `95a5f923…392c6e` (= G1) match | `53707f26…6d6` match | `225d613d…953d1` match |
| G4 | 3/1/6/2/1 = same | `5f28d50b…efbb2` match | `f80ddd24…6163c` match | `23e90578…24c146` match | `f54180de…6cc4f8` match | `ca71fee9…a9d93` match |
| G5 | 0/0/10/6/0 = same | `0b6b4fb0…63619` match | as G1, match | `a3b47966…5d0914` match | `c55c3a73…8cfc2` match | `bd75f0af…a904a` match |

Every value was compared in full (64 hex). The table abbreviates them. **G4 full mapping**, read back from the
synthetic oracle key: A01 JETE8X brief-00 s4 O on B (A F `8a193bc39703`, B O `7d3e20d2212d`); A02 X6YR6S brief-01 s5 O on
A (A O `065bb9074d78`, B F `ada114bb28af`); A03 NZB3M3 brief-02 s4 O on B (A F `1acde88904ec`, B O `8a421431562c`);
B01 HM5V8D, B02 4WW5CF, B03 XQ8EKB, B04 MUBABW = M song-000, -001, -003, -002; B05 SXEKH9, B06 VUWNPH = T1b song-000,
-001; duplicate `RR/dup.mid` dropped, kept in M. This matches b119 §10 item for item. G3 vs G1: selection unchanged,
mapping changed (US1 scenario 3 holds).

Scratch only (synthetic CSVs and keys, nothing committed):
`C:/Users/<user>/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/b125/`.
