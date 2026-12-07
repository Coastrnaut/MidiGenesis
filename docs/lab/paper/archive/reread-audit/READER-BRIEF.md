# RP-176 reader brief: full re-read of one claim's counted evidence links

You are the reader for one claim of the MidiGenesis paper. The lead fills in the two placeholders:

- Feature: **RP-176** (full re-read audit of every counted evidence link)
- Task id: **`<TASK-ID>`** (T005..T024 in specs/rp-176-reread-audit/tasks.md)
- Claim: **`<CXX>`** (one of C01..C20); below, `CXX` means this claim

Your only output is `docs/lab/paper/archive/reread-audit/reread-CXX.json`, then a short report to the lead. This brief is
self-contained; the full rules are in `specs/rp-176-reread-audit/spec.md` (FR-001..FR-017, Clarifications, Edge Cases)
and `specs/rp-176-reread-audit/contracts/reread-file.md`.

## 1. Where you work

- Work only in the worktree `C:/GIT/MidiGenesis/.claude/worktrees/research-paper` (absolute paths; never `cd` to
  `C:/GIT/MidiGenesis`). Run commands from the worktree root.
- No commits, no stash, no merge, no branch switch, no edits to `.specify/`.
- Offline (FR-015): cached files only. No downloads, no web or scholarly-index queries, no provider calls, no spending.
- Temporary files (extracted text, helper scripts) go in your session scratchpad, never in the repository. You may
  write and run small `python -I` scripts there for text extraction and searching.

## 2. Inputs at the pin

- Manifest: `docs/lab/paper/archive/reread-audit/manifest.json`. `_pin` holds `commit`
  (`541a5aa63529c2e68a7f053bdf3e2947de6f44e3`) and `register_sha256`
  (`5705f398de0f0b1da30a9ded4c602b0b88f33b2909b4346450f4f56944c04b8f`). The array under key `CXX` lists your counted
  links: `reason`, `work_key`, `title`, `authors`, `year`, `pdf` (absolute path), `pdf_exists`, `sha256`, `sha_ok`.
  Audit exactly these (reason, work_key) pairs, each once, and nothing else. A work listed under two reasons is two
  links.
- Link records at the pin (read them from git, not from the working file, which the lead may edit later):

  ```text
  git -C C:/GIT/MidiGenesis/.claude/worktrees/research-paper show 541a5aa63529c2e68a7f053bdf3e2947de6f44e3:docs/lab/paper/evidence/literature/CXX.json
  ```

  The record of a link is `reasons[i].links[j]` with `reasons[i].id == reason` and `links[j].work_key == work_key`.
  It carries `locator`, `finding`, `entailment`, `context`, `limitations`, `counterevidence`, `directness`,
  `music_domain`, `title`, `authors`, `year`, `venue`, `version`. The reason text is `reasons[i].revised_text` (or
  `text` when there is no revised text). Ignore `displaced_reasons` (not counted).
- Manuscript at the pin: `git -C <worktree> show 541a5aa63529c2e68a7f053bdf3e2947de6f44e3:docs/lab/paper/manuscript.md`
  (identical to the working file at the pin; line numbers in your file always refer to this pinned text). The
  reference list is the section `## References` (from line 747; appendices start at line 857).
- PDFs: at the absolute paths in the manifest (`C:/GIT/MidiGenesis/docs/lab/pdf/...`). They are read-only: never move,
  rename, edit or re-download them.

## 3. Per link: hash first (FR-003)

Recompute the sha256 of the cached file before reading it, for example:

```text
python -I -c "import hashlib,sys;print(hashlib.sha256(open(sys.argv[1],'rb').read()).hexdigest())" <pdf>
```

- Equal to the manifest `sha256`: set `sha256_actual` to it, `hash_ok` true, and read the file.
- Different (or the file is unreadable): do not read that file; stop work on that link. Set `sha256_actual` to the
  digest you got (empty string if none), `hash_ok` false, `text_method` "none", verdict major with one defect
  `field` "full_text", `severity` "major", `fix_kind` "refetch", `fix` "re-fetch an open-access copy of the same
  version and re-audit", `changes_counted` true; name the link in your report. Do not re-fetch it yourself.

