# b178 v2: H1 lock-block values, worksheet (design v6.9)

Doc-only, 2026-12-10 (EST), outcome-blind. Written by a new writer (not the writer of `h1-lock-values-draft.md`) to
fix every item of `b183-h1-worksheet-check.md` (rulings §130). `h1-lock-values-draft.md` is not edited and is
superseded by this file. Inputs read from git HEAD 7f0d55d17: `b105/part-1-design-v6.9.md`, `b183-h1-worksheet-check.md`,
`b178/h1-lock-values-draft.md`, `q9-q11/q9-rule-v3.md`, and rulings-2026-12-10.md §130 only. `git diff 430ab711d HEAD`
is empty for the design, b136, the q9-q11 folder and b178, so b183's checks hold at this HEAD. No run output, cells
file or MidiGenesis-out content read; nothing built, run, sent, spent or committed.

Pre-lock hash of v6.9, recomputed here: `97108322ee718e44eb3443ceb31164e6355f75b85350f99075154ddc0a65a124`. This is the
sha256 of the **hashed span** (bytes [0, start of the line `## Appendix Z (not hashed)`), §23a L740-744), which is
124,177 bytes; the whole file is 131,526 bytes; 0 CR; the heading line occurs once (L939).

This is a worksheet, not the lock. Nothing here fills the design, and no value below is final until it is written into
the lock block of the H1 commit (§23a L758-759: "at the H1 commit each placeholder below is replaced by its value and
nothing else in the hashed bytes changes").

**Who fills a field.** A row names an owner or maker only where a design line names one, and cites that line. Where
v6.9 names nobody, the row says so. Three of these are the design gaps opened in rulings §130 (G-1 grammar writer, G-2
statistics-reviewer session starter, G-3 dev seed commitment); the others (H1 commit maker, manifest-script writer,
model-id reader) are flagged by b183 (4.2, 4.3, 4.5) and carry no G number in §130. No owner is proposed for any of
them here.

## 1. The 24 lock fields

The lock block is design lines 762-784: 23 lines, 24 placeholders (the L768 "model id" line holds two). "Known now"
means the value can be computed today from committed files; it must still be recomputed on the H1 commit. "Filled at
H1" means no value exists yet; none is proposed.

| # | Field (design line) | Source rule (design line) | Value now, or how it is filled; who (design line) |
|---|---|---|---|
| 1 | manifest roots (L762) | §21 item 1, L565-568: manifest = all RC1 request-record files under the roots named at lock, mtime < T_cut, listed by the H1-hashed manifest script; no hand selection | Filled at H1. Fixed by research: §23a G1 row L811 ("profile rule §21 item 1 incl. manifest roots, T_cut ...", "Fixed by" = research). Who writes the value into the H1 commit: not named in v6.9 (b183 4.2; no G number in §130). Roots not chosen yet; v6.9 names no root |
| 2 | T_cut (L763) | §21 item 1, L565-566 ("a cut-off T_cut already past at H1"); §25 Timing L903 (T_cut < H1 timestamp; every listed mtime < T_cut) | Filled at H1: an EST time earlier than the H1 timestamp. Fixed by research (L811). Not chosen yet |
| 3 | manifest-script hash (L764) | §21 item 1, L567 (script hash in H1); §25 Timing L903 (manifest = output of that script over the roots) | Filled at H1: sha256 of the manifest script. Writer: not named in v6.9; L567 is the only line on the script (b183 4.5; no G number in §130). Script not written yet |
| 4 | extraction-script hash (L765) | §21 item 1, L570-578 (hash in H1 before it runs; EL runs it; reads only output_tokens, latency_ms, effort; RT PASS iff run script hash = H1 hash, fields read = {output_tokens, latency_ms, effort}, manifest hash and T_cut equal to the log, 0 status, Q, lane or arm fields read, extractor not a design author, paths 16/16/8 per arm) | Filled at H1: sha256 of the extraction script. **Writer: EL** (§20 L552: "G1 profile extraction script (§21 item 1) by EL"); EL also runs it (L570). Script not written yet |
| 5 | grammar hash (L766) | §3.1 L55 (frozen grammar, F0a-2) and L64-65 (dev-stream rule holds the grammar hash); §21 item 6 L622; §23a Dev stream row L827 | Filled at H1: sha256 of the frozen brief grammar file. The L827 cell is fixed by research; who writes the grammar text: not named in v6.9 — design gap G-1 (rulings §130). The grammar text does not exist yet |
| 6 | dev seed commitment hash (L767) | §3.1 L64-65 (H1 holds the dev-stream rule: count 8, grammar hash, writer DW, dev seed commitment hash); §23a Dev stream row L827 (cell fixed by research) | Filled at H1: sha256 of the dev seed commitment. What is seeded, who generates the seed, who holds it and when it is revealed: not named in v6.9 — design gap G-3 (rulings §130; the term occurs only at L65, L767, L827 and has no §26 entry). Compare the salt, whose holder is named (L718, the PM) |
| 7 | model id (L768, first placeholder) | §9 row 1 L163; §23 L6 L721-725 (newest Opus id in the provider's published models overview at the H1 time, page hash logged beside it); OS-6 L804; §23b L854 ("model id read from the models overview", before H1); §25 Timing L903 (equals the newest Opus id on the logged page; checked by RT and PM) | Filled at H1 from the provider's published models-overview page read at the H1 time. Source designated (L722-723). Who reads the page: not named in v6.9 (L854 is actor-free; b183 4.3; no G number in §130). Not read now (no network use in this task) |
| 8 | models-overview page hash and EST time (L768, second placeholder) | §23 L6 L723 ("page hash logged beside it"); OS-6 L804 | Filled at H1 with field 7: sha256 of the saved page and the EST read time. Who: as field 7, not named in v6.9 |
| 9 | statistics reviewer session id (L769) | §22 L626-628; §23 L2 L705-714 (fresh independent Claude review session, no access to the design's writers, not the b113/b126 ST-note sessions: OS-3); §23b L854 (started after the OS-5..9 words, before H1) | Filled at H1 from the ST session once started. Who starts it: not named in v6.9 (L854 is actor-free; unlike the custodian, L715-716) — design gap G-2 (rulings §130). Not started yet |
| 10 | statistics review file hash (L770) | §22 L629-636 (ST comments on the listed sections with a research disposition each, one file committed in the H1 commit); OS-7 L805; §25 Timing L903 | Filled at H1: sha256 of that file's git blob in the H1 commit. Comments by ST, dispositions by research (L631-632). File does not exist yet |
| 11 | custodian session id (L771) | §23 L3 L715-719 (fresh PM-started session for this job only); OS-5 L803; §23b L854 | Filled at H1 from the custodian session. **Started by the PM** (L715). Not started yet |
| 12 | q9-rule hash (L772) | §6 L111-116 and §23a L759-760 ("sha256 of the git blob of each §6 file at the H1 commit"); §23a row L822 (fixed by research) | Known now (HEAD blob, 15,836 bytes, 0 CR): `473dfbe7a8e62ef252178e310012cee71a9fe051f857a3b504c3ad64f4c559e1` |
| 13 | q9-cases hash (L773) | as row 12 | Known now (15,418 bytes, 0 CR): `c0aea65edc92352080a52e90148402dfce2847aa35ed958142d98dbe1cb3d1fe` |
| 14 | q10-rule hash (L774) | as row 12 | Known now (9,647 bytes, 0 CR): `01ad3410ab8058f9ff618e9e42df12848422c3bb3e2080fc192f0a021609cdf3` |
| 15 | q10-cases hash (L775) | as row 12 | Known now (10,192 bytes, 0 CR): `fdf8cb3a5a8de0cf87eca7506318e5df2fbd14e90db223363e20ce2da8107263` |
| 16 | q11-rule hash (L776) | as row 12 | Known now (11,651 bytes, 0 CR): `e11ad88baadd4e4548de24c03c923ef649cb4e0a7f51dbd7328e43658b8e15a5` |
| 17 | q11-cases hash (L777) | as row 12 | Known now (8,435 bytes, 0 CR): `3d8f29c9d6364c46ac1d249bfa8e1a868e4a54038b6f9e311cbe0a97bbd0b827` |
| 18 | OS-5 owner words (L778) | §23a L790-795 (whole line copied byte for byte from the owner-words record, begins `OS-5 =`); §25 Timing L903 | Known now (b136 18:49 block, line 69): `OS-5 = "Accept both (Rec.)" (asked with OS-7): Accept; recorded 2026-12-10 18:49 EST` |
| 19 | OS-6 owner words (L779) | as row 18 | Known now (b136 line 70): `OS-6 = "Accept (Rec.)": Accept; recorded 2026-12-10 18:49 EST` |
| 20 | OS-7 owner words (L780) | as row 18 | Known now (b136 line 71): `OS-7 = "Accept both (Rec.)" (asked with OS-5): Accept; recorded 2026-12-10 18:49 EST` |
| 21 | OS-8 owner words (L781) | as row 18 | Known now (b136 line 72): `OS-8 = "Accept both (Rec.)" (asked with OS-9, 34% vs 7.5% shown): Accept; recorded 2026-12-10 18:49 EST` |
| 22 | OS-9 owner words (L782) | as row 18 | Known now (b136 line 73): `OS-9 = "Accept both (Rec.)" (asked with OS-8, steer's values as minimums shown): Accept; recorded 2026-12-10 18:49 EST` |
| 23 | owner-words record (path and commit) (L783) | §23a L792 ("b136 or a later dated addendum"); §26 L928-929; §25 Timing L903 (named commit's timestamp < H1 timestamp) | Candidate now: `docs/lab/research-review-audit/agents-1210b/b136-h1-literals.md` at commit `0da9bbdac93c5c72815257733042b18239bcd638` (2026-12-10 18:49:23 EST; the last commit touching b136; b183 check 3 found the HEAD blob equal to it). If b136 changes or a later dated addendum is used, the field names that commit instead. Who confirms the value: not named in v6.9 (b183 4.2; no G number in §130) |
| 24 | H1 timestamp (EST) (L784) | §23a L740-746 (the H1 commit and log line); §23b order L853-856; §25 Timing L902-903 (H1 < writer and DW first inputs; H1 < F0b-4 receipt; T_cut and owner-words commit < H1) | Filled at H1: the EST time of the H1 commit. Who makes the H1 commit: not named in v6.9 (L740-746, L758-759 and L853-856 are actor-free; b183 4.2; no G number in §130) |

Rows 12-22 as checked by b183 (checks 2 and 3) and recomputed here for rows 12-17 and the pre-lock hash: the q9 hashes
equal `q9-v3-changes.md` L46-47; each OS line occurs once in b136 and begins `OS-n =` for its own n (5 distinct lines).

## 2. Still missing for H1

1. Fields 1-2: the RC1 manifest roots and T_cut (fixed by research, L811; T_cut already past at H1).
2. Field 3: the manifest script; its writer is not named in v6.9 (b183 4.5).
3. Field 4: the extraction script, written by EL (L552), committed before H1.
4. Field 5: the brief grammar (F0a-2) is not written; its writer is not named in v6.9 — design gap G-1 (rulings §130).
5. Field 6: the dev seed commitment; its content, maker, holder and reveal time are not named in v6.9 — design gap G-3
   (rulings §130; L65, L767, L827).
6. Fields 7-8: the models-overview read at the H1 time; the reader is not named in v6.9 (L854; b183 4.3).
7. Fields 9-10: the ST session, its pre-H1 review and research's disposition of every comment, in one file in the H1
   commit. The session starter is not named in v6.9 — design gap G-2 (rulings §130). A disposition that changes design
   text makes a new draft before H1 (§22 L633-634), which changes the pre-lock hash 97108322 and needs a fresh
   non-writer check.
8. Field 11: the PM-started custodian session (L715-716).
9. Field 24 and the lock commit itself: the H1 blob differs from the last pre-lock commit only in the 24 values (L745-746);
   0 CR; exactly one `## Appendix Z (not hashed)` line; the H1 log line in the §23a form (L744). Who makes the H1
   commit is not named in v6.9 (b183 4.2).
10. Rows 12-17 and 23 recomputed on the H1 commit (a change to any of the six files after H1 is a new design, L822).

Closing G-1, G-2 and G-3 (and naming the actors flagged in items 2, 6 and 9) needs design text: a new draft, a new
pre-lock hash and a new non-writer check before H1 (rulings §130), or ST's pre-H1 review (§22 L633-634). Rulings §130
schedules them with the lock step.

## 3. H1-record notes (no design change)

- **N1**: `q9-rule-v3.md` and `q9-cases-v3.md` say "aligned to design v6.8" / "decides Q9 for design v6.8". The H1
  record reads "design v6.8" in those two files as "the design that names this file (v6.9)": every cited section has the
  same number and, apart from the q9 file names and the added C52 sentence, the same text. Rewording waits for a later
  revision (it would change the hashes in rows 12-13).
- **N2**: `q9-v3-changes.md` gives the v6.8 H1 span as 129,251 bytes; that is the whole file size. The hashed span is
  122,211 bytes; its stated hash e90605ec... is correct for that span (b183 check 2). Record-only. The same distinction
  is made explicit for v6.9 in the header above (124,177-byte span, 131,526-byte file).
- **N3**: the C52 builder condition (RA events 2-8 IOIs plus the repeat gap > 16 grid steps) lives in design §6
  (hashed, L117-119) and is included in `q9-cases-v3.md`'s builder rules by reference only; Q9R's C52 builder-log check
  (§25 b170-C52, L900) enforces it.

## 4. Change list (v2 against `h1-lock-values-draft.md`)

1. b183 4.2: "the H1 lock committer" removed from rows 1, 23 and 24; each now says the actor is not named in v6.9.
2. b183 4.3: "by research" removed from row 7; the source is cited (L722-723) and the reader is marked not named (L854).
3. b183 4.4: row 6 cites L827 (cell fixed by research) and states the full dev-seed gap (content, maker, holder, reveal
   time) as G-3.
4. b183 4.5: row 3 keeps "writer not named" and cites L567 as the only line.
5. b183 4.6: row 4 names EL as writer (L552) and runner (L570).
6. b183 4.7: row 5 and §2 item 4 flag the grammar writer as G-1.
7. b183 4.8: row 9 and §2 item 7 flag the ST-session starter as G-2.
8. Owners kept only where a line names them: research for rows 1-2 (L811), PM for row 11 (L715), ST/research for row 10
   (L631-632), research for rows 12-17 (L822).
9. Nit: row 4 cites L570-578 (the RT PASS sentence ends at L578).
10. Nit: the header states that 124,177 bytes is the hashed span, not the file size (131,526 bytes).
11. §2 extended to name every gap with its G number or b183 item; L-line citations added to §3 N3.
