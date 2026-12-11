# Idea inventory: resume file (research, Claude reader)

Owner 2026-12-11 14:16 EST (via PM, verbatim): "just launch a bunch of resumable readers and hit the limit now, do the samw with engineering, make sure all sessions are resumable after loggin out and resetting the limit. the sessions need to be able to restart".

Pin: f91f77541 (research-review-audit byte-identical to 456df5f31). Branch: research/paper. Session: research lead 11a82ecd.

## Where things are
- Manifests (order, path, blob): docs/lab/idea-inventory/manifests/<slice>.tsv. Briefs: manifests/brief-w4.md, brief-rr.md, brief-w3.md (each points to brief-base*.md), plus brief-resume.md (checkpoint rules).
- Outputs: docs/lab/idea-inventory/parts/<slice>/ (coverage.tsv, receipts.tsv, ideas.tsv, missing.md, checkpoint.txt).
- A slice is DONE when its part folder has a coverage row for every manifest path (read_in_full, or deferred: outcome-bearing until fill). Otherwise it is IN PROGRESS (if the folder exists) or NOT STARTED.
- The status of every slice is derived from git, not from this file: run the check below.

## Sealed so far (before 14:20 EST)
- a-e, w1, w2, overlap-001, exchange 2, rejected-with-authority: sealed.
- W3 (docs/lab/research-review-audit): slices 01-20 and w3-fix sealed; w3-fix2 (rev17-edits.json, rev17-findings.csv, rp-189/inventory.tsv in full) in progress.
- W4 (docs/lab/paper/evidence, option C): s01-s06, s08, s09, s12 sealed; s07, s10, s11, s13-s20 running at 14:22 EST; s21-s40 not started.
- Re-read (owner 14:12, 394 files credited "full" earlier): rr-s01..rr-s22 all running at 14:22 EST.

## Restart after the Thu 2026-12-17 02:00 EST reset
1. In C:/GIT/MidiGenesis/.claude/worktrees/research-paper: `git fetch origin && git status`; commit any uncommitted parts/ files (`git add docs/lab/idea-inventory/parts && git commit -m "idea inventory: checkpoint after reset" && git push origin research/paper`).
2. Status check: for each manifests/<slice>.tsv, compare its paths with parts/<slice>/coverage.tsv column 1; list slices with missing paths.
3. For each unfinished slice launch one reader agent: "Read docs/lab/idea-inventory/manifests/brief-<w4|rr|w3>.md and manifests/brief-resume.md and follow them. Work from C:/GIT/MidiGenesis/.claude/worktrees/research-paper. Slice manifest: manifests/<slice>.tsv. ID BLOCK: <block>." ID blocks: w4-sNN R-IDEA-2NN00..2NN99 (NN 01-40: 20100..24099); rr-sNN R-IDEA-3NN00..3NN99; w3-fix2 R-IDEA-13200..13299. The reader resumes from checkpoint.txt and re-reads a half-read file from line 1.
4. Restart the checkpoint loop (commit and push parts/ every 10 minutes) and commit each slice as it reports.
5. Then: re-read the 57 schema-only data files from W1/W2, the reconciliation pass (new columns on early parts), merged coverage/ideas/missing, final packet with the four counts; the outcome-deferred files only after the closeout fill.

## Agent ids
Agent ids do not survive a logout, so the restart never depends on them: it relaunches each unfinished slice from its manifest and checkpoint. While this session lives, the research lead resumes its own readers through SendMessage. A checkpoint loop commits and pushes parts/ every 10 minutes (from 14:22 EST), so at most about 10 minutes of reading is lost at a cut.

## Relaunch order after the reboot (owner 14:50 EST: reboot and reset the limit when it is hit)
When the owner says "resume" in the research session:
1. Read this file, then step 1-2 of the restart steps above (commit any leftovers, derive status from the manifests vs coverage.tsv).
2. Relaunch first the re-read slices rr-s01..rr-s22 that are not DONE (owner order 14:12: re-read before W4), oldest checkpoint first.
3. Then W4 slices not DONE, in number order (s15..s40), up to the agent count the window allows.
4. The closeout fill (fill-runbook.md; lead's per-key table at C:/GIT/MidiGenesis-tmp/s163-per-key-table.md, sums checked 2026-12-11): if its outputs are not committed, relaunch it with the same brief (follow fill-runbook.md; key-4 0.008977 is the row-175 orphan, sourced; open: ring gaps k2 11.906370, k3 1.793488, k4 1.843424, k5 4.608128 and research's +0.590420).
5. Restart the 10-minute checkpoint loop.

