# b178: H1 lock-block values, draft (design v6.9)

Doc-only, 2026-12-10 (EST), outcome-blind. Inputs read from git HEAD aae322e60 only: `b105/part-1-design-v6.9.md`
(READY per b175; pre-lock hash 97108322ee718e44eb3443ceb31164e6355f75b85350f99075154ddc0a65a124, re-checked here:
124,177 bytes, 0 CR), `b174-h1-registration-v6.md`, `b175-v6.9-readiness.md`, `b136-h1-literals.md` and the six
q9-q11 rule and case files. No run output, cells file, rulings file or MidiGenesis-out content read; nothing built,
run, sent, spent or committed. This is a worksheet, not the lock: nothing here fills the design, and no value below is
final until it is written into the lock block of the H1 commit (design §23a, lines 758-759: "at the H1 commit each
placeholder below is replaced by its value and nothing else in the hashed bytes changes").

## 1. The 24 lock fields

The lock block is design lines 762-784: 23 lines, 24 placeholders (the "model id" line holds two). "Known now" means
the value can be computed today from committed files; it must still be re-computed at the H1 commit. "Filled at H1"
means no value exists yet; no value is proposed for those.

| # | Field (design line) | Source rule (design line) | Value now, or how it is filled |
|---|---|---|---|
| 1 | manifest roots (L762) | §21 item 1, L565-568: manifest = all RC1 request-record files under the roots named at lock, mtime < T_cut, listed by the H1-hashed manifest script; no hand selection | Filled at H1 by research (the H1 lock committer) from the chosen RC1 request-record root folders. Not chosen yet; v6.9 names no root |
| 2 | T_cut (L763) | §21 item 1, L565-566 ("a cut-off T_cut already past at H1"); §25 Timing L903 (T_cut < H1 timestamp; every listed mtime < T_cut) | Filled at H1 by research: an EST time earlier than the H1 timestamp. Not chosen yet |
| 3 | manifest-script hash (L764) | §21 item 1, L567 (script hash in H1); §25 Timing L903 (manifest = output of that script over the roots) | Filled at H1: sha256 of the manifest script committed for H1. Script not written yet; v6.9 names no writer |
| 4 | extraction-script hash (L765) | §21 item 1, L570-577 (hash in H1 before it runs; EL runs it; RT PASS iff run script hash = H1 hash; reads only output_tokens, latency_ms, effort) | Filled at H1: sha256 of the extraction script committed for H1. Script not written yet |
| 5 | grammar hash (L766) | §3.1 L55-66 (frozen grammar, F0a-2; dev-stream rule); §23a Dev stream row L827; registration §15 item 1 ("written and hashed at lock ... no text exists yet") | Filled at H1: sha256 of the frozen brief grammar file. The grammar text does not exist yet |
| 6 | dev seed commitment hash (L767) | §3.1 L64-65 (H1 holds the dev-stream rule: count 8, grammar hash, writer DW, dev seed commitment hash); §23a L827 | Filled at H1: sha256 of the dev seed commitment. Who makes the commitment is not named in v6.9 (open, §2 item 6) |
| 7 | model id (L768, first placeholder) | §9 row 1 L163; §23 L6 L721-725 (newest Opus id in the provider's published models overview at the H1 time); OS-6 L804; §25 Timing L903 (equals the newest Opus id on the logged page) | Filled at H1 by research from the provider's models-overview page read at the H1 time. Not read now (no network use in this task) |
| 8 | models-overview page hash and EST time (L768, second placeholder) | §23 L6 L723 ("page hash logged beside it"); OS-6 L804 | Filled at H1 together with field 7: sha256 of the saved page and the EST read time |
| 9 | statistics reviewer session id (L769) | §22 L626-628; §23 L2 L706-714 (fresh independent Claude review session, no access to design writers, not the b113/b126 ST-note sessions: OS-3); §23b L854 (started after OS-5..9 words, before H1) | Filled at H1 from the ST session once started. Not started yet |
| 10 | statistics review file hash (L770) | §22 L629-636 (comments on §3-§18 and §21 with a research disposition each, one file committed in the H1 commit); OS-7 L805; §25 Timing L903 | Filled at H1: sha256 of that file's git blob in the H1 commit. File does not exist yet |
| 11 | custodian session id (L771) | §23 L3 L715-719 (fresh PM-started session for this job only); OS-5 L803; §23b L854 | Filled at H1 from the custodian session once the PM starts it. Not started yet |
| 12 | q9-rule hash (L772) | §6 L111-116 and §23a L759-760 ("sha256 of the git blob of each §6 file at the H1 commit") | Known now (HEAD blob, 15,836 bytes, 0 CR): `473dfbe7a8e62ef252178e310012cee71a9fe051f857a3b504c3ad64f4c559e1` |
| 13 | q9-cases hash (L773) | as row 12 | Known now (15,418 bytes, 0 CR): `c0aea65edc92352080a52e90148402dfce2847aa35ed958142d98dbe1cb3d1fe` |
| 14 | q10-rule hash (L774) | as row 12 | Known now (9,647 bytes, 0 CR): `01ad3410ab8058f9ff618e9e42df12848422c3bb3e2080fc192f0a021609cdf3` |
| 15 | q10-cases hash (L775) | as row 12 | Known now (10,192 bytes, 0 CR): `fdf8cb3a5a8de0cf87eca7506318e5df2fbd14e90db223363e20ce2da8107263` |
| 16 | q11-rule hash (L776) | as row 12 | Known now (11,651 bytes, 0 CR): `e11ad88baadd4e4548de24c03c923ef649cb4e0a7f51dbd7328e43658b8e15a5` |
| 17 | q11-cases hash (L777) | as row 12 | Known now (8,435 bytes, 0 CR): `3d8f29c9d6364c46ac1d249bfa8e1a868e4a54038b6f9e311cbe0a97bbd0b827` |
| 18 | OS-5 owner words (L778) | §23a L789-795 (whole line copied byte for byte from the owner-words record, begins `OS-5 =`); §25 Timing L903 | Known now (b136 18:49 block, line 69): `OS-5 = "Accept both (Rec.)" (asked with OS-7): Accept; recorded 2026-12-10 18:49 EST` |
| 19 | OS-6 owner words (L779) | as row 18 | Known now (b136 line 70): `OS-6 = "Accept (Rec.)": Accept; recorded 2026-12-10 18:49 EST` |
| 20 | OS-7 owner words (L780) | as row 18 | Known now (b136 line 71): `OS-7 = "Accept both (Rec.)" (asked with OS-5): Accept; recorded 2026-12-10 18:49 EST` |
| 21 | OS-8 owner words (L781) | as row 18 | Known now (b136 line 72): `OS-8 = "Accept both (Rec.)" (asked with OS-9, 34% vs 7.5% shown): Accept; recorded 2026-12-10 18:49 EST` |
| 22 | OS-9 owner words (L782) | as row 18 | Known now (b136 line 73): `OS-9 = "Accept both (Rec.)" (asked with OS-8, steer's values as minimums shown): Accept; recorded 2026-12-10 18:49 EST` |
| 23 | owner-words record (path and commit) (L783) | §23a L792 ("b136 or a later dated addendum"); §26 L928-929; §25 Timing L903 (named commit's timestamp < H1 timestamp) | Candidate now: `docs/lab/research-review-audit/agents-1210b/b136-h1-literals.md` at commit `0da9bbdac93c5c72815257733042b18239bcd638` (2026-12-10 18:49:23 EST; the last commit touching b136; the five lines above are present there and the HEAD blob is the same). The H1 committer confirms or names a later commit if b136 changes |
| 24 | H1 timestamp (EST) (L784) | §23a; §23b order L853-856; §25 Timing L902-903 (H1 < writer and DW first inputs; H1 < F0b-4 receipt; T_cut and owner-words commit < H1) | Filled at H1 by the H1 lock committer: the EST time of the H1 commit |

Checks for rows 12-22 as run here: the q9 hashes equal those stated in `q9-v3-changes.md` (b175 §2); each OS line
occurs once in b136 at HEAD and begins `OS-n =` for its own n (5 distinct lines).

## 2. Still missing for H1

1. Fields 1-4: the RC1 manifest roots and T_cut, the manifest script and the extraction script (written and committed
   before H1; T_cut already past at H1).
2. Field 5: the brief grammar (F0a-2) is not written.
3. Field 6: the dev seed commitment; v6.9 does not say who makes and holds it (open; not decided here).
4. Fields 7-8: the models-overview read at the H1 time.
5. Fields 9-10: the ST session, its pre-H1 review of §3-§18 and §21, and research's disposition of every comment, in one
   file in the H1 commit. A disposition that changes design text makes a new draft before H1 (§22 L633-634), which
   would change the pre-lock hash 97108322 and need a fresh non-writer check.
6. Field 11: the PM-started custodian session.
7. Field 24 and the lock commit itself: the H1 blob must differ from the last pre-lock commit (97108322) only in the 24
   values; 0 CR; exactly one `## Appendix Z (not hashed)` line; the H1 log line in the §23a form.
8. Rows 12-17 and 23 re-computed on the H1 commit (a change to any of the six files after H1 is a new design).

## 3. H1-record notes (b175 nits; no design change)

- **N1**: `q9-rule-v3.md` and `q9-cases-v3.md` say "aligned to design v6.8" / "decides Q9 for design v6.8". The H1
  record reads "design v6.8" in those two files as "the design that names this file (v6.9)": every cited section has the
  same number and, apart from the q9 file names and the added C52 sentence, the same text. Rewording waits for a later
  revision (it would change the hashes in rows 12-13).
- **N2**: `q9-v3-changes.md` gives the v6.8 H1 span as 129,251 bytes; that is the whole file size. The hashed span is
  122,211 bytes; its stated hash e90605ec... is correct for that span. Record-only.
- **N3**: the C52 builder condition (RA events 2-8 IOIs plus the repeat gap > 16 grid steps) lives in design §6
  (hashed, L117-119) and is included in `q9-cases-v3.md`'s builder rules by reference only; Q9R's C52 builder-log check
  (§25 b170-C52) enforces it.
