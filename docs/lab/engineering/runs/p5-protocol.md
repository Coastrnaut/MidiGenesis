# P5: cost + API pilot on key 5, optimised stream (protocol v1; fixed before the first send)

**READY FOR RESEARCH GO. One item open: the start-room floor in §4, which is for research to rule.**
The committed sha of this file and the deviation item text are filled in at commit time. The draft
`p5-protocol-draft.md` is unchanged. `p5-stream.patch` (its own stream p5) is kept as an unused alternative; there is
no patch and no build on this route.

**Label:** "P5 cost pilot, exploratory, not evidence". It records cost and process outcomes only. It is never pooled,
never counted in any study's n and never compared between arms. It is pricing input for F0b-4 only (per-song token and
cost distributions, C, U, W). The costs come from the optimised build, not the frozen one (§82). Nothing from P5 tunes
prompts, tools, ceilings, repair rules or the endpoint.

**Approvals (verbatim, EST):**
- Owner, PM session ~13:20: "use key 5 to run a five dollar pilot, we need the steering get development and all branches consolidated so we start gaating again"; 13:21: "Cost + API check (Rec.)" and "Now, beside the runs (Rec.)".
- Owner, PM session 13:30: "Optimised build, key 5 (Rec.)".
- Owner, PM session 17:41: "GO on P5, then P2 (Rec.)" (rulings §104; the §99(b) GO conditions apply).
- **Deviation item:** 56.
- **Research rulings:** §80, §82 (and its addendum), §84, §86, §99(b), §104 (research/paper f04fdd5d5). §99(b): "Same ledger as O is accepted under §82: sequential, never concurrent writes, with its own log and a before/after S per row."

## 1. Build, stream and ledger

- **Binary:** the O binary from its existing copy location:
  `C:/GIT/MidiGenesis-out/reserve-build/v2-tools-off-65bcd68d7/release/mg_qt_tests.exe`. This is "optimised build v2
  65bcd68d7", sha256 128b46a988a372cc3d58cbd9088985dab2506da86b179fd71449cd4500ed1dfa (o-run.sh BINSHA and O-run.log).
  The driver checks the sha256 at the start and before every row, and logs it on every row. The binary never runs from
  a gate, a slot or the frozen bin-root.
- **Stream and ledger:** `--share optimised --stream optimised --keys key-5` is O's existing ledger,
  `<studio>/optimised/keyring-ledger.json`. O's cap file stays as it is (300.00), and the driver neither changes it nor
  reads it as P5's bound.
- **Writes are sequential.** P5's first send needs O's ENDED mark. O-run.log line 1024 reads: "2026-12-10 15:51:05 EST
  O rows 1..80 END: songs 80, rc 3 stops 15, optimised spent 48.677600". Before every row the driver checks that no
  other mg_qt_tests process is running from this binary path. P2 starts only after P5's ENDED mark.
- **Own booking line:** P5 has its own log, its own P5- prefix and its own record line. The line is S at P5's end minus
  S0, with S read before and after each row.

## 2. MG-1101 probe

**The probe is "not run (no entry point in any built binary)". This is a process fact, not a choice.**
- MG-1101 is on round8/integ-next (f9d2b7633, merged by 9abd17afc). Its ledger state is pending.
- No built binary contains it: not 65bcd68d7, 0a05f7f21, main or the frozen 3190b5597.
- On integ-next, the option is on only in `studio role` (mock and replay providers only) and in the scripted
  tool-safety probe. No paid path turns it on.
- Its 0.01 USD stays inside the 5.00 and is held unspent (the 4.99 send ceiling below).

## 3. Briefs, arms, order

- **Briefs:** 3 dev briefs from the MG-659 fixture set (repo 695dcc6a7). The brief text is every line after line 1.
  - `tests/fixtures/r6/main/briefs/main-01.md`, sha256 1fd725861729844728cb191d0e3911d6b21b1cde525d1ed4770174cdca1479e6
  - `tests/fixtures/r6/main/briefs/main-10.md`, sha256 1a37b533241a64915adb746de12e2fc2eb966fb4dc53827331969b658b6d4cc0
  - `tests/fixtures/r6/main/briefs/main-16.md`, sha256 aa31c3b6abb6aa4a718415c0a622187aa41ddfe787d5e2bf9bbf309d4f9ab5da

  None comes from the sealed holdout, the 30 tuning prompts, an RC1 or registered list, the O/P1/P2 pools or the
  400 USD study.
- **Arms:** T is arm O (`--role-tool-turns 32`) and N is arm O-min (`--role-tools off`). Seed 1.
- **Order:** `C:/GIT/MidiGenesis-tmp/p5-order.txt` (LF), sha256
  f2b3e1f1ab5cafef805bb0cb046411e56db6402441cdfac9f9b1aeeea02c140c. Rows:
  1 main-01 T, 2 main-01 N, 3 main-10 N, 4 main-10 T, 5 main-16 T, 6 main-16 N.
