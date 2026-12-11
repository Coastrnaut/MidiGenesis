# B10. Draft section for docs/lab/songwriter-guide.md: "How to make the best MIDI files"

Status: first draft, 2026-12-10. Doc-only. Not yet in the guide. Protocol O amendment O3 item 5
(`docs/lab/research-review-audit/midi-frozen-vs-optimised-draft.md`) says this section goes into the guide after the
MIDI lane ends. Each recommendation is tied to its record and marked exploratory. It is finalised once T1b, T2, RR, O and
O-min have reported.

Sources read (research/paper): `docs/lab/songwriter-guide.md`; `agents-1210b/b6-plan-token-failures.md`;
`steer13/s2-midi-lane.md`; `steer13/s6-product-direction.md`; `midi-lane-studies-protocol.md` (T1, T2, A1-A8);
`midi-frozen-vs-optimised-draft.md` (protocol O, O1-O6); `songwriter-guide-review.md` and `songwriter-guide-edits.md`.
No run folder, brief text, MGL, song or metric value was opened for this draft.

Status labels used below:
- **process evidence**: completion, failures, cost or time from the MIDI lane records. Exploratory, MIDI lane, not
  evidence of record. It says what finished and what it cost, never how good a song is.
- **design rule**: taken from the product docs or the owner's rules. Not measured.
- **open (waiting on T1b/T2/RR/O)**: no answer yet. The named study is the one that will give it.

---

## Draft text for the guide

## How to make the best MIDI files (exploratory)

These notes come from the paid MIDI lane runs of 2026-12-09 and 2026-12-10 (frozen build 3190b5597, `aisong`, newest
Opus). They are exploratory. They tell you which settings finish songs and what they cost. They do not tell you which
songs sound better. Nobody has listened to the lane's songs yet. Metrics are guards, not goals.

### 1. Effort and token settings

| Recommendation | Evidence | Status |
|---|---|---|
| Expect about 1 in 4 songs to stop at the plan step with the default plan limit (8192 output tokens) at effort high. In the lane, 32 of 136 attempts stopped there. | b6 §1-2; s2 §1 | process evidence |
| A stopped plan is not repaired and not resent. The song ends. You start again yourself if you want to. | b6 §1, §8.3; s2 §1 ("not resent") | process evidence |
| Raising `--plan-max-tokens` alone does not work on the frozen build. `--max-tokens` must be raised with it, and that also raises the worst-case cost check for every role call. At 16000 the check rose from 46.70 to 71.41 USD per song and the song was refused before anything was sent. | b6 §7; s2 §2 (plan16k) | process evidence |
| A longer plan limit (about 16000) is the likely fix for most plan stops. Every completed plan fitted in 8149 tokens. Until that is tested, treat it as a guess. | b6 §3, §6, §8.2 | open (waiting on plan16k M6a/M6b and O) |
| Effort high versus medium: a medium-effort run had no plan stops, and the M batches at high had many. Effort may matter. This was never compared directly. | s2 §3.1 | open (not in any frozen study yet) |
| Longer role answers (1500 instead of 400 tokens) and more role turns (8 instead of 4). In the traces, most cut role answers stopped at 400 tokens in the middle of a tool call. Whether 1500 helps is the T2 question. | s2 §3.3; protocol T2, A4-A7 | open (waiting on T2) |
| The "most generous" settings (maximum tokens, 32 tool turns, 5 repairs) on the optimised build. Whether they finish more songs than the frozen defaults is the O question. | protocol O §5, O1, O2 | open (waiting on O) |

### 2. Writing the brief

| Recommendation | Evidence | Status |
|---|---|---|
| Plan stops follow the brief, not the seed, the time or the key. Five briefs gave 26 of the 32 stops. Two briefs stopped 7 times out of 7. The other 15 briefs stopped 6 times in 101 tries. | b6 §2, §4 | process evidence |
| If a brief stops at the plan step twice, more seeds will not help. Do not spend more on it at the same settings. Shorten or split the brief, or wait for a longer plan limit. | b6 §2, §8.6; s2 §3.1 | process evidence (stop rule); open (which brief changes help) |
| The length of your brief did not explain the stops. The plan request was about the same size (about 5110-5130 input tokens) for every brief. What differed was how long a plan the model wrote back. | b6 §3 | process evidence |
| A brief that asks for a lot of distinct parts or sections is a reasonable suspect for long plans. This has not been tested; the lane did not vary brief wording. | none (inference from b6 §2) | open (no study planned yet) |
| Keep briefs free of artist and song names. No imitation of artists, no copied songs. | CLAUDE.md hard rules; protocol A3 | design rule |

### 3. When a song fails at the plan step

| Recommendation | Evidence | Status |
|---|---|---|
| Read the plan status first. `plan provider_failed` with one call and one max_tokens stop means the plan ran out of room (about 0.18 USD lost). `plan refused` with two calls means the plan stayed invalid after one repair (about 0.27-0.30 USD lost). | s2 §1; b6 §1, §5 | process evidence |
| The same "ran out of room" stop is logged under two codes: `provider.max_tokens` and `response.truncated`. Treat both as the plan-length stop. | b6 §1, §8.5 | process evidence |
| For a plan-length stop: do not rerun at the same settings. Change the brief or wait for a longer plan limit. | b6 §8.6 | process evidence |
| For a refused plan: one try again with a new seed is reasonable. Refusals were rare (5 of 136) and spread over four briefs. One repair turn already rescued 17 of 22 invalid first plans. | b6 §2, §8.4; s2 §3.2 | process evidence |
| A validator loop (the plan is checked and fixed in a tool loop) may finish more plans. On the bench, the tool arm finished 54 of 60 plans against 35 of 60 without tools, at about twice the cost per finished plan. That is a bench result, not an `aisong` result. | s2 §2 (T1, t1-report.md) | process evidence (bench only); open for full songs |
| Nothing is ever resent on its own. A failed or uncertain request stays failed until you start it again. | CLAUDE.md offline default; songwriter guide "Routes and rules" | design rule |

