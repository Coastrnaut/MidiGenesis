# Research-ledger homes for c-research and c-none findings: design v1

Owner ruling (relayed verbatim by the PM, ~18:10 EST 2026-12-11): "research and information only findings needs to go into the research ledger for further anaylsis".

## Scope

This design covers every row classed c-research or c-none, from all three readers:
- research: merged/c-subtypes.tsv, after the second pass;
- engineering: the lead's c rows on review/discovery, 224 research and 201 none;
- Codex: its crosswalk c rows, as the crosswalk marks them.

c-theme residuals that re-map to `a`, `b` or `b:new` keep their MG destinations. Only their `c` residuals come here.

## Records

**Grouping:** one RP record per research question where the row already cites an RP question. Otherwise one record per source-folder group:
- paper/evidence;
- paper/literature;
- engineering/research;
- lanes and run outputs;
- round plans;
- specs;
- docs/lab other.
This gives about 10-20 new RP records.

Rows that cite an existing RP question go to that RP as an addendum list. No new record is made for them.

**Ledger entry fields:** each RP entry in docs/lab/paper/ledger.json follows the usual fields (id, title, kind research, priority, acceptance, status pending, spec path, description). Its description names:
- the research question;
- the further analysis it needs, for example re-read against the run evidence, literature check, a measurement with offline binaries, or an owner decision;
- the findings table file.

**Findings table:** each record has one, at docs/lab/paper/findings/RP-NNN.tsv. It holds one line per source row, so every row stays individually addressable:
`row_key reader source_path lines summary subtype rationale reopen_if`
- `row_key` is `path:lines:reader:id`;
- `reopen_if` is a concrete event that would turn the row into an MG item, such as a recorded run contradicting it, or an owner decision;
- funding rows keep `funding: owner` and are reopened only by the owner.

The ledger stays small, while each row stays visible in a reviewable table.

**Acceptance per record:**
- every listed row has a rationale and a reopen_if;
- the named analysis is done, or an owner ruling is recorded;
- each row ends as one of: closed (information only, kept), proposed (to engineering as a new MG ask, with evidence), or reopened.

## Crosswalk update

- Each source row's crosswalk value becomes `r:<RP id>`. Research rows change in merged/ideas.tsv on research/paper, which is synced to review/discovery. Engineering and Codex rows change only on review/discovery, by their owners or by research with a note.
- E3 closes when no c-research or c-none row lacks an `r:` value.

## Flow

1. Wait for the second pass of c-subtypes, then build one combined input table from the three readers.
2. Group the rows, then allocate the RP ids in order from RP-239. Bind them as pending entries in the research ledger with spec paths specs/rp-NNN-<slug>. Each record later runs the eight Spec Kit skills before any analysis is recorded.
3. Write the findings tables, then set the `r:` values and report the counts.

## Placement (PM, accepted with one rule)

- **To main,** when research/paper next merges: the RP entries in docs/lab/paper/ledger.json and their spec folders, as the normal flow requires.
- **Stays on research/paper and review/discovery** until the owner's final cleanup: docs/lab/paper/findings/RP-NNN.tsv. Each RP entry's description names the branch path of its findings table, for example `research/paper:docs/lab/paper/findings/RP-239.tsv`.
- Any merge of research/paper into main excludes docs/lab/paper/findings/, as it already excludes docs/lab/idea-inventory/.

## Measurement-weakness rule (Codex 11.7.69 item 4; joint)

- A measurement weakness that changes a claim gets a linked RP findings row: the claim, the weakness, and the RP's analysis question.
- A weakness that only sets how a feature must be tested is not an RP row. It attaches to that MG item as an acceptance precondition, sent to engineering.
