# Loop u: design and registration of the 400 USD study

Items: RP-190, 196-206, 266, 306, 752. Results per item are in `rp-loop-u.tsv`. Product code read: origin/main 4ed0625108.
Paper texts read at cebf57e1d4 (`research/paper` has moved on since; the sentences below were compared again only where
stated). **Everything here is by reading. No build, test, product program or model call was run.**

Results: 11 covered (all wait with the parked study), 2 met, 2 not worth it.

## The shared question: what of the study design still matters?

**The study is parked by the owner.** On 2026-12-11 at 16:38 EST the owner said "no, the next study waits"
(`docs/lab/paper/v2/closing-records-2026-12-12.md:26`), and the experiment programme ended on 2026-12-12. Nothing was
locked, registered or run. The manuscript already says this correctly.

- **Keep, as the place to restart:** design v7.1 (`agents-1210b/b105/part-1-design-v7.1.md`), its Q3/Q6 ruling
  (`part-1-v7.1-q3-q6-ruling.md`, which must go into the next version), registration draft v8
  (`b195-h1-registration-v8.md`), the readiness check (`b197-v7.1-readiness.md`), the newest Q9, Q10 and Q11 rule files,
  and the start steps in `h1-staging/`.
- **History only:** designs up to v6.9 and v7.0, the F1/F2 families and the triggers T1-T6 for this question.
- **Useful without the study:** the spending safeguards in the product, which are built, and honest wording about what
  was not done.
- **A restart needs:** the owner's yes; today's model id and prices, because the design ends if the price changes after
  the price receipt; a new budget file and key, because the built-in end date has passed; separate statistics and
  red-team readers; and both hashes on a public dated registry before the first paid pilot call.

No owner question comes from this group. The study stays parked until the owner raises it.

## Real gaps

1. **The "Claude keys" window describes the finished experiment programme, not the person's own use.** It says "Paid
   dispatch stops at 2026-12-12 23:59 EST" and shows a fixed combined cap (`src/gui/keys_panel.cpp:128-134`,
   `include/midigenesis/ai/key_ring.h:39-40`). That date has passed. The `studio keys caps` refusal says the cap "is fixed
   by the owner" (`src/cli/studio/studio_keys.cpp:192-194`). The studio's own requests never use these keys: the only code
   that hands the key ring to a provider is the validation tool (`tests/tools/real_validation.cpp:3308`). So a person can add
   a key there, set a cap and get no effect, and nothing says so. MG-872 is recorded pass.
2. **The mock rehearsal registered for the paid run was not completed, and no paper says so** (RP-266). The registered text
   (`docs/lab/paper/v2/rp031-protocol.md`, section 8) asks for five mock checks on the frozen build before any real call.
   An attempt on 2026-12-09 at 15:00 EST completed no mock song. At 16:27 only no-send price checks ran. The risk was small:
   in the gate run whose log ends at 17:19 EST, tests of the same `real_validation.cpp` passed for the cap refusal, for no
   resend and for the announced key change. The first paid call came at about 17:34. That was a different build, and it is
   not one mock brief per arm. Text in W1.
3. **The study page sends readers to the old design** (W2, W3).

## Engineering task

**E1 (no owning id found; nearest: MG-1301 AC-2 and AC-3, MG-2740, all pending).** In the Claude keys window and
`studio keys`:

- remove the past end date and the words "fixed by the owner" from what a person reads;
- say plainly which program uses these keys, or let the studio use them (MG-1301 AC-2 covers only `connect`).

Acceptance: a test opens the window with a clock after 2026-12-13 and finds no end date and no owner wording; the window
names the program that uses the keys. Planted fault: put the date back, and the test fails. The refusal after the end date
stays for validation runs without a budget file, because it stops an unplanned paid run.

**Note, no new task.** MG-1079 is recorded pass, but T023 of its amendment 003 is still unticked
(`specs/1079-mg-1079-share-cap-durable-reserve/amendments/003/tasks.md:133`), and the ledger note says pass is held by it.
Either record the run or write down why it is not needed.

## Wrong or missing sentences (exact text for the lead)

**W1. `docs/lab/paper/v2/rp031-report-v2.md:232`.**
Old: "Step 0 (16:27 EST) was no-send checks and is not listed."
New: "Step 0 (16:27 EST) was no-send checks and is not listed. The mock rehearsal registered in protocol section 8 was not
completed: no record shows a mock brief per arm, a cap stop, an uncertain request or a key change on the frozen build.
Tests of the same tool source had passed for the cap stop, the missing resend and the key change before the first paid
call."

The manuscript needs one sentence too. After "arm C admitted on measured cost, and the model pinned by id." (section 4.5;
line 599 at efe154ec67) add: "The mock rehearsal registered for this run was not completed; only no-send checks and tests
of the same tool source came before the first paid call." The deviations file is append-only and belongs to the lead: it
has no item for this either.

**W2. `docs/lab/paper/candidate-studies.md:44-45`** (still the same at efe154ec67).
Old: "No RC1 result is stated or predicted here. There are none yet."
New: "RC1 ended on 2026-12-12. This file cites its measured costs (section 1.1.1) and, where a dated note says so, single
exploratory results. It predicts none."

After the status paragraph (line 6) add: "**2026-12-22:** the current study design is v7.1
(`../research-review-audit/agents-1210b/b105/part-1-design-v7.1.md`) with its Q3/Q6 ruling. It asks the CS-12 question. The
owner put the study on hold on 2026-12-11, and nothing was registered or run. The designs below are kept as history."

**W3. `docs/lab/paper/README.md:6`.**
Old: "A later study, designed in [candidate-studies.md](candidate-studies.md), is the only route"
New: "A later study, now on hold (current design: v7.1, see manuscript section 10.3; earlier candidates:
[candidate-studies.md](candidate-studies.md)), is the only route"

## Run protocols

None. RP-266 cannot be repaired by a run, because the rehearsal had to come before the paid run.

## What was not checked

- Whether the spending tests pass today; only the saved gate log was read.
- Which program version made the files in the mock attempt folder; the files read do not say.
- The 33 open blocker and major rows of RP-196 were counted from its status file, not judged again on v7.1.
- Whether the Q9-Q11 rules give the right answer on their own cases.
- Whether v7.1 is still sound as statistics. No independent statistics reader has seen it.
- The Keys window was read in code, not opened.

**Search words in the engineering ledger:** outage, deviation log, status feed, planted incident, statistics review,
timestamped, quiet window, budget profile, hard stop, end date, key ring, keyring, keys panel, spend route.
