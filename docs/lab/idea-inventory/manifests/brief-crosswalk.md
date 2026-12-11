# Ledger crosswalk columns (PM 2026-12-11 ~15:40 EST, agreed with Codex review/discovery §11.7.40/41; reported by Codex as the owner's requirement)
Append three columns to every ideas.tsv row (after the 13 existing ones):
- finding_key: <path>:<lines>:<reader id> (reader id = part folder, for example w4-s21).
- crosswalk: exactly one of `a:<MG/RP id>` (verified coverage: that item's scope AND acceptance were both checked to cover the finding), `b:<MG/RP id>|new` (proposed amendment to a named item, or a new item, awaiting the owner), `c` (no destination yet).
- decision_record: for superseded, rejected, research-only or deferred findings, the ledger record that holds the decision (MG/RP id or file:line); if none exists, `propose:<one line>`.
An umbrella item whose acceptance does not match keeps the finding at b or c, never a. No allocation of ids and no ledger edits.
