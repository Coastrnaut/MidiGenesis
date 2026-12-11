# B19: the 400 USD tools study, design v2 (answers the B15 red team)

Date: 2026-12-10 (EST). Author: research agent B19 for the research lead. Doc-only proposal. It registers, seals and
spends nothing. Nothing was built or run. No sealed file is edited. No RC1 outcome or adherence value was read. All
figures below are planning values from code constants, not measurements.

Inputs: b2-study400-tools-design.md (v1), b15-redteam-study400-design.md (F1-F25), b3-literature-tool-use-music.md
(design lessons L1-L5), b9-fullsong-route-handoff.md (route facts R1-R16, changes C1-C10, rows FS-A/B/C),
rulings-2026-12-10.md section 36. Code: `tests/tools/real_validation.cpp` (`rv:`) and
`src/orchestration/full_song_workflow.cpp` (`fsw:`) on `origin/chore/reserve-share-midi-quality`. b14 (brief-set
protocol) did not exist when this was written; section 2.6 states what it must contain.

Two code facts not in v1 or B15 that shape v2:
- `window_check_draft` takes a free-text `family` and returns metric values for any metric family of the catalog
  (`rv:1903-1935`). So with it as shipped, every catalog metric is reachable by arm T. A zero-overlap guard set is only
  possible if the study build turns its metric part off (row FS-D).
- The repair turn already carries the validator's issue codes to every arm (`fsw:169-183`, `fsw:412-415`: codes only, no
  messages). So all arms already get validator feedback between attempts. What T adds inside an attempt is on-demand
  checking with full issue text, plus read access to the song.

## Part 1. Disposition of the 25 findings

"Blocks" means the paid pilot may not start until that row is recorded pass. Row names are defined in section 2.10.