## 4. Text extraction (research.md R2)

Extract page by page so locators keep PDF page numbers:

```text
pdftotext -layout -f N -l N <pdf> -          (Bash tool; pdftotext is /mingw64/bin/pdftotext)
"C:/Program Files/Git/mingw64/bin/pdftotext.exe" -layout -f N -l N <pdf> -    (PowerShell)
pdfinfo <pdf>                                 (page count; MiKTeX)
```

Set `text_method` "pdftotext". Only when a page has no text layer, read the page images (`pdftoppm -r 100 -f N -l N
-png <pdf> <scratchpad prefix>` and view the PNG) and set `text_method` "page_images". If a page stays unreadable,
record the link major with `fix` "re-review from a readable copy", `field` "full_text", `fix_kind` "refetch".

## 5. Checks per link (FR-004)

1. **Identity**: the cached file's title, authors, year and venue match the record (and the manifest). A different
   work or version is major (`changes_counted` true). A small metadata slip (venue wording, author spelling) is minor.
2. **Locator**: the cited section, table, figure or page exists and holds the cited content. `result` "ok",
   "off_by_one" or "missing"; `pages` as "PDF p.N (printed p.M)". Printed and PDF page numbers may differ: ok when
   either numbering resolves and you say which; resolving only after a one-page (or one-section) shift is minor;
   content not at the locator but elsewhere in the file is a minor locator defect with `fix_kind` "replace_locator"
   and the full corrected locator as `fix`; content nowhere in the file is a major finding defect.
3. **Numbers**: every digit-bearing value (counts, percentages, scores, p-values, sample sizes, ranges) in `finding`
   and `entailment`, and also in `limitations` and `counterevidence`, gets one entry in `numbers` with `found` and
   `page`. Years and table, section and page labels are identity or locator, not numbers.
   - Equal to the source after rounding to the precision written in the record: ok.
   - A correct derivation (sum, difference, rounding) of source numbers: ok when the derivation is stated or obvious
     from one table; otherwise minor with the derivation added.
   - A unit or scale slip whose value is recoverable from one table (0.78 written as 78): minor.
   - Any other difference: major in `finding` and `entailment`. In `limitations` or `counterevidence` it is major only
     when the same number appears in a manuscript sentence, otherwise minor.
4. **Quotations**: every quoted span in `finding` and `entailment` (and in limitations/counterevidence if present)
   gets one entry in `quotes` with `found` and `page`. A quotation not in the source is major.
5. **Entailment**: the finding supports the stated `entailment` and the reason it is counted under. A claim the source
   does not make, or an entailment that does not follow, is major (`changes_counted` true if, after the fix, the link
   would no longer meet the counting rule).
6. **Directness**: `recorded` is the record's `directness`; check it (direct = the source itself measures or states
   the point; indirect = analogy or adjacent evidence). A label error that does not affect counting is minor.
7. **Music domain**: `recorded` is the record's `music_domain`; true only when the source's material or task is
   music. A label error that does not affect counting is minor.
8. **Manuscript (FR-008)**: run `python -I docs/lab/paper/tools/reread_audit.py cites CXX`. It prints, per counted work
   of your claim, the manuscript lines matching the first-author surname (folded to ASCII, case-insensitive) within 40
   characters of the year (a/b suffix allowed; the year may sit on the next line). Every printed line for a work MUST
   appear in that link's `manuscript` list, with verdict ok, minor, major, or `false_match` (the line cites a different
   work). Also search the whole pinned manuscript (body, tables, captions, footnotes, appendices) for further citations
   the matcher misses (other surname spellings, citations split differently, "the authors of X") and add them. For
   each citing sentence judge only the part attributed to this work: does it say only what the source supports?
   Same-surname-and-year ambiguity is minor with a fix adding a disambiguating letter or title word. A number in the
   manuscript that differs from the source is major. Set `not_cited` true iff no check has a verdict other than
   `false_match` (then the record says the work is not cited in the manuscript).
