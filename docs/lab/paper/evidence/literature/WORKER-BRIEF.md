# Literature worker brief (paper program, RP-005..RP-024)

This brief is for independent literature workers. The integration lead alone edits `assertionoutline.md`,
`evidence-register.json`, `bibliography.bib` and the matrix. Workers write only their own files under
`docs/lab/paper/evidence/literature/`.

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
1. `docs/lab/paper/evidence/literature/C##.json`, using this schema:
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
2. `docs/lab/paper/evidence/literature/search-log-C##.jsonl`: one line per query, with
   `{"date","source","query","filters","returned","examined","notes"}`.
3. `docs/lab/paper/evidence/literature/screening-C##.csv` with columns
   `work_key,title,year,stage(title|abstract|full_text),decision(include|exclude|contrary),reason,claim_reason,supersedes`.
   A row that changes an earlier decision on the same work and reason names that row in `supersedes` as
   `<work_key> <stage> <decision>`; other rows leave it empty. `tools/integrate.py` lists every row that breaks this.

## Report back
Report in at most 200 words: counts per reason (full-text links, abstract-only links), blocked reasons, revised claims,
and anything you could not verify. Do not commit or push; the lead does.

## Round 2 addendum (RP-038..RP-117, red teams RP-138..RP-157; written 2026-12-03, rp-001 T001)
Applies in addition to everything above; where it differs, it governs.
- **Worktree:** work in `C:/GIT/MidiGenesis/.claude/worktrees/research-paper`, not the shared checkout.
- **Direct link:** the study itself tests the reason's mechanism on symbolic music or on LLM-driven music generation.
  Analogues from other domains (databases, code agents, privacy) are `indirect`. A per-claim spec may narrow the rule;
  then record why in `directness_note`.
- **No-direct trail (`no_direct_search`):** a reason may close without a counted direct link only after at least 6
  logged queries across at least 2 sources (synonyms, older and 2023-2026 work, one chaining step) found none. Store the
  trail on the reason as `no_direct_search` (scope, queries, conclusion, or a pointer to the search-log lines).
- **Contrary queries (FR-014):** every reason's search log has at least one query aimed at contrary or null results.
- **`argument_note`:** one per reason: how the links jointly entail the reason and the strongest counterevidence,
  answered or conceded; at most 4 sentences when first written (later review rounds record their own changes).
- **Provenance of a new link (revision 3):** `cache_sha256` and `source_url` are required (integrate.py does not
  count a round-2 link without them); a link merged from a scout or red-team file carries `"revision": 3` and
  `merged_from` (its source), keeping the source's fields. It counts only after an independent re-review records
  identity ok, locator checked, finding accurate and verdict `supports`.
- **OpenAlex:** only with the bearer header from the key file. No keyless or anonymous OpenAlex call, also not after
  a 429. On a 429 use Crossref, DataCite, the arXiv API or Europe PMC instead and log the 429 in the search log.
- **Answer codes** for red-team and review findings (`answer_type`): a = rebuttal with verified evidence, b = narrower
  wording, c = stated concession, d = drop or replace the reason.
- **Screening:** an excluded off-topic title that trips the quality gate's forbidden-wording rule is written as
  `[title withheld: off-topic; excluded]` with a clean identifier.