- **Size:** 6 rows, cut by the cap. O's process figures were T mean 0.98 (max 1.36) and N mean 0.24 (max 0.46), so the
  expected spend is about 3.7 and the worst about 5.5. Row 6 may therefore end "not run (funds)".

## 4. Commands, cap, stops

**Environment:** `EXE` as in §1. `OPT="$LOCALAPPDATA/MidiGenesis/MidiGenesis Studio/optimised/keyring-ledger.json"`.
`REPO=C:/GIT/MidiGenesis/.claude/worktrees/freeze-mg769` (o-run.sh's). `PATH` includes `/c/Qt/6.11.1/msvc2022_64/bin`,
`QT_QPA_PLATFORM=offscreen`, and every command runs with stdin `</dev/null`.

- **S:** `"$EXE" real_validation spend-total --key-ring-ledger "$OPT" --out <state>/before-N.json` gives
  `shares.optimised.spent_usd`. The active key must be `key-5`.
  - S0 is S at P5's first row, expected 48.677600. Any other value stops the lane (another writer).
  - After each row, the same command writes `after-N.json`, and charged = S2 − S.
- **Dry run (no send):**
  `"$EXE" real_validation aisong COMMON AOPT --brief "TEXT" --cap <S0+4.99> --dry-run yes --out <state>/dry-N` gives W
  from `run worst_usd`.
- **Per-row cap:**
  - ROOM = 4.99 − (S − S0). The 5.00 sits on top of O's 48.677600, and 0.01 is held for the probe.
  - C = S + min(W, ROOM). The send ceiling is therefore S0 + 4.99 = 53.667600 in absolute ledger terms.
  - The binary reserves each request's worst case before sending, so no send can pass C.
  - O's W was 48.65 for T and 18.17 for N, so W never fits 5.00 whole. That is why min(W, ROOM) is used.
- **Start floor (OPEN, research's ruling):** a T row starts only if ROOM ≥ 1.50, and an N row only if ROOM ≥ 0.50. These
  are O's per-row maxima rounded up, taken as process facts. Otherwise that row and every later row are "not run (funds)".
- **Send:**

  ```
  "$EXE" real_validation aisong --provider claude --model claude-opus-5-5 --share optimised --stream optimised --keys key-5 --cap C --effort high --timeout 600 --repo $REPO --seed 1 --brief-id ID --brief "TEXT" --duration 180 --aisong-repairs 5 --role-max-tokens 4096 --session-output-tokens 65536 AOPT --checkpoint <f>/checkpoint.jsonl --keep-copy <P5>/songs --out <f> --work <f>-work
  ```

  This is o-run.sh's COMMON + AOPT exactly; only the cap, brief, seed and paths differ. `fullsong --dry-run` and
  `--mock` are never used as probes.
- **Stops:**
  - **Spend refusal on key 5** ("reached your specified API usage limits", "credit balance is too low" or another
    billing refusal): the lane stops at once. Key 5 is P5's last key, so there is no key switch. The refused cell is
    kept and reruns only as the same cell on a later approved key (zero answered calls: an attempt-2 folder).
  - **429:** operational, never a spend refusal and never a key switch. With no answered call and nothing uncertain, the
    driver waits 60 s and redoes the same cell from its dry-run gate, at most 3 times.
  - **Uncertain, dispatched-without-result or a cap refusal:** stop and never resend. A cap refusal on the last
    fundable row is logged as the planned end.
  - **rc 3:** logged; the driver moves to the next row.
  - **A row charging over 2.50:** pauses the lane until research writes `<P5>/P5-GO-<row>`.
- **Windows:**
  - One row at a time.
  - The PAUSE marker `C:/GIT/MidiGenesis-out/PAUSE` is checked at every row boundary, and "paused" is logged.
  - P5 never runs in the quiet window, and no row starts after Sat 12-12 22:30 EST.

## 5. Outputs

- **Run folder:** `C:/GIT/MidiGenesis-out/midi-production/P5/`, P5- prefix, holding:
  - `songs/`: each song as .mid with its sha256;
  - `state/`;
  - `index.csv`: row, arm, brief id, brief sha256, seed, build sha, binary sha256, key, S, W, ROOM, C, charged, minutes,
    rc, input/output/cache tokens, request and tool-call counts, repairs, .mid sha256;
  - `P5-run.log`: process fields only, times by plain `date` in EST.

  Only paths and hashes are committed.
- **Recorded:** cost and process fields only (§80.5). No musical metric is computed, read or compared.
- **End:**
  - P5's ENDED mark, then its reconciliation line: S0, the final S, P5's spend, and "MG-1101 probe not run (no entry
    point in any built binary), 0.01 held". Both come before P2's first send.
  - Key 5's release facts (§84) count O, P5 and P2 together on the optimised ledger.

## Amendments (append-only)
- (none)
