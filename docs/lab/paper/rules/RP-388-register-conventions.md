# Register and screening conventions

Files named here that are missing from this branch (working notes, findings, finished specs) are on branch `research/paper`.

Owner of this file: research (RP-388, RP-591, RP-385; written 2026-12-12 under `specs/rp-723-ledger-hygiene`).
It says how to write the literature records so that a tool can read them: the claim records
(`docs/lab/paper/evidence/literature/C*.json`), the per-claim screening files, and the review files. The registers
built from them (`sources.csv`, `sources.json`, `SOURCES.md`, `screening.csv`, `claim-evidence-matrix.csv`,
`redteam-register.json` and `.md`, `validation-report.md`) are generated: never edit them by hand; fix the claim
record or the review file and rebuild. Changes to the builder are engineering asks (listed in
`specs/rp-723-ledger-hygiene/status.md`).

These conventions apply from 2026-12-12 to new and edited rows. Old rows stay as written until a dated clean-up
item edits them, and the builder only warns about old rows.

## 1. One key per work

- Each work has exactly one `work_key` across all claims. Use the first form on this list that exists: DOI
  (`doi:...`, lower case), then arXiv id (`arxiv:NNNN.NNNNN`, no version), then ACL Anthology id (`acl:...`).
- An arXiv paper that also has an arXiv DOI (`doi:10.48550/arxiv...`) uses the `arxiv:` key, never the DOI.
- Before adding a work to a claim, look it up in `sources.csv` by title; if it is there, reuse that key.
- Examples found by review (RP-591 finding i22313): Atil 2024 appears as `arxiv:2408.04667` and
  `doi:10.48550/arxiv.2408.04667`; ChatMusician as `acl:2024.findings-acl.373` and its DOI. Each should have one key.

## 2. One contrary entry per work per scope

- A work is listed at most once as contrary in one scope (a claim, or one reason). If it argues against two points,
  give one entry with both points in its text.
- Examples found by review (RP-388 finding i41802): groupware twice in C07-R3, Transaction Concept twice in C07,
  Pop Music Transformer in C16-R1, MuseGAN in C16-R2, Expressive Performance three times in C16-R3.

## 3. review_status codes

`review_status` on a contrary or red-team entry is one of four codes, written exactly:

| Code | Meaning |
|---|---|
| `reviewed` | An independent reviewer read the work and the entry was kept as written. |
| `accepted-as-contrary` | The reviewer agreed it argues against the claim; the claim's answer is recorded. |
| `awaiting-re-review` | The entry changed after its review; it needs another read. |
| `unreviewed` | No reviewer has read it yet. |

Any explanation goes in a separate `review_note` field, never in the code. Reports show the code and the note in
full; they do not cut text at 80 characters (RP-388 finding i7658).

On 2026-12-12 the older long texts were moved into `review_note` word for word (one link in C05 already had a note, so its
older text is in `review_history`). The code was taken from the opening words of the old text. An old text such as
"reviewed: contrary, accurate" therefore became `reviewed`, not `accepted-as-contrary`; read the note for the difference.
Whether a link counts is in `counted` and the review files, never in this code.

## 4. Answer codes for red-team findings

Every red-team finding gets one answer code. The code describes the change the finding caused, whenever that change
was made.

| Code | Meaning | Example |
|---|---|---|
| `a` | Answered with no change to the claim: a rebuttal backed by checked evidence, or a reasoned refusal (for example, a suggested work was not merged because it could not be verified). | "The cited study measures X, not Y; see locator." |
| `b` | The claim was narrowed or reworded. | "Holds for MIDI only" added. |
| `c` | The point was conceded: stated as a limitation, or the suggested evidence was checked and merged. | A missed supporting study merged as a counted link. |
| `d` | The reason or claim was dropped or replaced. | Reason R3 replaced. |

Two cases that were coded differently before (RP-591 finding i22341, from the C10 review of the fourth review pass):

- "Already fixed in an earlier pass": use the code of that earlier fix (usually `b`) and name its commit. Not `a`.
- "Unverified lead not merged": `a` (a reasoned refusal). It is not a concession (`c`) and not a narrowing (`b`).

## 5. Screening reversals: the `supersedes` link

- A screening decision is never edited in place. A reversal (deferred then read, wrong arXiv key, an exclusion
  undone) is a new row whose `supersedes` field names the earlier row by `work_key`, `stage` and its earlier
  `decision`, and whose `reason` starts with what changed (RP-388 finding i41903).
