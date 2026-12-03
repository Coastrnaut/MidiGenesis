# Literature worker brief (paper program, RP-005..RP-024)

This brief is for independent literature workers. The integration lead alone edits `assertionoutline.md`,
`evidence-register.json`, `bibliography.bib` and the matrix. Workers write only their own files under
`docs/lab/paper/lit/`.

## Task
For each assigned claim (see `docs/lab/paper/assertionoutline.md`; reasons are C##-R1..R4), find **2-3 distinct,
verified scholarly works per reason** whose specific findings support that reason. Seek contrary findings for every
claim. If a reason cannot be supported honestly, narrow or replace it (record the original) or mark it `blocked`.
Never pad counts.

Tests for every link:
- **Because test:** "Claim, because Reason" is a sensible argument.
- **Why test:** the work's finding answers "why should a reader believe this reason?". Topical relevance alone fails.

## What counts
- Peer-reviewed papers and clearly marked preprints. Exclude marketing, blogs, documentation pages, opinion-only
  pieces, generated citations and anything from this repository.
- A repository test or experiment is **not** literature.
- Standards and specifications (MIDI 1.0, MusicXML) count only as `standard`, kept separately, and never as one of the
  2-3 scholarly works.
- Book chapters are allowed if the passage was actually read.
- The same study in preprint and published form counts once: record both IDs and prefer the published version.

## Verification
- **Identity:** resolve the DOI via Crossref (`https://api.crossref.org/works/DOI`), or use the arXiv ID, ACL
  Anthology ID, or the publisher or proceedings page. Record title, authors, year and venue exactly as resolved.
- **Support:** read the full text lawfully (arXiv, ACL Anthology, ISMIR proceedings, OA publisher pages, author
  copies).
  - Record a precise locator (section, page, table or figure) and a paraphrased finding of at most 2 sentences.
    Quote at most 15 words, rarely.
  - If you read only the abstract, set `access: "abstract_only"`; that link is provisional and does not count.
- **Do not guess** findings, page numbers or authors. If a tool returned a summary rather than the text, say so in
  `limitations`.
- **Cache:** an OA PDF you download goes to `C:/GIT/MidiGenesis/.claude/worktrees/research-paper/out/paper-cache/`
  (gitignored). Record its sha256. Never commit PDFs.

## Access limits (probed 2026-12-03, see access-probes.jsonl)
- **OpenAlex:**
  - An owner-provided key (2026-12-03) lives in a gitignored file outside the worktree.
  - Send it only as an `Authorization: Bearer` header built from that file at call time. Never print it or put it in a
    URL.
  - Use at most 60 searches per worker, `select=` fields, and `per-page<=10`.
  - Do not create keys or accounts.
- **Semantic Scholar:** blocked (429, no key). Do not retry in loops.
- **Crossref:** fine; send a plain User-Agent `MidiGenesis-research/0.1` and no email.
- **arXiv:** https only, wait at least 3 s between API calls.
- **WebSearch/WebFetch:** allowed.
- Never send personal data, never log in, never bypass paywalls.

## Search
- Query each reason separately, using its synonyms, foundational older work and recent (2023-2026) work.
- Do backward and forward chaining from good hits (references; OpenAlex `cites:` filter used sparingly).
- Look for systematic reviews and **disconfirming** studies.
- Log every query and every screening decision.

## Outputs (only these files, for claims C##)
1. `docs/lab/paper/lit/C##.json`, using this schema:
```json
{"claim":"C05","claim_text":"...","revised_claim":"... or same","reasons":[
  {"id":"C05-R1","text":"Because ...","revised_text":"... or same","status":"supported|narrowed|replaced|blocked",
   "links":[{"work_key":"doi:10.xxxx/yyy or arxiv:2404.18081 or acl:2024.findings-acl.373",
     "title":"","authors":"First A; Second B; ...","year":2024,"venue":"","doi":"","arxiv":"","openalex":"",
     "url":"","version":"published|preprint","access":"full_text|abstract_only","locator":"Sec 4.2, Table 3",
     "finding":"paraphrase","entailment":"why this finding supports the reason",
     "context":"task/domain/data of the study","limitations":"transfer limits to symbolic MIDI/LLM systems",
     "directness":"direct|indirect","counterevidence":"contrary result in same work or none found",
     "cache_sha256":"" }],
   "contrary":[{"work_key":"","title":"","locator":"","finding":"","bearing":"how it limits the reason"}],
   "note":"why narrowed/replaced/blocked"}],
 "counterargument":"strongest alternative explanation for the claim",
 "closest_work":[{"work_key":"","how_it_compares":""}],
 "gaps":"honest list"}
```
2. `docs/lab/paper/lit/search-log-C##.jsonl`: one line per query, with
   `{"date","source","query","filters","returned","examined","notes"}`.
3. `docs/lab/paper/lit/screening-C##.csv` with columns
   `work_key,title,year,stage(title|abstract|full_text),decision(include|exclude),reason,claim_reason`.

## Report back
Report in at most 200 words: counts per reason (full-text links, abstract-only links), blocked reasons, revised claims,
and anything you could not verify. Do not commit or push; the lead does.