### 4. Tools or plan only

| Recommendation | Evidence | Status |
|---|---|---|
| Tool loops have a call limit. When a loop reaches it, the attempt stops with `tool.loop_limit`. That is a failed attempt, not a sign that tools help or hurt. | songwriter guide "Tool budget"; s2 §2 (5 of 60 tools cells at limit 6) | process evidence |
| On the bench, tools finished more plans than plan-only (+0.317 paired, 90% interval 0.208 to 0.420), and limit 6 was still too low. | s2 §2 (T1 frozen verdict "limit 6 still binding") | process evidence (bench only) |
| Whether a tool limit of 12 instead of 6 removes the loop-limit stops. | T1b protocol; s2 §2 | open (waiting on T1b) |
| Whether full songs come out better with tools on or off. O-min (tools off, or 2 turns) beside O (32 turns) gives a first look. The real test is the planned 400 USD study. | protocol O5, O6 | open (waiting on O and O-min) |
| Tools offered to in-app roles are read, analyse and propose only. Every change is a staged proposal you approve. | songwriter guide "Routes and rules"; CLAUDE.md Round 3 rules | design rule |

### 5. What it costs

| Recommendation | Evidence | Status |
|---|---|---|
| A finished song on the frozen build cost about 0.70 USD (mean of 99 songs, 0.55-0.91) and took about 1-2 minutes. | s2 §3.4; b6 §5 | process evidence |
| Counting the failed tries, it was about 0.77 USD per finished song. Failed tries used about 10% of the money. | b6 §5 | process evidence |
| The worst-case figure the dry run shows is far higher: 46.70 USD per song at the default limit and 71.41 at 16000, about 67 times the actual cost. The cap you set must cover that worst case, or the song is refused before it is sent. | s2 §2, §3.4; b6 §7 | process evidence |
| The optimised settings will cost more per song. By how much is not known yet. | protocol O §5, O2 (300 USD lane cap) | open (waiting on O and T2) |
| Never run a paid song without a spend cap you have approved. | songwriter guide "Spend"; CLAUDE.md offline default | design rule |

### 6. Checking the result

| Recommendation | Evidence | Status |
|---|---|---|
| "Committed" means the song finished and was saved. It does not mean it is good. | b6 §1; protocol O §5 (primary is completion only) | process evidence |
| Run the guards (`analyze`, `hardGatePassed`, register collisions, melody chord fit) to catch broken songs. Guards find problems. They do not rank songs. Do not pick a song because its score is higher. | songwriter guide "The loop" and "Known measurement traps"; protocol O3 item 2 | design rule |
| Listen yourself. Only a person can judge how a song sounds. The owner's blind A/B of frozen against optimised songs is planned as one listener's preferences, not as a general result. | protocol O4; songwriter guide step 5 | open (waiting on O and the owner's listening session) |
| Keep every song as a .mid with its hash. Never overwrite a song. | protocol O3 (last line); A3 | design rule |

### 7. Handing off to a DAW

| Recommendation | Evidence | Status |
|---|---|---|
| The .mid files are standard MIDI files. Import them into your DAW as usual. | s6 §2 (Ableton wording, OPP-04) | design rule |
| Ableton Live: the files follow Ableton's documented import rules, but they have not been tested in Live. Do not read this guide as saying they were. | s6 §2 | design rule |
| REAPER is the automated check host. A script imports each file and reads the notes back, and a C++ checker compares them with the original. No manual DAW step is part of the workflow. | s6 §2 ("What exists") | design rule |
| The full scripted REAPER round trip (import, edit, read back) is not finished. It needs a sandbox profile first, and export has no script API. Until then, say "notes read back in REAPER", not "survives a DAW export". | s6 §2 ("What still blocks"), MG-1090 Part B | open (Round 8, MG-1088..1091) |
| A REAPER render made with ReaSynth is for checking notes and timing only. It is not a listening result. | s6 §2 | design rule |

---

## Notes for finalising (not for the guide)

- Fill each "open" row from: plan16k M6a/M6b (plan length needed per brief), T1b (tool limit 12), T2 (role tokens and
  turns, reserve build 8555d5e46), O (paired completion F vs O, O1 provider max-tokens rate per arm), O-min (tools off
  or 2 turns), RR (replication; it may change none of these rows), and the owner's O4 listening counts.
- Rows from O3 item 3 (which setting a completed O song actually used: longer plan, repair, more turns) should replace
  the guesses in sections 1 and 3.
- Keep the label "exploratory, MIDI lane, not evidence of record" on the section, and keep every number with its n.
- The brief ids (gospel-1, funk-1 and so on) are left out of the guide text on purpose. They are lane-internal labels;
  the guide states the pattern and its counts only.
- The "effort high vs medium" row rests on a cross-run contrast (stage-2 traces vs M batches). It must stay "open"
  unless a direct comparison is run.
- s6 §4.1 quotes the dry-run overstatement as about 20x (against 0.14-0.67 charged); s2 and b6 give about 67x
  (46.70 against the 0.696 mean). The draft uses the s2/b6 figures. Reconcile before finalising.
