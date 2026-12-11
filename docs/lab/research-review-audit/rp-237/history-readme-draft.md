# Draft: README for `docs/lab/history/` (RP-237)

Draft only, 2026-12-10 (EST). Becomes `docs/lab/history/README.md` when the move is made; counts are refreshed then.

---

# History

This folder keeps finished research records: reviews, audits, agent reports, dated plans and old paper material. They
are kept because later work and past decisions point to them. Nothing here is a current instruction. Current work is in
the feature backlog and the research ledger (`docs/lab/paper/ledger.json`).

## Finding a record by its old path

Every record keeps its path below `docs/lab/`. A record that was at `docs/lab/<path>` is now at
`docs/lab/history/<path>`. For example, an audit report once at `docs/lab/research-review-audit/agents-1210b/b56.md`
is now at `docs/lab/history/research-review-audit/agents-1210b/b56.md`. Files are byte for byte the same as before the
move (sha256 checked).

## What is here

| Group | Records | What they are |
|---|---:|---|
| research-review-audit | 361 | audit and review outputs, agent reports, steering exchanges, option papers |
| paper archive | 56 | earlier paper drafts and literature review material |
| round7 notes | 5 | dated design notes from December 2026 |
| process cleanup | 2 | dated cleanup notes from December 2026 |

(Counts at drafting; 424 in all.)

## Records kept in their old place

Some records cannot move, because something outside them depends on the exact path. They stay where they are, each for
one of these reasons (a record with several reasons is counted under the first one):

| Reason | Records | Why the path must stay |
|---|---:|---|
| registration path | 3 | the registration check compares these paths by name (`paper/deviations.md`, `paper/v2/deviation-log.md`, `round6/experiments-r6.md`) |
| hash-pinned or named by a manifest | 51 | a manifest or preregistration file records the path and its sha256 |
| read by code | 5 | a tool or test opens the file by path |
| cited by a spec folder | 49 | a finished feature's spec names the path, and finished specs are never edited |
| cited by a ledger record | 1 | the ledger keeps the path as evidence of a past state |

The parked documentation-system record (`process/documentation-modernization.md`) also stays; it is counted above under
"cited by a spec folder". Six more records read by engineering documents move only together with engineering's paired
change. The full list, with every reason, is `docs/lab/research-review-audit/rp-237/move-table.tsv` (or its moved
copy here).
