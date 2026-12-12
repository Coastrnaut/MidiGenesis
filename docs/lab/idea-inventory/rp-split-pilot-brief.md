# Pilot: compact in-ledger form for split research findings (measure the real bytes)

This pilot answers Codex 11.7.164 and the PM's direction of 12-12, about 10:30.

**Budget.** docs/lab/paper/ledger.json is 366,638 bytes at main 01ca64a8a and must stay at or under 1,500,000 bytes
after the split, which leaves about 1,133,362 bytes. The findings tables are not available afterwards, so every
item must be understandable and actionable from ledger.json alone.

## Input samples

Read the tables in C:/GIT/MidiGenesis/.claude/worktrees/research-paper/docs/lab/paper/findings/ (read only). Take
the data rows below, counted after the header. These are contrasting topics.

| Record | Rows | Topic |
|---|---|---|
| RP-250 | 1-200 | reproducibility and records |
| RP-252 | 1-200 | literature |
| RP-257 | 1-200 | agents and process |

## Form

Output JSON with no indentation (`separators=(",",":")`, UTF-8, `ensure_ascii=False`), with these parts:

**`"src"`: a shared source dictionary**, one per ledger: `{"s1":"docs/lab/paper/evidence-register.json",
"s2":"blob:2c8dde004d3a", …}`. Short keys go to the most-used paths and citation keys.

**`"items"`: one object per item:**

`{"id":"P-001","parent":"RP-250","t":"<title ≤80>","q":"<question>","act":"study|decide|rule|mg|archive","acc":"<checkable acceptance>","rev":"f91f77541","f":[…]}`

- Each finding is `["<alias or alias range>","<skey>:<lines>","<claim>"]`.
- Write the claim in your own words, at most 150-200 characters. It must keep the qualifier that matters: a measured
  number, a denominator, a contradictory result, a rejected or superseded idea with its reason, or an owner
  decision.
- Merge equivalent findings into one entry. Keep all their aliases, written as `"A|B|C"` or a compact range, and all
  their locators, written as `"s1:10;s4:22"`.
- Write the question, acceptance and rationale once per item; never repeat them per finding.

**Archive items** (`act:"archive"`) hold pure duplicates, aliases and "done, kept as record" rows with no measured
result or decision. Store them as `["<aliases>","<locators>",<count>]` with no claim. Use them only when nothing
distinct would be lost.

**Granularity.** One checkable action per item. Items usually hold 3-15 findings. Do not fix the item count in
advance.

## Outputs

Write these to C:/GIT/MidiGenesis/.claude/worktrees/research-paper/docs/lab/idea-inventory/rp-split/pilot/. Run no
git writes.

- `pilot.json`: the form above, for the 600 sample rows.
- `pilot-map.tsv`, with columns `row_key  item_id  finding_index  kept_as(claim|merged|archive)`. Every sample row
  appears exactly once.
- `pilot-report.md`, which gives:
  1. **Bytes:** the real serialized bytes of `pilot.json`, split into src dictionary, item headers, findings and
     archive.
  2. **Per-row bytes and projection:** bytes per input row for each record, then a projection to the full set. Use
     each table's actual row count for RP-239..258, which is 5,796 rows, plus a note on the 223 addenda rows. Add
     the 366,638 bytes and give the projected ledger total against 1,500,000.
  3. **Recovery check:** pick 20 random sample rows (seed 1). For each, show that the finding, its source and its
     next decision can be recovered from pilot.json alone. Mark pass or fail, with one line of reason.
  4. **Deficit:** if the projection is over budget, give the byte deficit and list concretely what would have to
     be cut and which facts would be lost. Never silently truncate.

## Rules

- **Holdout:** never touch out/r6-holdout, the holdout backup, MidiGenesis-out/holdout or prompts/holdout.json.
  Prune "holdout" in every search.
- **Never open:** steer.md, codex-wave/exchange TSVs or docs/lab/owner/**.
- **Code:** write a short Python script for byte counting only. The grouping and claims are done by reading.
- **No builds** and no sub-agents.
- **Language:** avoid "round" and "R6"/"R7"; write "cycle".

## Final report (under 150 words)

Give the bytes per row for each record, the projected total, pass or fail on recovery, and any deficit.