9. **Reference entry**: find the work's entry in `## References`; `reference_entry.line` (or null), `result` "ok",
   "defect" or "absent". An error in the entry (authors, year, title, venue) is minor (`field` "reference").

## 6. Verdicts, severity and fixes (FR-005..FR-007)

- **ok**: no defect. **minor**: wording, a recoverable unit/scale slip, a reference-list error, a locator off by one
  page or section, a missing qualifier that changes no number or conclusion, a directness or music-domain label error
  that does not affect counting. **major**: a number that differs from the source beyond the rounding written, a
  quotation not in the source, a claim the source does not make, an entailment that does not follow, wrong work or
  version, no verifiable full text.
- The link `verdict` is the worst severity among its defects (`ok` iff `defects` is empty).
- **Exact-fix rule (FR-006)**: every defect has `field`, `current` (the exact current text, or "(missing)"),
  `problem`, and `fix`: the full replacement text for a text field (the whole new field value or the whole new
  manuscript sentence, ready to paste), or one named action for a non-text defect. `fix_kind` is one of
  `replace_text`, `replace_locator`, `uncount_via_review`, `refetch`. "Rephrase" or "check" is never a fix.
- **Counting (FR-007)**: for each major defect decide whether, with the fix applied, the link would still meet the
  counting rule (identity ok, locator checked, finding accurate, verdict supports the reason). If not, set the
  defect's `changes_counted` true (and use `fix_kind` `uncount_via_review` where the link should stop counting). Only
  major defects may have `changes_counted` true. You never change a count; the lead routes these to an independent
  round-14 review.
- Every manuscript check with verdict minor or major has a non-empty `fix` (the full replacement sentence) and a
  matching defect with `field` "manuscript" and the same `line`.
- **Quotation limit (FR-017)**: quote source text only to locate a check, at most 25 words per quotation (also in
  notes and `quotes[].text`); never reproduce tables, figures or passages.

## 7. Output file: `docs/lab/paper/archive/reread-audit/reread-CXX.json`

UTF-8 JSON, 2-space indent, exact field names. `reader` is `reread-CXX`; `pin` copies the manifest `_pin` commit and
`register_sha256`; one `links` item per manifest entry in manifest order. Line numbers are integers; `reference_entry.line`
and `defects[].line` are an integer or null; `numbers[].value`, `numbers[].page` and `quotes[].page` are strings.
Defects are numbered `n` = 1, 2, ... within each link.

```json
{
  "claim": "C01",
  "reader": "reread-C01",
  "date": "2026-12-04",
  "pin": {"commit": "541a5aa63529c2e68a7f053bdf3e2947de6f44e3",
          "register_sha256": "5705f398de0f0b1da30a9ded4c602b0b88f33b2909b4346450f4f56944c04b8f"},
  "links": [
    {
      "reason": "C01-R1",
      "work_key": "arxiv:2306.00110",
      "pdf": "C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2306.00110.pdf",
      "sha256_expected": "a203a761ab51f500d327131997390877d515ea85ca575b330c1d026c2392debe",
      "sha256_actual": "a203a761ab51f500d327131997390877d515ea85ca575b330c1d026c2392debe",
      "hash_ok": true,
      "text_method": "pdftotext",
      "identity": {"result": "ok", "note": "title, 7 authors, 2023 arXiv preprint match"},
      "locator": {"result": "ok", "pages": "PDF p.8 (printed p.8); PDF p.15", "note": "Table 4 on p.8; App. B.2 on p.15"},
      "numbers": [
        {"field": "finding", "value": "77.59%", "found": true, "page": "8", "note": "Table 4"},
        {"field": "finding", "value": "57.64%", "found": true, "page": "8", "note": "Table 4"}
      ],
      "quotes": [],
      "entailment": {"result": "ok", "note": "association only, as worded"},
      "directness": {"recorded": "direct", "result": "ok", "note": ""},
      "music_domain": {"recorded": true, "result": "ok", "note": "symbolic music generation"},
      "manuscript": [
        {"line": 36, "sentence": "checkable targets (Lu et al. 2023; von Rutte et al. 2023), ...", "verdict": "ok", "note": "", "fix": ""},
        {"line": 212, "sentence": "...", "verdict": "minor", "note": "drops the 21-prompt qualifier",
         "fix": "<full replacement sentence>"}
      ],
      "not_cited": false,
      "reference_entry": {"line": 801, "result": "ok", "note": ""},
      "defects": [
        {"n": 1, "field": "manuscript", "line": 212, "severity": "minor", "current": "<exact current sentence>",
         "problem": "omits that the GPT-4 arm used 21 prompts", "fix": "<full replacement sentence>",
         "fix_kind": "replace_text", "changes_counted": false}
      ],
      "verdict": "minor",
      "changes_counted": false
    }
  ],
  "totals": {"links": 1, "ok": 0, "minor": 1, "major": 0, "hash_failed": 0, "changes_counted": 0,
             "manuscript_checks": 2, "manuscript_non_ok": 1},
  "engineering_opportunities": [
    {"title": "Per-attribute adherence report after each render",
     "sources": [{"work_key": "arxiv:2306.00110", "locator": "App. B.4, Table 13 (PDF p.16)"}],
     "gap": "current code: <gap if known, else 'not checked'>",
     "proposal": "<one line>"}
  ]
}
```

