# Research ledger: schema, writing rules and checks

Files named here that are missing from this branch (working notes, findings, finished specs) are on branch `research/paper`.

Owner of this file: research (RP-723, RP-591; written 2026-12-12 under `specs/rp-723-ledger-hygiene`).
It describes `docs/lab/paper/ledger.json` as it is, the rules for writing it, a proposed next version and the checks
a tool should run. It changes no ledger record. Counts below were read at commit 130dbf97c.

## 1. What the file is

The research ledger lists every research item (`RP-NNN`): its question, what counts as done, its status and its
evidence. It is separate from the engineering ledger (`.autonomy/ledger.json`, `MG-NNN`, written with `mg_ledger`).
Research never writes MG ids or engineering status. No tool or test reads the research ledger today (b16 section
1.1), so the rules below are kept by the writer and by the checklist until the check in section 5 exists.

## 2. Top-level keys

| Key | Meaning |
|---|---|
| `schema` | Always `midigenesis.paper.ledger.v1` for this version. |
| `scope` | One line: computational only, no participant research. |
| `baseline` | The full commit the paper's baseline was pinned at. |
| `baseline_note` | Why that commit was chosen and what changed before it. |
| `current` | The item being worked on, or null. |
| `next_action` | One paragraph: the next step of the open work. |
| `features` | The list of items (771 at 130dbf97c). |
| `history` | Dated events, oldest first. Each is `{date, event}` or `{date, event, feature}`; one early entry is a plain dated string and is kept as written. |
| `split` | `note` (how the 2026-12-12 split was made) and `src` (the dictionary that decodes finding locators; key `@a` is the legend). |

## 3. Item keys

Every item has `id`, `title`, `acceptance`, `status` and `evidence`. The other keys depend on when the item was made.

| Key | Present on | Meaning |
|---|---|---|
| `id` | all | `RP-` and a number. Unique; never reused. |
| `title` | all | Full title in words, never "same" or a cut-off sentence (rule W2). |
| `acceptance` | all | What must be true, in files, for the item to be done. |
| `status` | all | One of the status words in section 4. |
| `evidence` | all | List of committed file paths (with line numbers where useful) that show the acceptance is met. Empty while pending. |
| `outcome` | items decided since 2026-12-12 | One line: what the work found, or why the item is still open or blocked. |
| `kind` | most | What sort of work: research, evidence, research-result, argument, redteam, engineering-support, analysis, audit, review, cleanup, experiment, writing, paper. |
| `priority` | most | P0 to P3 (one older item says "high"; read it as P1). |
| `parent` | split items | The older item whose findings this item took over. |
| `question` | split items | The question the item answers. |
| `action` | split items | `rule` (write a rule), `study` (measure something), `mg` (hand to engineering), `decide` (needs an owner ruling). |
| `rev` | split items | The commit at which the finding locators were read. |
| `findings` | split items | List of finding triples (section 6). |
| `spec` | older items | The item's `specs/rp-*` folder. |
| `progress` | older items | Free-text progress. Must be cleared or closed when the item is done (rule W1). |
| `blockers` | older items | What stops the item; kept as history after it closes. |
| `blockers_history` | one item | Earlier blockers kept for the record. |
| `baseline` | evidence items | Link counts before the work: `{verified, direct}`. |
| `description` | some older items | Longer statement of the item. |
| `findings_table`, `findings_rows` | 80 items | Path of a findings table on `research/paper` and its row count. |
| `superseded_by` | superseded items | Where the work went. |
| `note` | one item | Free note. |

A new key needs a line in this table in the same commit.

## 4. Status words

Only these words are used: `pending`, `in_progress`, `done`, `superseded`. ("blocked" appears in old history text;
it is no longer a status. A blocked item stays `pending` and names its blocker.)

- `done` means every part of the acceptance line is met by committed files named in `evidence`. An item that waits on
  an owner ruling, engineering code or a ledger edit is not done.
- `superseded` needs `superseded_by`.

## 5. Writing rules

- **W1** A done item reads as done: no open progress text, counts that match its closing review, full title (RP-485
  finding i41760).
- **W2** Titles are full sentences or phrases about the item, not "same" and not a cut-off claim text (RP-591 findings
  i22263, i22279).
- **W3** When a claim is reworded or denied, the titles and acceptance lines that quote it are updated in the same
  commit, or a dated note says the old wording is historical (RP-591 findings i22274, i22279).
- **W4** An acceptance line must test something: a count, a file, a named check. "Raise to 3 links (target 3) when it
  is already 3" tests nothing (RP-591 finding i22263).