| F | Sev. | Disposition |
|---|---|---|
| F1 | blocker | Fixed in v2 by both B15 options (a) and (b). (b): new arm P+ gets the same validator output as plain turns at the same turn cap (2.1). The primary contrast is T vs P+, so the validator is in both arms. (a): guards come only from quantities no offered tool or feedback text returns, proven by the two-way zero-overlap check (2.5). Needs FS-D (metric part off, P+ variant) and NR2' (overlap check); both block. |
| F2 | blocker | Fixed in v2: the estimand is named as a bundle and split. P+ vs P = in-attempt validator feedback; T vs P+ = read access to the song plus on-demand checking (2.1). Turns are capped equal (N = 3) in P+ and T. The remaining bundle (information plus agency) is stated in the title. A P-ctx arm is not affordable; listed as a limit and owner Q4 (`--context chords`). |
| F3 | blocker | Fixed in v2: primary is the per-song share of provider windows accepted on the first attempt, a share out of 16, paired by brief (2.4). The whole-song binary becomes key secondary S2. Form shrunk to 16 windows (2.3). |
| F4 | blocker | Deferred to FS-B (b9 C4) plus FS-B+ (systemFor and tool-text changes, 2.6), and NR1' (generated brief grid). Blocks. Acceptance test lists every fixed literal. Track count stays fixed at 4; the title says "one four-track template". |
| F5 | major | Fixed in v2: the study names "read-only song tools". The tools are harness tools with the meaning of the registry's score readers; `metrics_catalog` (the only registry tool) and `--rich-tools` are off. "MCP" is not in the title or abstract (2.7). |
| F6 | major | Fixed in v2: one shared instruction, one quoted T-only sentence, no "same validation as the final answer" (2.2). Enforced by the C7 request-hash test, extended to P+ (FS-D). Blocks via FS-B/FS-D. |
| F7 | major | Fixed in v2: guards are taken mechanically from the newest guard list sealed before this design (named by NR2' with path and sha256), then filtered by the overlap rule. No band is chosen by hand. Fallback if fewer than 3 survive: a person who has not read the tool list picks by a written rule (2.5). |
| F8 | major | Fixed in v2: N = 3 provider calls per attempt in P+ and T (MG-1101 final turn counted inside N), repairs 2 in all arms; per-window output tokens and check calls reported per arm (2.2, 2.8). Needs `--tool-turns` (FS-B, b9 C5). |
| F9 | major | Fixed in v2: a frozen wire-log classifier labels each stop provider-side or model-side. A song halted provider-side is rerun once as the same cell (owner Q5). Primary uses the final attempt; attempt-1 ITT is a sensitivity; no "lower" wording if provider-side stops explain the difference (2.4). Classifier is part of NE5'; blocks. |
| F10 | major | Fixed in v2: no "cap = W". An equal per-song safety cap set from the pilot (1.5 x arm T's largest pilot song), stated as unequal spend; cost per accepted window per arm reported (2.2, 2.8). Needs FS-A `--song-cap-usd` (b9 C3); blocks. |
| F11 | major | Fixed in v2: every flag frozen in one command list: `--effort low`, `--critique 0`, provider default temperature, max tokens 3000, repairs 2, workers 1 (2.2). Effort is a stated limit; owner Q3. |
| F12 | minor | Fixed in v2: cache read and write tokens recorded per song; cost reported with and without cache credit (2.8). Field added to FS-C `result.json`. |
| F13 | minor | Fixed in v2: first-attempt failures tabled by window order and section, descriptive (2.8). |
| F14 | major | Fixed in v2: smallest effect of interest delta = 1/16 = 0.0625 (one window per song); equivalence reading; n sized for half-width <= delta (2.8, 2.9). |
| F15 | major | Fixed in v2: triggers measure between-arm quantities without sign: pilot SD of paired differences, share of pilot pairs with a non-zero difference, retest SD of both P+ and T (2.11). |
| F16 | minor | Fixed in v2: method 10 named in full per rulings 36, with the published golden row and expected output (2.8). The repo function is method 8; a separate method-10 function (row ST-M10, rulings 36.4) blocks the analysis, not the pilot. |
| F17 | minor | Fixed in v2: exploratory by default; the abstract reports estimates and intervals only, no verdict words; result categories appear only in the results text (2.8). Confirmatory needs owner Q1 and outside registration. |
| F18 | minor | Fixed in v2: one primary, two key secondaries; all else descriptive without intervals (2.8). |
| F19 | minor | Fixed in v2: HL dropped. The primary is a paired mean difference; ties are fine; the bootstrap sensitivity has no zero rule to choose (2.8). |
| F20 | major | Fixed in v2: briefs are generated from a published grid by a recorded RNG; no free-text line by research authors (2.6). Row NR1'. |
| F21 | major | Fixed in v2: the four limits (one model, one route, one four-track template, low effort) are in the title (2.12). A 0 USD local Qwen replication is a separate exploratory table, never pooled (L5). |
| F22 | major | Fixed in v2: a 0 USD local Qwen pre-pilot gives call and token counts per arm, priced at the pinned rates, before any paid send; realistic per-song prices in 2.9; paid pilot capped at 50 USD with a stated rule if it binds (2.11). Needs FS-A..C and C2's real mock; blocks. |
| F23 | minor | Fixed in v2: only n and the two-arm fallback may change after the pilot, by the rule in 2.11. Form, turns, flags, guards and delta are frozen before the pilot. Pilot briefs come from a separate RNG stream and never enter the analysis. |
| F24 | major | Fixed in v2: listening part A kept only as optional, labelled "conditional on both songs passing", strata counts reported, never in the abstract (2.8). Owner Q6. |
| F25 | minor | Fixed in v2: the paper states the no-participant rule and that it rules out any listener outcome as evidence of quality (2.12). |

All four blockers and all 13 majors are fixed in the design. F1, F4, F6, F8, F9, F10 and F22 also depend on
engineering rows that block the paid pilot (2.10).

## Part 2. Design v2

### 2.1 Arms and contrasts

- **P (plan_only):** one provider call per attempt; repairs 2 (each repair carries the issue codes, as today).
- **P+ (plan_feedback, new variant):** no tools. After each draft inside an attempt the harness runs the same
  `ingestRoleResultJson` check that `window_check_draft` runs and, if rejected, returns its issue lines (code, path,
  message, at most 20, the same text the tool returns) as a plain user turn. At most N = 3 provider calls per attempt;
  the last turn asks for the final answer. If the first draft is accepted, it is final (no extra call).
- **T (tool_use):** the six read-only tools of 2.7, at most N = 3 provider calls per attempt including the MG-1101
  final turn without tools (pinned on; if MG-1101 adds a call beyond the loop limit, `--tool-turns` is set to 2 so the
  total stays 3). Repairs 2.
- **Primary contrast: T vs P+.** Both arms have the validator and the same turn cap, so the difference is read access
  to the song plus deciding when to check. This answers "do the tools themselves help?" without the circularity of F1.
- **Key secondary contrasts (S1):** P+ vs P (in-attempt feedback) and T vs P (the shipped variant against no tools,
  the owner's literal question; labelled "includes validator access").
- **Why three arms, not two.** At the mid price (2.9) three arms fit about n = 65 briefs, two arms about 82. Going
  from 60 to 82 narrows the interval by only about 14%. The third arm buys the mechanism split and the owner's
  tools-versus-none contrast (B15 section 7, L2). Two arms are the fallback only (2.11), and then they are P+ and T,
  never P and T (P vs T alone is circular).

### 2.2 Matched settings (one frozen command list, R24)

Same in all arms: pinned model id; `--effort low`; provider default sampling temperature (the route sets none; stated);
`--max-tokens 3000`; `--repairs 2`; `--critique 0`; `--workers 1`; `--context none` (owner Q4 may switch all arms to
`chords`); `--rich-tools no`; `--check-draft yes` with the shared text below; MG-1101 final turn on; one per-song cap
C for every song; same brief and seed per triple.

- Shared text (all arms): "Before answering, make sure the window follows every rule above."
- T-only sentence (the only text difference besides the `tools` list): "You may use the listed tools to read the song
  and to check a draft."
- P+ feedback turn: "The draft was checked and has these issues: <issue lines>. Fix them and answer again."
- All three strings are constants quoted in `result.json` (C7) and in the protocol. The C7 hash test is extended:
  after removing the `tools` list, the T-only sentence and P+ feedback turns, the first request of every attempt is
  byte-equal across all three arms.
- Cap rule: C = 1.5 x the largest charged USD of any arm-T pilot song, the same C in every arm. It is a safety stop,
  not a treatment. A cap stop counts as "not accepted" for every window not yet accepted. Spend is unequal by design and
  reported (F10).
- Order: triples run in the frozen order file; the arm order inside a triple follows a balanced Latin rotation of the
  six orders, fixed before any send.

### 2.3 Form

New ladder rung F16: 4 tracks (drums, bass, harmony, lead roles from the brief's preset), 32 bars in 2-3 sections of 8
or 16 bars, 4/4: 16 eight-bar windows, all written by the model (no native fill). About one minute at 128 BPM. The b9
W table shows the 140-window form is unaffordable (T at 8 turns about 693 USD worst case). F16 at N = 3 has a
worst case W of roughly 15-20 USD per song for T and about 4 USD for P (interpolated from b9 section 5); W is a
reservation ceiling, and the per-song cap C may sit below it because the wire guard checks each request.

### 2.4 Primary outcome

**Y = first-attempt window acceptance share** of a song: windows whose first attempt (up to N calls) ended in an
accepted answer, divided by the 16 planned windows. Windows never reached (halt, cap stop) count as not accepted.
- Why first attempt: after 2 repairs acceptance is likely near 1 in every arm (ceiling); the first attempt is where
  in-attempt help acts. Final acceptance after repairs is reported descriptively.
- Unit: one brief; one value of Y per arm; paired differences d = Y_T - Y_P+.
- Provider-side stops (F9): a frozen classifier reads the wire log. Provider-side = transport error, timeout, HTTP
  overload or server error, `uncertain` request, spend refusal. Model-side = invalid answer, loop limit, refusal in
  content. A song halted provider-side is rerun once as the same cell (row, brief, seed, settings) as attempt 2,
  keeping the attempt-1 log, as the paid key-switch rule does. No request is ever resent inside a run. If attempt 2
  also halts provider-side, the song is scored as reached. The classifier is tested on planted logs before the pilot.

### 2.5 Guards and the zero-overlap check

Guards serve only key secondary S2 (whole-song acceptable). They are never a quality score.

- Source (F7): the newest metric guard list sealed before this design, named by NR2' with path and sha256. Each guard
  keeps its sealed band. No hand choice.
- Excluded by rule: any quantity that an offered tool, a P+ feedback turn or a repair turn returns. From the code that
  rules out at least note count and pitch range per track, key, tempo, meter, sections, chords and harmony labels,
  motif definitions, and every validator check (schema, track, tick range, pitch, velocity, duration, scope).
- **Zero-overlap check, two ways, both must report 0, on the exact study build:**
  1. Static: a mapping table from the tool code, tool by tool, listing every returned field and the catalog metric ids
     equal to or derived from it. Written by one person, checked by a second who did not choose guards. Any guard whose
     id or underlying quantity appears is removed.
  2. Dynamic: on 5 fixture songs (mock, 0 USD), call every offered tool and the P+ feedback path with the full range of
     arguments, collect every returned key and number, compute every candidate guard on the same fixtures, and flag a
     guard if its id or name appears in any returned key, or its value equals any returned number to 1e-9.
- If fewer than 3 guards survive, the fallback picker (blind to the tool list) chooses from the catalog by a written
  rule. The surviving list, both check outputs and the tool-text hashes are committed before the pilot.

### 2.6 Brief variety reaching the route

- **Grid (NR1'):** preset family (every preset the route accepts, equal weight), tonic (12) and mode (major, minor),
  tempo band (3 bands, value drawn inside), section pattern (4 fixed 32-bar patterns). Track count 4 and meter 4/4
  are fixed and stated. Briefs are drawn by a recorded RNG seed committed before the pilot; pilot briefs come from a
  separate stream. No free text is written by research (F20). Main set sealed at 1.3 x max n = 78; overlap audit
  against RC1, O, M3, T1/T1b/T2/RR, A5 and the tuning prompts reports 0. Seeds exclude 4, 5 and every RC1 or O seed.
  b14 should carry this as its protocol.
- **What engineering must change (FS-B+, with b9 C4):** `systemFor` (`rv:1691-1714`) builds every phrase from the
  request: length ("an original 32-bar, four-track <preset descriptor> piece"), key, tempo, meter, the track list,
  section labels and ticks from the time map, drums from the track role. Remove the literals "five-minute",
  "seven-track", "progressive trance", "D minor", "128 BPM". The T check-draft suffix (`rv:2079-2083`) is replaced by
  the 2.2 constants. Tool descriptions ("the song you are writing against") stay generic but are rechecked. Acceptance:
  (a) default run byte-identical to today; (b) a grep over every request of two planted briefs finds none of the five
  literals and finds the brief's key and tempo; (c) the F16 form yields 16 windows, 4 tracks, 32 bars, 0 notes outside
  their window, for every section pattern.

### 2.7 Naming

The T tools are `score_summary`, `score_sections`, `score_notes`, `score_harmony`, `score_motifs` and
`window_check_draft` with its metric part off. The code says these are harness tools with the same meaning as the
registry's score readers, because those address MCP file sessions and cannot read a draft branch (`rv:1721-1726`). So
the study says "read-only song tools", not "MCP tools". The paper may add one sentence: the same tool meanings are
offered over MCP elsewhere in the product; this study does not test the MCP transport.

### 2.8 Analysis (frozen in the protocol; oracle commit named)

- **Primary:** mean of d_i = Y_T,i - Y_P+,i over all n briefs, with a **paired Student t 95% interval** (n - 1 degrees
  of freedom). Sensitivity: brief-level percentile bootstrap, 10,000 resamples, seed fixed in the protocol; and the
  attempt-1 ITT version (F9).
- **Result categories (results text only, not the abstract):** above delta if the lower limit > 0.0625; below delta
  mirror; "within plus or minus delta" (equivalence) if the whole 95% interval lies inside (-0.0625, 0.0625);
  otherwise "unresolved". Using the 95% interval for equivalence is stricter than a 5% TOST; stated. No "lower" wording
  when provider-side stops explain the difference.
- **S1:** P+ vs P and T vs P on Y, same method, labelled as the decomposition.
- **S2:** whole-song acceptable (run ended normally, every window accepted after repairs, structure check, valid MIDI
  matching the recorded hash, every surviving guard in band), T vs P+. Interval: **Newcombe (1998) method 10 at 95%**:
  Wilson score limits for each margin without continuity correction, combined through phi whose numerator is
  max(eh - fg - n/2, 0) when eh > fg and eh - fg otherwise (rulings 36). Golden: (20, 12, 2, 16) gives 0.056156 to
  0.329207. **Method 8** (plain phi; 0.061805 to 0.324162 on that row) is shown beside it as sensitivity. The repo's
  function labelled method 10 is method 8 and is not used for the primary.
- **Descriptive only, no intervals:** final acceptance share, repair turns, calls, check calls, tool calls by tool,
  output tokens per window, cache tokens, cost per song with and without cache credit, cost per accepted window per
  arm, failures by window order and section, tool-call rate (including songs with no tool call, counted in T; L1),
  each guard value.
- **Abstract** cites the primary and S1, S2 only, as estimates with intervals.
- **Listening (optional, owner Q6):** one owner session, at most 60 minutes, blind, seeded, answer key outside the
  folder; part A labelled "conditional on both songs passing" with strata counts; never pooled, never in the abstract.

### 2.9 Sample size and cost

Half-width of the primary, h = t(0.975, n-1) x SD_d / sqrt(n); SD_d is a planning value until the pilot:

| SD_d | n = 40 | n = 50 | n = 60 |
|---|---|---|---|
| 0.10 | 0.032 | 0.028 | 0.026 |
| 0.15 | 0.048 | 0.043 | 0.039 |
| 0.20 | 0.064 | 0.057 | 0.052 |
| 0.25 | 0.080 | 0.071 | 0.065 |

n = 60 reaches h <= delta for SD_d up to about 0.24. n is capped at 60.

Per-song price (planning; code prices 4 and 20 USD per million input and output tokens, to be checked against the
published price at freeze). Mid assumptions: first input 5000 tokens (T adds 1200 for tool definitions), output 1200
per answer, each extra call adds the prior output plus about 300 returned tokens; calls per attempt P 1, P+ 1.5, T 2.5;
attempts per window 1.3, 1.2, 1.15. Mid per song: P 0.92, P+ 1.32, T 2.25 USD; triple 4.49. Low = 0.6 x mid, high =
2 x mid. Budget: 400 USD = 40 reserve (in-flight reservations and overruns, released if unused) + pilot (cap 50) + main
with 10% for provider-side reruns.

| Price | Pilot USD | Main room USD | USD per triple (P+ and T pair) incl. 10% | n fit, 3 arms | n fit, 2 arms | Planned spend at chosen n |
|---|---|---|---|---|---|---|
| low | 22.6 | 337.4 | 2.96 (2.36) | 114 | 143 | 3 arms, n 60: 200 |
| mid | 37.6 | 322.4 | 4.94 (3.93) | 65 | 82 | 3 arms, n 60: 334 |
| high | 50.0 (cap binds) | 310.0 | 9.88 (7.85) | 31 | 39 | 2 arms, n 39: 356 |

These replace v1's table (F22). The 0 USD Qwen pre-pilot (2.11) replaces the call and token assumptions before any
paid send; only Opus pricing of those counts is used, never Qwen outcomes.

### 2.10 Rows that block the paid pilot

Engineering (ids are the lead's allocation): MG-1078 and MG-1079 (dry run, share cap, no resend); **FS-A** (b9 C1-C3,
C9: W cells, real mock, `--song-cap-usd`, strict options); **FS-B** (C4, C5, C7: brief input, F16 form, `--tool-turns`,
matched prompts); **FS-B+** (2.6 systemFor and tool-text changes); **FS-C** (C6, C8: settings line, kept `.mid`,
result fields incl. cache tokens); **FS-D (new)**: the `plan_feedback` variant of 2.1, the `window_check_draft` metric
part off by a strict flag, `metrics_catalog` not offered, P+ in the C7 hash test, MG-1101 counted inside N; **NE5'**
(acceptance oracle for Y and S2, the provider-side classifier, goldens and planted failures); **NE6'** (order file with
Latin rotation, triple driver, rerun-once rule); **C10/NE7** qualification on mock and local Qwen for all three arms.
**ST-M10** (method-10 function with the rulings 36 goldens) blocks the analysis only.
Research: **NR1'** grid and draws; **NR2'** guard source and zero-overlap check; **NR3'** F16 rung frozen; **NR5'**
amendments A (release of F2, arm D) and B (this protocol) as in v1 section 8, with the triggers below.

### 2.11 Pre-pilot, pilot and funding triggers

- **Pre-pilot, 0 USD:** local Qwen, 6 dev briefs, all three arms on F16. The script prints only calls, tool calls and
  tokens per arm, priced at Opus rates. No acceptance value is shown.
- **Paid pilot, cap 50 USD:** 6 dev briefs x 3 arms, plus a same-brief, same-seed retest of P+ and T on 3 of them
  (24 songs). If the cap binds, the pilot stops; triggers use completed songs; fewer than 3 complete triples makes T1''
  unknown.
- **Triggers (script shows no per-arm mean and no sign):**
  - T1'' cost: c = 1.5 x the largest charged song per arm; n_fit3 >= 40, else n_fit2 (P+, T) >= 35, else release.
  - T2'' technical: at most 2 provider-side halts per arm after reruns; no unresolved `uncertain` request.
  - T3'' noise: pooled SD of the pilot paired differences (T-P+, P+-P) and the retest SD of P+ and T; n_needed =
    smallest n with expected h <= 0.0625 at 1.25 x the larger SD. Met if n_needed <= min(60, n_fit).
  - T4'' informative: at least 0.3 of the pilot T-P+ pairs have d not equal to 0 (shown as a count only).
  - T5'' readiness: every row in 2.10 recorded pass on the qualified release; grid sealed; overlap check 0.
  - Decision: all met, fund n = n_needed rounded up to a multiple of 5 (max 60). Unknown is not met. The owner accepts
    or releases. Only n and the two-arm fallback may change after the pilot (F23).

### 2.12 Scope statement (title and first abstract sentence)

"Do read-only song tools and an on-demand draft check change how often one model writes valid windows of short
four-track MIDI songs? An exploratory paired three-arm comparison of Claude [pinned id] at low effort on one route."
The paper states: one model, one route, one four-track template, low effort, one tool set; the outcome is validity
and tool-blind guards, not musical quality; under the project's no-participant rule no listener outcome is evidence;
the claim is the gap stated in b3, not a tool benefit beyond this setting.

## Part 3. Open questions for the owner

1. **Q1 label:** exploratory (default; intervals only) or confirmatory (directional hypothesis, alpha, power, outside
   registration such as OSF before the pilot, analysis code frozen by hash)?
2. **Q2 keys and budget:** new keys and activation of the 400 USD after the Dec 13 expiry.
3. **Q3 effort:** keep `low` (cheapest, a stated limit) or `medium` (closer to MG-375's effort-medium run; about
   halves n)?
4. **Q4 context:** `none` (tools add information, as shipped) or `chords` for all arms (tools add only reading notes
   and checking)?
5. **Q5 rerun-once:** may a song halted provider-side be rerun once as the same cell, as the key-switch rule allows?
   No request is resent inside a run.
6. **Q6 listening:** keep the optional owner session, labelled as in 2.8, or drop it?
7. **Q7 scope:** accept the narrow title and the one-minute four-track form as the price of fitting 400 USD?
8. **Q8 arms:** confirm three arms with the P+/T fallback, rather than two arms at larger n.
