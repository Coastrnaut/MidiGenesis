# Wording check: eight ledger items (2026-12-12, EST)

Each case listed in the research ledger was checked against the manuscript (MS), the technical report (TR), the claim
records, README.md and the guides. Line numbers are those of `research/paper` at 47970e3cb. P numbers are rows of
`manuscript-patches.tsv`; E numbers are proposals for engineering in `engineering-wording.tsv`. In both files `\n` is a
line break. Apply the P rows in order, with line endings read as LF. Column `occurrences` says how often the old text
occurs; replace every one. All P rows were test-applied in order to the files on `research/paper`. Nothing is applied yet.

**Left out on purpose.** The passages on E04 and on the count of newly backed reasons (MS 1128-1136, MS Section 8.2 item
20(a), TR table row E04 and note 2, TR 1708-1720) follow ruling §178, whose E04 part is withdrawn. Another agent rewrites
them under ruling §184: the count is six and meets the threshold exactly, stated with "exploratory", "no margin" and
"most of the six are narrow". No patch here touches them.

## RP-492 Verification is not musical effect (7 cases)

- c308, c399: correct. MS evidence labels (Section 1 table), and RC1 results named by build (Section 8.3, item 1).
- c312: correct. MS Section 5.4 limits X4 to refusals at the checked granularity; no undo result is claimed.
- c395, c401, c405: correct. MS Section 8.2 item 15 says the link count is not a measure of support; the References note separates read copy and edition.
- c398, c416: correct. MS names the source of each X8 count (Table 7, source column) and says which runs did not happen (Section 6.2, Section 8.3 item 28).
- c402 (DAW handoff): no "four examples" claim in the paper. A different fault was found: P01-P04. MS 189, 288, 391 and TR 2063 say no export was opened in a DAW, but the repository records an automated REAPER 7.86 import of 41 MIDI files on 2026-12-01 (MG-104). MS 1753, "no use inside a DAW was tested", stays right.
- c404, c446: correct. No pass count is used as evidence about answer content (MS Section 8.2, items 8 and 19).
- c413: correct. MS, `docs/guides/ai-composer.md` and `docs/lab/songwriter-guide.md` give no genre ban and no "more turns" advice.

**Proposed rule.** No claim guide file exists; rules are kept in `docs/lab/paper/rules/`. Text for a new file
`RP-492-claim-and-coverage-wording.md`:

1. A passed check is reported as that check only. It is not evidence that the music is better.
   Why: integrity, replay and lock results were read as musical results. From: RP-492 c308, c404.
2. A claim names the raw result or committed record behind it, the build and the settings.
   Why: one version number can hide different engines or settings. From: RP-492 c399.
3. For a source, say which of these holds: copy held, edition checked, stated by the author, read by us.
   Why: a complete reference list does not show support. From: RP-492 c395.
4. A row without a result names its later run, or says there is none.
   Why: an empty row was read as a null result. From: RP-492 c398.

## RP-588 Narrowed C19, C20 and validation claims (3 cases)

- i21905 (C19): correct at `evidence/literature/C19.json:4` and `argument-nodes/C19.md`.
- i21910 (C20): correct at `evidence/literature/C20.json:4`, `argument-nodes/C20.md`, `argument-map.md` pillar P4 and MS Section 9. README.md is a little wider than the evidence: E1 (engineering).
- i22218 (validation): correct in C05-R3 (`C05.json`) and MS Section 3.2; missing in `argument-nodes/C05.md`: P05.

## RP-690 Human-only and hardware-only checks (10 cases)

No pass wording was found for any of them. The paper names none by id, so P06 adds one limitation that lists them all.
"Listed" means named as owner-pending in `docs/lab/engineering/release/release-readiness.md`.

- RR16-0008 (three hosted tests): P06, last sentence. The tests are automated only.
- MG-540 (Narrator, contrast themes): P06; listed at line 68.
- MG-315 (Narrator walkthrough): P06; not listed, E6.
- MG-308, MG-477, MG-481, MG-525, MG-590 (screen reader): P06; not listed, E6.
- MG-351 (power cut): P06; listed at line 62.
- MG-429, MG-549 (remote editing): P06; MG-429 listed at line 63, MG-549 not listed, E6.
- MG-523 (MIDI device): P06; listed at line 66.
- MG-567, MG-579 (clean machine): P06; listed at lines 70 and 73.
- CX011-0066 (an area marked go): correct; the file says owner-pending items are never counted as passed (line 48). E6 asks for the number beside each area.
- MG-403 (icon recognition): P06; not listed, E6.

## RP-691 Participant and listening questions (3 groups)