- **W5** Evidence paths are committed files. Never a scratchpad (RP-485 finding i41336).
- **W6** Corrections follow `docs/lab/paper/rules/RP-485-record-correction.md`.
- **W7** One writer at a time; changes from other branches arrive as listed line edits and are applied by the
  coordinator (as the 2026-12-12 ledger updates were).

## 6. Finding triples

Each finding is `[aliases, locators, claim]`. Aliases and locators are lists joined with `|` and paired by position
(the first alias goes with the first locator). A locator is `<src key>:<lines>`; the src key is looked up in
`split.src` to get the file, read at the item's `rev`. The full legend is `split.src["@a"]`. Findings are never
rewritten after the split; a finding found wrong gets a dated correction (rule W6).

## 7. Proposed next version (v2; not in force)

This is research's proposal (b16 option C). It applies only after the owner rules (section 9) and only to new items;
v1 items stay as written.

- `schema`: `midigenesis.paper.ledger.v2`.
- `status`: the four words above, checked.
- `spec_commit`: the commit at which the item's spec folder can be read (folders may live only on a branch).
- `closed_by`: `{commit, files: [{path, sha256}]}`, written when the item is done; the sha256 is of the file bytes as
  committed (not the Git blob id).
- `links`: list of `{mg: "MG-NNNN", relation: "handed-off" | "depends-on" | "verifies"}`.
- On the engineering side, an MG entry that came from research carries one note line of the form `source: RP-NNN`.

## 8. Checks a tool should run (read-only)

Each check reads the ledger and the repository and changes nothing. Each must fail on the planted bad copy named.
Writing the tool is engineering work (asks in `specs/rp-723-ledger-hygiene/status.md`).

| Check | Fails when | Planted bad copy |
|---|---|---|
| C1 File reads as JSON with the top-level keys of section 2 | parse error or missing key | file cut short by one brace |
| C2 Ids unique and of the form RP plus a number | a repeated or malformed id | RP-385 copied twice |
| C3 Status is one of the four words | any other word | one item with `blocked` |
| C4 Every key is listed in section 3 | an unknown key | one item with `stauts` |
| C5 Done items have evidence, no open progress and a full title | empty evidence, "same" title | RP-094 as it is today |
| C6 Evidence paths exist at the ledger's commit | missing path or scratchpad | RP-164 as it is today |
| C7 Superseded items name `superseded_by`; parents named in `parent` exist | dangling name | parent RP-9999 |
| C8 Finding locators decode with `split.src` | unknown src key | locator `s99999:1` |
| C9 (v2) `closed_by` files match their sha256; `spec_commit` exists; linked MG ids exist | any mismatch | one byte changed in a closed file |
| C10 (engineering ledger) `source: RP-NNN` notes are well formed and name an existing RP id | malformed or unknown id | `source RP-12` |

## 9. Open owner decision (RP-723)

Not ruled. Decide card 5 (`docs/lab/idea-inventory/owner-packet/decide.md`) asks: should research keep its own
ledger, where should it live, and what checks it?

- A (research's recommendation): separate RP ledger, all eight Spec Kit skills for RP items, the file moves to
  `.autonomy/research-ledger.json` after the cycle-8 engineering work merges, one read-only check (section 8) plus the
  `source: RP-NNN` lint.
- B: one shared ledger with two id spaces.
- C: keep it as it is, with no check.

Until the owner rules, the file stays at `docs/lab/paper/ledger.json` and v1 applies. A lighter Spec Kit profile for
doc-only work would need its own owner amendment (RP-723 finding i43955). Retiring spec folders already has an owner
rule (CLAUDE.md, Spec Kit section: only after X06 and an explicit amendment, readers first, in signed waves); this
file adds nothing to it.

## 10. Fixed items for every research Spec Kit checklist

Copy these nine items into each research checklist and tick them before analyze (RP-723 finding i10519, from b16
section 3.3):

1. The frozen and registered files the task could touch are listed, with sha256, and the plan says they stay unchanged.
2. Outcome-blind: rules fixed and hashed before outcomes are read, or "not applicable" with a reason.
3. Holdout: no holdout path is read, and every search under `out/` or the repository root leaves it out first.
4. Sources are primary; each has source, claim and limitation; quotes stay short.
5. No made-up listening or human evidence; one listener is reported as one listener.
6. No paid call, or the owner's cap and key are named.
7. Every number says whether it is exploratory or confirmatory.
8. The evidence file for each requirement is named, with the commit that will hold it.
9. Hand-offs to engineering name the proposed change and its acceptance test; research writes no MG id itself.