## Branch rule (owner, relayed by PM 2026-12-11 ~15:00 EST: "is all this review work off main? i dont want a bunch of extra artifacts and files on main to cleanup again", then "as recommended")
- The inventory stays on research/paper and is never merged into main. Main 485b9585b removed docs/lab/idea-inventory/ and docs/lab/engineering/idea-inventory/.
- Any merge of research/paper into main must exclude docs/lab/idea-inventory/ (after the merge: `git rm -r --cached docs/lab/idea-inventory` in the merge commit, or merge from a temp branch with the folder removed).
- Sealed batches for Codex go to branch review/discovery (the channel branch, which also holds the dialogue and both inventory folders), never to main. Sync: temp worktree on origin/review/discovery, `git checkout origin/research/paper -- docs/lab/idea-inventory`, commit, push, remove the worktree.

## Direct-read rule (PM 2026-12-11 ~15:15 EST, agreed with Codex in review/discovery §11.7.35-39)
A match against another source never closes a file (no "repeats fields read in X", sampled records, repeated-field substitution, template or field views of JSON/CSV). Only a direct line 1..end read of the file itself counts.
To do (also on restart if not done): scan every W3, W4, rr and earlier receipt for such methods; list those paths in docs/lab/idea-inventory/claude-direct-read-exceptions.tsv (path, part, receipt wording, status); re-read each one directly in a part folder parts/dr-NN/ with the usual four files. A file is closed only when its dr- receipt shows consecutive ranges 1..end.

## Ledger crosswalk (PM 2026-12-11 ~15:40 EST, Codex §11.7.40/41, reported as the owner's requirement)
Every finding gets three extra columns per manifests/brief-crosswalk.md: finding_key (path:lines:reader id), crosswalk (a:<id> verified scope+acceptance | b:<id>|new proposed | c none), decision_record. Readers launched after 15:40 add them; every earlier sealed part is backfilled in the reconciliation pass (one agent per ~5 parts, reading ledger.json and docs/lab/paper/ledger.json at the pin, no ledger edits, no allocation).

## Direct-read slices (15:50 EST)
123 exception files in manifests/dr-s01..dr-s31.tsv (brief manifests/brief-dr.md, ID block dr-sNN R-IDEA-4NN00..4NN99). dr-s01..s31 all launched (relaunch after the 12-11 weekly-limit reset; interrupted agents resumed by SendMessage with their saved context). Deferred outcome-bearing paths: claude-direct-read-deferred.tsv (110), read only after the fill.

ID note: rr-s22 used R-IDEA-32300..32307 past its block (no rr-s23 exists, so no clash); accepted as is.

Reconciliation to-do: MG-1111, 1118, 1119, 1130, 1161, 1185, 1195, 1200 are cited by inventory rows but not found in main, round8/integ or the RP ledger at crosswalk time (xw-01c); check origin/main HEAD before the packet.

## State at 17:10 EST 2026-12-11 (owner via PM ~16:45: "keep full speed, we'll reset the limit again")
- Done: W1-W4, rr-s01..s22, all 18 crosswalk batches (xw-01a..xw-17), closeout fill (bd38525d0, recheck e8ac18e6e, fixes 06a04906e).
- dr slices: all sealed except dr-s16 and dr-s22 (running; resume from their checkpoint.txt with brief-dr.md + brief-resume.md).
- dd slices (110 deferred files, brief-dd.md): sealed s32 s33 s34 s35 s40; running s36..s39, s41..s43 (resume from checkpoint.txt).
- Finish: run `bash docs/lab/idea-inventory/merge.sh` (writes merged/ideas.tsv and merged/coverage.tsv, prints the four counts and checks). Then completeness check (every manifest path has a coverage row in its own part), receipts scan for any holdout path (rulings section 38), missing.md and the four-count packet to the PM.
- Known: w3-s14 reused 25 earlier ids for re-examined ideas; count them as updates, not new ideas.

## State at ~18:05 EST 2026-12-11 (follow-on passes)
- c-subtype pass: first pass done (c-none 951, c-theme 477, c-research 451). The second pass, under PM 11.7.57 (RP-cited routes, falsifiable c-theme splits), is running in 6 sub-agents. Work files are in scratchpad/csub (outNN.v2.tsv, cpNN.txt); the resume state is merged/c-subtypes.checkpoint. To finish: join out00-05 to crows.tsv, add a DR-CNONE-<folder> record for each c-none folder, then write merged/c-subtypes.tsv and .md.
- a-recheck: 6 shard agents (merged/a-recheck/BRIEF.md, result-NN.tsv, checkpoint-NN.txt), giving two verdicts per row (scope, impl).
- Wave 017 reconciliation: merged/reconcile-wave017.*. Blind 40+40 audit packet: merged/audit-40x40/ (packet.md and key.tsv; the reviewer must never see key.tsv).
- CLI: C1 done (c1-report.md). C2 running (out/claude-code-arm/c2). The paired-rerun protocol is drafted; its inventory and samples are being built in docs/lab/claude-code-arm/paired/.