The paper claims no user or listener effect (MS lines 9 and 157, Section 8.2 items 16 and 22, Section 8.3 item 30, Section
9), but it does not name the questions. P07 names them in one limitation.

- S303, S317, S380, S381, S384, S390, S391, S413, S430 (tasks and step counts): P07.
- S511, S672, S906, S930, S931, S933, S1000, S1008, S1009 (musician sessions): P07.
- S894, S1103, S1113, S1114, S1250, S1251 (listening): P07.

## RP-698 Registered, observed and conditional tests (4 cases)

- CX016-0011 (a fixture shows past output): correct; no fixture is used as evidence for musician workflows.
- CX016-0159 (growth of target counts): correct; no such argument in MS or TR.
- CX016-0160 (equal registration fingerprints): correct; no such argument in MS or TR.
- CX016-0161 (a registered test is not a working device): correct; no such claim, and P06 says so directly.

Coverage figures: 78 MGL tests (MS 318, TR 385, TR 2681) and 18 recovery tests (MS 364, TR 481) did not say
"registered": P08-P12. The release suite figures (1,059 and 468, TR 320-321) already name the gate they were observed
in. No conditional test is quoted as coverage.

**Proposed rule**, for the same new rules file:

5. Every test count says which kind it is: registered (exists in the build), observed (passed in a named gate at a named
   commit) or conditional (skipped without a device, a person or a provider).
   Why: registered counts were read as passes. From: RP-698 CX016-0161.
6. Test counts and their growth are not evidence of new behaviour. Say what the test checks.
   Why: helper targets raise the count. From: RP-698 CX016-0159, CX016-0160.

## RP-774 Stated product limitations (7 cases)

- i31444 (no person observed): stated at `docs/lab/reference/guides/professional.md:10-11`; missing in `docs/guides/professional.md`: E4.
- i31507 (no real power cut): stated at `docs/lab/reference/guides/workspace-format.md:101`; missing in `docs/guides`: E5.
- i31528: correct. README.md:43-50 (distribution on hold, no listening study), `docs/guides/build.md:118` and `troubleshooting.md:34` (clean machine not verified), `docs/lab/reference/root/README.md` (REAPER only, one host). E7 protects the last one in the cleanup.
- i6209 (5 ms polling): stated at `docs/lab/reference/guides/privacy-security.md:40`; missing in `docs/guides/privacy-security.md`: E2.
- i6234 (reviews by a person): as i31444: E4.
- i6243 (redaction by patterns): stated at `docs/lab/reference/guides/provider-privacy-notice.md:27`; missing in `docs/guides`: E3.
- R-IDEA-6213 (transcripts): the text is in `docs/guides/privacy-security.md` (retention, deletion, limits). **Open:** checking the stored files and their deletion needs a program run on a dev workspace, which was not done.

## RP-261 Citation keys and author lists (2 cases)

- i41312 (duplicate keys): correct. All 122 references of MS were checked; Gao et al. 2023a/b and Yang et al. 2026a/b are separate and no key fits two entries.
- i41501 (author lists): still fails for 11 works. P13-P16 (commas, 4 works), P17-P19 ("et al.", 3 works), P20-P23 (surnames only, 4 works). The missing names were read from page 1 of the cached PDFs, with no web query. `bibliography.bib` is generated, so `docs/lab/paper/tools/integrate.py` must run afterwards (**open**: a lead step). Contrary entries that are not in `bibliography.bib` also hold short author lists; they are outside this case.

## RP-293 Manuscript wording and citation queue (7 cases)

- i4130 (C18 and the album layer): correct at `C18.json:4`, `argument-nodes/C18.md` and `argument-map.md` pillar P2. RQ18 is in a frozen file; its correction is in `deviations.md:105-111`.
- i41122, i41128 (typicality; Lattner 2018): Lattner and the creativity literature are in the evidence records (C02-R1, C13-R1). The typicality sentence is missing in MS: P24.
- i41200 (published editions): correct for every work cited in MS. Three records in the bibliography still say preprint only: P25-P27. The editions come from a stored OpenAlex lookup and were not checked at the publisher.
- i42351 (X8 disclosure): correct in MS Section 5.8, Table 7 and Section 8.2 item 17. REV-04 is still open in the reconciliation table: P29-P31.
- i7521, i7534 (reviewers' wording for C12-C20): the edits are in the records and the nodes are closed. **Open:** the run of `integrate.py`.
- i7649 (key `jr2016further`): still at `bibliography.bib:3197`: P28, then regenerate.
- i10724 (patch queue): the pre-result rows are applied and the result rows were filled by the manuscript agent. The CS-12 row is missing in MS and in `candidate-studies.md`: P32 and P33.
