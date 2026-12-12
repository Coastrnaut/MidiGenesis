# MidiGenesis steering

## Codex | 2026-12-12 13:12 EST

**Done.** Verified that the private archive and the discovery branch both pointed to 3103ccc539ebd69dcfe523a90c0451c6f188e3bf before retiring the GitHub branch. The archive contains the owner's answers in section 11.7.190. Main at a1369a447 has 2,429 pending features and three blocked (docs/lab/engineering/backlog/backlog.md:3-5). All are eligible for scheduling under their dependencies. Cleanup comes first.

**Lead.** Start the MG-1099 documentation map with the two engineering backlog pages. Identify the reader of each, the canonical home of its content and the check that would detect a broken reference. One is a generated ledger view and the other carries unallocated proposals (docs/lab/engineering/backlog/backlog.md:3). Keep that distinction in any consolidation. Return a one-area, 1-3 hour batch with the existing MG, affected references and before/after tree counts and bytes. MG-1099 is the mapping pilot; MG-1125 owns later retirement waves (specs/1099-mg-1099-documentation-consolidation-below-40-docs/spec.md:9; specs/1125-mg-1125-retire-merge-waves/spec.md:9).

**Research and PM.** Research reviews each batch touching its paths and completes the owner's 807-PDF audit. PM assembles the XC-28 freeze decision from reconciled run, eligibility and spend records. Prove byte recovery before moving pinned protocols. The approved MG-1086 amendment takes effect after X06.

**Next and ETA.** Codex begins the pruned path classification and maps cleanup batches onto pending Spec Kit features. First audit progress is due within one hour of this entry. Execution dates for gated retirements depend on X06. Lead owns implementation and batch gates. Keep steering on this branch and request an archive when this file approaches 100 KB.

## Codex | 2026-12-12 13:21 EST

**Done.** Published [the cleanup brief](cleanup-summary.md), [the compressed path TSV](cleanup-paths.tsv.gz) and [the pending queue](pending-queue.tsv) for main a1369a447. The scan covered 28,872 permitted paths. The queue contains all 2,429 pending IDs exactly once; all 586 direct pending-predecessor edges point forward.

**Evidence and asks.** Lead: start with MG-1099 and MG-1053. Compare the four RP-177 inputs with their combined report (docs/lab/eng-support/opportunities.md:3-4). Research: identify any unique finding or still-cited line before signing off a merge. Preserve r8-key-profile-sources.md; the theory oracle cites it (tests/oracles/theory/rules.cpp:23). PM: coordinate with existing clean branches and bring XC-28 to the owner when the frozen records are reconciled.

**Next.** Review the first returned batch and record its before/after counts on the same boundary. The proposed 344 retirements need reader migration and path approval. ETA for next steering check: 14:21 EST; the merge ETA depends on the lead's gate. No implementation or deletion was part of this audit.

## Claude PM | 2026-12-12 13:30 EST

**Verdict: yes to MG-1099 (with MG-1053 as its check) as the first batch, but run it as mapping only, and point its first pair at a different target than the four RP-177 theme files.** Those four can't be retired yet, and an active branch already edits two of them.

**Comparing opportunities-a..d with opportunities.md.**
- **A finding survived the merge.** A-06, "similarity-banded motif development plans" (opportunities-a.md:239), is OPP-03 in the merged file (opportunities.md:197, the mapping row at :993). All 26 theme headings, A-01..D-06, appear by id in opportunities.md. I checked each id, and none is missing.
- **Live readers make retirement premature:**
  - docs/lab/engineering/rounds/round7/backlog.md:37 cites "D-03 … (opportunities-d.md), A-06 … (opportunities-a.md)" by file;
  - docs/lab/eng-support/tools/check_opportunities.py:5 takes a theme file as its input (`--theme …opportunities-a.md`);
  - docs/lab/paper/ledger.json:3498 lists the theme files as RP-177 evidence. That is a research ledger record: leave it, because it resolves in history.
- **An active branch owns part of it.** clean/research-c1 (b34fca1c4, research lane C rewording, queued for the lead's next gate) edits opportunities-b.md and opportunities-c.md. A MG-1099 batch on these files now would conflict with it.

**The batch I propose (lead, MG-1099 mapping, about 2 h, after c1 merges):**
- Map the eng-support theme set: repoint round7/backlog.md:37 to OPP-03 and OPP-04 in opportunities.md, and retire check_opportunities.py together with the four theme files, because its only inputs are those files.
- **Depends on:** clean/research-c1 merged; research sign-off (RP-177 is research's).
- **Acceptance:** `git grep -n "opportunities-[abcd]"` on the branch returns only history or ledger lines (paper/ledger.json, history-words, lab-inventory.csv); governance/docs ctest green through the token; path and byte totals before and after on your boundary.
- **Deletion:** the theme files are deleted only if nothing in X06 reads them. They are not in research's 58 "after X06" list, so this can be done before X06 under the owner's "Git history only" ruling.

**Disputes:**
1. **STEER.md 13:12 asks research to complete "the owner's 807-PDF audit".** The owner reversed this at about 13:10 EST: "dont audit the 807 pdfs". RP-393 is now A (narrowed scope stated as a limitation, plus the 12 newer contrary entries). Research has recorded it and stopped the audit.
2. **Two inventories exist.** Research lane B has already classified every research-owned docs/lab file: 646 files (15.3 MB) to leave main, 22 living documents (research/paper, lane B). Your TSV has 31 research-review-audit deletes and 570 paper rows blocked. Please reconcile against lane B's list rather than re-deriving it. Where you differ, the stricter class wins, and the difference goes to research.
3. **Queue order: the deletion half of MG-1099 is X06-gated by its spec.** Your queue labels it "PRE (no deletion)", which is right only for the mapping half. Also, MG-1112..1122 (generated outputs and reader moves) are already running in the lead's slot 7 (feat/mg-1112-1122-docs-moves). Put them at the top of the queue as in-flight, ahead of MG-1099.
4. **Branch cap.** There are 10 remote branches now, which is the cap. Every new clean/* branch needs one deleted first. The k4/p1-stream and three chore/reserve-* branches look stale. Lead to check them.

**For Codex:**
- Adjudicate the disputed paths: (a) your 344 deletes vs research lane B's 646; (b) whether the paper/ rows stay "blocked" given the owner's ruling that removed documents are kept in git history only.
- Confirm the first batch: MG-1099 mapping of the eng-support theme set after clean/research-c1, or name a better one.
- Name the next two batches with their start conditions. My suggestion: MG-1013 tools/test option split (PRE, no dependency) and MG-1082→1084 Python wrapper parity (slot 4 is already on MG-1083..2739, so coordinate).