(The example values illustrate the shape; take every real value from your own reading.)

Field values: `text_method` pdftotext | page_images | none; `identity.result` and `entailment.result` ok | defect;
`locator.result` ok | off_by_one | missing; `directness.result`, `music_domain.result` ok | defect;
`numbers[].field` and `quotes[].field` finding | entailment | limitations | counterevidence; manuscript `verdict` ok |
minor | major | false_match; `reference_entry.result` ok | defect | absent; defect `field` identity | locator | finding
| entailment | directness | music_domain | limitations | counterevidence | manuscript | reference | full_text;
`severity` minor | major.

`totals`: `links` = number of links; `ok`/`minor`/`major` = links with that verdict; `hash_failed` = links with
`hash_ok` false; `changes_counted` = links with `changes_counted` true; `manuscript_checks` = all manuscript entries;
`manuscript_non_ok` = manuscript entries with verdict minor or major (`false_match` and ok excluded).

## 8. Engineering opportunities (FR-014; feed RP-177)

`engineering_opportunities` holds 0 to 3 items you noticed while reading: each with `title`, `sources` (at least one,
each with a `work_key` you read and a `locator`), `gap` (the current-code gap if known, else say it was not checked)
and `proposal` (one line). They change nothing in RP-176. Do not open or edit product code to look for gaps beyond a
quick read-only look.

## 9. Self-check before reporting

```text
python -I docs/lab/paper/tools/reread_audit.py check CXX
```

It must exit 0 (its last line shows `covered=<your link count>/373 ... files=n/20`; missing links of other claims are
not violations). Violations print as `CXX <work_key> <rule>: <message>` (rules R1..R10 of the contract plus `schema`);
fix your file until none remain. The checker also recomputes each pdf's digest and compares it with `sha256_actual`.

## 10. Never

- Edit anything except `docs/lab/paper/archive/reread-audit/reread-CXX.json`: not `docs/lab/paper/evidence/literature/` (link records, review or
  red-team files), not `manuscript.md`, not the registers (`evidence-register.json`, `sources.*`), not the manifest,
  not another claim's reread file, not the tools, not tasks.md.
- Commit, stash, merge or switch branches.
- Move, edit, delete or re-fetch a PDF; read a file whose hash failed.
- Download anything or query any web or scholarly service; spend any budget.
- Quote more than 25 words at a time from a source.

## 11. Final report to the lead (at most 150 words)

```text
RP-176 <TASK-ID> CXX: links=N ok=a minor=b major=c hash_failed=d changes_counted=e manuscript_checks=f non_ok=g;
check CXX exit 0.
Major: <reason> <work_key> <field>: <one-line problem> (changes_counted yes/no)   -- one line per major defect
Hash failures: <work_key> ... (or none)
Opportunities: <title>; <title>; <title>
```
