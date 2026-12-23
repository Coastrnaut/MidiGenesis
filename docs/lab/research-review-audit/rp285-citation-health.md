# RP-285: citation health of the source register (2026-12-22)

Scope: research ledger item RP-285 (parent RP-180), on research/paper 0786b94713 (branch research-rp285). The register is
`docs/lab/paper/sources.json`, 693 works, 313 of them counted. Earlier records: the RP-180 citation-health output of
2026-12-05 (`docs/lab/paper/archive/review-wave2/citation-health.md`, `citation-health-lead.md`), the 2026-12-12 outcome
rows (`docs/lab/paper/findings/lit-outcomes-2026-12-12.tsv`, RP-285 rows) and ruling 243 (retractions and corrections,
`rulings-2026-12-10.md`). Every check is one row of `rp285-citation-health.tsv` beside this file (work, check, result,
source URL, date).

Method: metadata only. OpenAlex (owner key, bearer header; about 0.03 USD in all), Crossref (`updates:` filter for
correction and retraction notices, plus the work record), DataCite, the arXiv export API and a few publisher landing
pages. Only work titles and identifiers were sent. No full text was read and no PDF was saved in the repository. Register
keys were not merged (RP-276 owns that), so DOIs found for identifier-less works are recorded here, not added to the
register.

## Result by acceptance item

1. **The 2 version-of-record candidates flagged needs_check: resolved, both false matches** (as the 12-12 lead note
   said). arxiv:1403.5607 (Gelbart, Snoek, Adams) was matched to Predictive Entropy Search with Unknown Constraints, a
   different paper with a different first author (DataCite). Its own conference version is in the UAI 2014 proceedings
   (auai.org PDF, via OpenAlex); a note is now in the register. doi:10.1007/978-3-642-55415-5_38 (Hoepman, Privacy Design
   Strategies) was matched to A Critical Analysis of Privacy Design Strategies (Colesky, Hoepman, Hillen, IEEE SPW 2016),
   a later different paper. The register work is itself the IFIP SEC 2014 chapter.
2. **The 21 works not looked up on 2026-12-05: all looked up.** 14 are now found in OpenAlex by exact title, among them
   arXiv 2611.21809, which the index did not return before. One, the fsync paper, is now in the register under its DOI
   (doi:10.1145/3450338) and was looked up by DOI. One is X7, a repository experiment and not literature. The other five
   have no index record. They are the Bernstein, Hadzilacos and Goodman book (ISBN), Metastable Failures in
   the Wild (USENIX OSDI 2022, no DOI), the MEC 2019 extended abstract, mir_eval (found by DOI, see item 3) and the
   Zenodo 924191 diff paper, which DataCite holds under a misspelt title. For each of these five, identity rests on the
   publisher or author page. Each of those pages answers, and each register copy is hash-verified.
3. **The 8 counted works without an identifier: checked.** Four have a proceedings DOI that the register does not carry:
   mir_eval 10.5281/zenodo.1416527, MIDIfesto 10.5281/zenodo.1418232, music21 10.5281/zenodo.1416113, and the Anders 2007
   thesis, which has an OpenAlex id and no DOI. The Gray papers (Transaction Concept, granularity of locks) and CDE match
   OpenAlex records with no DOI. OpenAlex gives reprint or wrong years for the two Gray papers (1988 and 1998, against 1981
   and 1976 in the register). The titles and authors agree, so the register years stand. The Bernstein book has no index
   record. None of the 7 with a record is retracted.
4. **Retractions: no work is marked retracted or withdrawn.** OpenAlex holds a record for 686 of the 693 works, matched
   by DOI, OpenAlex id or exact title, and every one has is_retracted false. That includes all 23 counted works that had
   no retraction answer on 12-12: the 8 without an identifier, 8 with is_retracted null, and 7 added later. Of those 23,
   only the Bernstein book has no record anywhere. mir_eval matches only by title search
   (W2407685581). Crossref was asked for update notices (`filter=updates:<doi>`) for the 331 DOIs it registers (arXiv and
   Zenodo DOIs excluded). It found 324; the other 7 are other registrars or, for 10.1609/aimag.v17i3.1232, missing as
   on 12-12. Its only notices are the two corrections that ruling 243 already reports: 10.3390/a7010166, a C14 contrary
   entry, and 10.1038/s41598-025-16404-8, C15, partial and not counted. Seven works have no OpenAlex record. Six were
   covered by other sources: X7 is not literature; arXiv 2505.08203 is in the arXiv API at v2 of 2026-05-05 with no
   withdrawal comment; Zenodo 924191 is in DataCite; the Bernstein book, OSDI 2022 and MEC 2019 are on their publisher
   pages. mir_eval, the seventh, is the title-search match above. Without an index record there is no retraction answer for
   the book, OSDI 2022 and MEC 2019.