- Text form (2026-12-12): `<work key> <stage> <decision>`, with one space between the parts. It is read from the right: the last
  word is the decision, the word before it the stage, and everything before that the work key, because a key may hold
  spaces (one row in `screening.csv` does). The named row must be earlier in the file, for the same work key and the same
  `claim_reason`, and its decision must differ from the new one.
- The builder keeps both rows in the history and counts only the newest row of each chain.

## 6. Directness

- Each counted link has one directness value, `direct` or `indirect`, written in the claim record. The matrix is built
  from the claim record and must agree with it. A disagreement means the matrix is stale: rebuild it, do not edit it
  (RP-388 finding i41904: Theme Transformer is direct in `C02.json` and indirect in the matrix).

## 7. The project's own experiments are internal evidence, not literature

- MidiGenesis experiments (X1 to X8, later experiment entries, engineering measurements) are never entered as
  literature works. They go in a separate `internal_evidence` list in the claim record, keyed `midigenesis:<entry>`
  (for example `midigenesis:x7`), with the manuscript section and the committed result file.
- Internal evidence is excluded from literature counts, from `sources.csv`, `sources.json` and `SOURCES.md`, from the
  bibliography, from contrary lists and from red-team contrary tallies. The paper cites it as the project's own
  result, with its exploratory status.
- Current case (RP-385): "paper x7 (repository experiment, not literature)" is a contrary work for C14-R1 in
  `C14.json` and so appears in `sources.csv`, `SOURCES.md`, `sources.json` and the red-team register. It should move to
  `internal_evidence` in `C14.json`, then the registers are rebuilt. This needs the builder to know the new list
  (engineering ask); until then the entry stays and this section records that it is not literature.

## 8. What the builder and the validation report must show

The builder warns, and the validation report lists, each of these. Writing the checks is engineering work.

1. A work key used in more than one form across claims (section 1).
2. A work listed more than once as contrary in one scope (section 2).
3. A `review_status` outside the four codes (section 3), and a red-team finding with no answer code or a code outside
   a to d (section 4).
4. A screening reversal without a `supersedes` link, or a link to a row that does not exist (section 5).
5. A directness value that differs between claim record and matrix (section 6).
6. Internal evidence entered as a literature work (section 7).
7. A link that counted at the previous build and does not count now, with the reason (RP-591 finding i22323: seven
   links moved to a new revision without `source_url` and silently stopped counting).
8. Each `supports` link that is not counted, with the reason (RP-388 finding i42412: matrix row C01-R2,
   `arxiv:2609.23742`, has an empty bibkey).
9. A `verdict_proposed` that was not applied: the report lists it as "proposed, not applied" until the integrator acts
   on it (RP-591 finding i22513: a proposed downgrade of Tam to partial had no effect until restated).
10. The count of links without any review, which should be 0 (rev09 proposal). At 130dbf97c the report shows 10.

## 9. Wording proposals from reviewers

A reviewer's proposed edit is applied only after two checks (RP-591 finding i22503):

1. The text to be replaced exists, word for word, in the target file.
2. Every count in the new wording is recounted from the source table, and the recount is written beside the proposal.

Example: a reviewer proposed "five of six listed pairs"; the source table had six differing pairs of seven, and the
wrong count spread to eight places before it was caught.

## 10. Two fields on every link record (RP-279)

- `music_domain` is `true` or `false`, never empty and never text. `true` means the work studies music. Checked on
  2026-12-12: all 501 link records have it. Of the 535 contrary entries 141 lack it; they are older entries, get it when
  edited, and no count uses it.
- `text_method` says how the text was read when the archived copy is not a PDF: `xml_text`, `markdown_text`,
  `html_text` or `docx_text`. A record without the field was read from a PDF. The full re-read of 2026-12-04
  recorded the method for each of its 373 links (`../archive/reread-audit/reread-C*.json`), but the claim records do
  not carry it yet. The values to add, from that re-read:

| Reason | Work | Archived copy | `text_method` |
|---|---|---|---|
| C03-R2 | doi:10.3389/fpsyg.2023.1158172 (Agres et al.) | .xml | `xml_text` |
| C07-R1, C07-R2, C07-R4 | doi:10.1016/j.softx.2026.103158 | .md | `markdown_text` |
| C10-R3 | doi:10.1109/proc.1975.9939 | .html | `html_text` |
| C13-R4, C14-R4 | doi:10.1136/bmj.b2393 | .xml | `xml_text` |
| C19-R4 | doi:10.31234/osf.io/wtd8n | .docx | `docx_text` |
| C20-R1 | doi:10.1007/s10664-021-09961-9 | .xml | `xml_text` |
| C20-R3 | doi:10.1073/pnas.2304862120 (not in that re-read; from the file type of its archived copy) | .xml | `xml_text` |
