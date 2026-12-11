# Data model: MG-1099 zero-deletion pilot

## Count record ([count-record.md](count-record.md))

| Field | Meaning | Version 1 value |
|---|---|---|
| commit | the commit the rule was applied to | 597bcf91886d61584134c2e1132257e5e3b81704 (`origin/round8/integ`) |
| rule_version | [contracts/counting-rule.md](contracts/counting-rule.md) version | 1 |
| headline | in-count files under the owner rule | 2,898 |
| union_with_specs | headline plus every file under `specs/` | 13,536 |
| out_of_count | in-scope files outside the count, by reason | 545 (511 test inputs and CI/tool data, 8 registration-named test inputs, 26 tool config) |
| protected | in-count files that are keep untouched | 771 (plus 8 out-of-count test inputs and 10,058 spec files) |
| unknown | R99 rows | 0 |
| q7_prose | in-count prose-like files | 1,012 (249 protected, 164 generated) |
| tsv_sha256 | sha256 of both TSVs as committed (LF) | in count-record.md |

Validation: headline + out_of_count = rows in `disposition-list.tsv` (3,443); the spec-folder file column sums to
10,638; unknown must be 0 for a complete count.

## Disposition row (`disposition-list.tsv`, tab-separated, header line, sorted by path)

| Column | Values |
|---|---|
| path | tracked path at the commit |
| rule | R01..R27, R17a, R17b, R99 (the first matching rule) |
| class | rule class (see the contract) |
| disposition | keep / keep untouched (protected) / merge into <target> / retire / generated / out of count / unknown |
| target | merge target or condition; `-` when none |
| owner | engineering / research / research (proposal, research to confirm) / PM / owner |
| in_count | 1 counts under the owner rule, 0 does not |

The reason for a row is its rule's reason in the contract; protection rows name their protection source there.

## Spec folder row (`spec-folders.tsv`)

| Column | Values |
|---|---|
| spec_folder | `specs/<folder>` |
| files | tracked files in the folder |
| ledger_state | pass / pending / blocked (from `.autonomy/ledger.json` at the commit) or `research ledger` for `rp-*` |
| disposition | keep untouched (protected) for pass and `rp-*`; keep otherwise |
| owner | engineering for `NNN-mg-*`, research for `rp-*` |

All spec folders are outside the owner-rule headline (OD-R8-5) and retire only through Q6 signed waves.

## Duplicate group (count-record.md section 4)

| Field | Meaning |
|---|---|
| group | the overlapping instructions or navigation |
| paths | members |
| canonical | the one proposed canonical target |
| history | what stays reachable (git ref, record) |
| loss blocker | content that would be lost, or "none found" |

## State of a disposition (lifecycle, beyond this pilot)

proposed (this pilot) -> reconciled (research MAP for research rows; PM review) -> reader-migrated (R16/R17b cleared)
-> owner-approved (per path, after X06) -> applied in a wave -> re-counted (new record). The pilot reaches only
"proposed".

## Projection group (count-record.md section 9)

- Fields: step number, group (the record 1 rows it covers, by rule), arithmetic line, running total, earliest stage
  (Round 8 on main, or after X06), proposed id (section 12).
- Validation: the arithmetic lines take 2,898 to the projected total with 0 difference; every in-count row of record
  1 belongs to exactly one group; research-owned rows are projected with research's figures (FR-014, FR-017).