5. **Venues: checked for 22 counted works.** These are the 16 counted works whose register venue rests on an arXiv
   comment, a PDF header or "not verified", plus six more whose venue had come from an arXiv comment before the 12-12
   fixes. 15 are confirmed against a proceedings or publisher record. Six are ISMIR 2019-2022, through archives.ismir.net
   and the Zenodo ISMIR records. Six are ICLR 2023/2024/2026, through proceedings.iclr.cc or OpenReview. The others are
   Computer Science Review (Crossref), UAI 2014 (auai.org) and NeurIPS 2024 (Crossref DOI). Seven stay open, because the
   venue rests on the paper's own statement:
   - Guo 2020 (Joint Conference on AI Music Creativity);
   - Dai 2020 (no published version; the Music & Science 2024 article is a longer, different paper);
   - Peeperkorn 2024 (ICCC 2024; a Kent repository copy exists);
   - Bouthillier 2021 (MLSys 2021, PDF header);
   - the CMMR 2025 paper 2511.19342;
   - the AAAI 2027 demo 2611.29225, not yet published;
   - 2608.12426, which names no venue and stays a preprint.

   Among uncounted works, 7 are confirmed: three ISMIR 2023/2024 papers, ICLR 2025, ICLR 2026, COLM 2026 and the ISMIR
   2026 record. MUME 2019 stays open. The five workshop acceptances named only in arXiv comments (2511.07585, 2604.25737,
   2611.21538, 2611.29283, and the running header of 2611.01047) have no index record yet and were not chased.
6. **Versions of record found that the register lacked:** two counted works: Defeating Prompt Injections by Design (C10)
   is now IEEE SaTML 2026 (10.1109/SaTML68715.2026.00040), and SWE-agent's NeurIPS 2024 DOI is 10.52202/079017-1601. There
   are also five contrary or unreviewed entries: Reflexion and Grammar Prompting (NeurIPS 2023), TenseMusic (PLOS ONE),
   Anchored Cyclic Generation (Findings of ACL 2026) and 2512.14629 (ISMIR 2026 Zenodo record). The counted C01 work
   2609.34994 has a later HAL paper by the same four authors under a changed title (hal-05883447v1, 2026-11-26). Whether it
   supersedes the arXiv paper is not known. All of these are recorded as "not read". The register keeps citing the edition
   that was read (ruling 243).
7. **Numbers against versions of record (SeraEdit, M6(GPT)3, eIT 2026, Music & Science): still open.** The SoftwareX
   version of SeraEdit is open access, but ScienceDirect refused the automated request (403) and the bot check was not
   bypassed. The other three need library access. The paper already labels each of these numbers with the edition that
   was read.
8. **arXiv 2609.04217 date:** the arXiv API gives v1 on 2026-06-25, no later version, no comment. The gap to the
   September-style id stays unexplained. The register already marks the identity unverified and uses the work only as
   supplementary, so nothing changes.
9. **Forward-citation scan, logged:** 311 of the 313 counted works have an OpenAlex record. 287 have citing works from
   2025 on (median 34; 24 have none). The two without a record are the Bernstein book and mir_eval under its URL key. The
   newest 25 citing works per counted work were screened by title for music-and-LLM or agent systems. 58 hits came out;
   about 45 are not in the register. These are leads, not read. They are worth a look for related or contrary systems
   in C01, C05 and C17. Mnemotif (agentic melody development in DAWs, arXiv 2612.09442, cites 5 counted works). A 2026
   NVA thesis on multi-agent music generation with process-oriented evaluation (cites 13). A cascaded composition system for
   Chinese art songs (Multimedia Systems 2026, cites 10). ESMG (Neurocomputing 2026, LLM symbolic generation, cites 5).
   PAG-Agent (album generation, arXiv 2610.14508). A Design Space for Live Music Agents (CHI 2026). Real-Time Language
   Model Jamming (RTAS 2026). MIDI-LLM (arXiv 2511.03942). CompLex (IJCAI 2025). SongComposer (ACL 2025). Cyclic Attractors in
   Iterated LLM-Based Symbolic Music Style Transfer (Zenodo 2026). The titles of the other screen hits were not saved (corrected 2026-12-22; the TSV holds only counts).

## Changes made

- Register (commit e4eabfdeab): version-of-record or venue-record notes were added to the venue field of 14 works in
  `evidence/literature/C01..C20.json`, each with a wording_log entry. `sources.json`, `sources.csv` and `SOURCES.md` were
  regenerated offline (`tools/build_sources.py --offline`, 0 requests). No venue type and no count changed. The rebuild also filled 11 bibkeys that
  bibliography.bib already held (drift since the 12-13 build). Not written: Anchored Cyclic Generation, because the
  venue-type rule would then class the arXiv copy that was read as a conference paper, and the identifier-less DOIs
  (key changes are RP-276's).
- No retraction flag was needed.

## Effect on paper claims

No claim changes. No counted work is retracted, and no counted work has a new correction notice. The new versions of record
are recorded but not read, so no number moves. Two small items for whoever edits the text next. (a) The manuscript's
limitation sentence (manuscript.md:1795) says that 27 works without a DOI or arXiv number were not covered. After this
check, every identifier-less work except the Bernstein book, the MEC 2019 abstract, Metastable Failures in the Wild and X7
has an index record with is_retracted false. (b) If C10 cites Debenedetti et al., the SaTML 2026 version is the one to
name once someone reads it.

## Not done

- The full text of no version of record was read, so the open items in 5 and 7 stay open.
- Citing works beyond the newest 25 per counted work were not screened, and screen hits were judged by title only.
- Retractions that neither OpenAlex nor Crossref records cannot be seen. That covers the Bernstein book, OSDI 2022 and MEC 2019, which have no index record at all.
