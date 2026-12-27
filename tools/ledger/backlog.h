// CR-19 (living backlog, steer.md section 4): `mg_ledger backlog` and `mg_ledger allocate`.
//
//   mg_ledger [--root DIR] backlog [--state S]
//       lists the open features of .autonomy/ledger.json (every state but pass), ordered by id number, as tab-separated
//       rows: id, state, predecessors, open predecessors, group label, start label, name. Read only.
//   mg_ledger [--root DIR] backlog --write | --check [--out FILE]
//       writes (or compares, exit 1 when stale) the generated page tests/resources/generated/engineering/backlog/backlog.md
//       (CTest governance.backlog_view runs --check).
//   mg_ledger [--root DIR] backlog --recordable [--open-labels LIST] [--json]
//       MG-1143 (CR-08): the ids that may be recorded now. Graph closure as premerge (every predecessor passed, every
//       enforced later-id edge passed), then the start label of .autonomy/backlog/start-labels.tsv
//       (start_labels.h) must be among the labels opened for this run (LIST: comma-separated PRE, WIN, X06, T6,
//       AFTER-PAID-WINDOW; default PRE). Prints four sections: "open labels:", "recordable:", "held:" (id, label,
//       reason; "unlabelled" when the id has no row) and "graph open:" (id, first open predecessor), ids in number
//       order; --json prints the same as one object. Read only; there is no per-id override. Excludes --state,
//       --write, --check and --out. Exit 1 when a label row is refused (stderr names the row), 2 on usage errors.
//   mg_ledger [--root DIR] allocate [--count N]
//       dry run (the default): prints the next free MG id(s) after every ledger record and plan heading, skipping the
//       reserved MG-994..MG-999. Nothing is written.
//   mg_ledger [--root DIR] allocate --apply --name T --slug S --deps LIST --scope T --acceptance T --note T
//                                   [--phase T]
//       appends one plan entry for the next free id to docs/lab/engineering/backlog/plan.md (created on first use; read
//       by the plan parser and `mg_ledger bind` after the earlier plans; an MG_PLAN_PATH plan instead), its pending
//       ledger record (the note kept in its notes) and raises the ledger's "backlog" block count (MG-3434: one
//       consolidated backlog; created at the first id when absent). No append declaration and no append manifest is written;
//       --manifest is a usage error. Refused, with nothing written, when the backlog block is malformed or the result
//       adds a validator violation.
//       Without --apply the same arguments run the same checks and print the plan entry that would be written. Every
//       form is refused while the plan has an id without a ledger record (a run ended between the plan and the ledger).
//       Writing commands take the ledger's lock first; see holdLedgerLock in ledger.h.
//   mg_ledger [--root DIR] allocate --from-tsv FILE [--apply]
//       chore ledger-batch-amend: many entries with one ledger load and one write. FILE has one tab-separated row per
//       entry: key, name, slug, deps, scope, acceptance, note[, phase] (phase defaults to Backlog; blank lines and
//       lines starting with '#' are skipped). The ids, plan entries, records and backlog count are the ones the rows given
//       in order to single `allocate --apply` calls would give (deps may name an id allocated by an earlier row).
//       Prints "key<TAB>id" per row. All or nothing: any bad row refuses the batch with nothing written. Without
//       --apply it is a dry run that prints the ids.
//   mg_ledger [--root DIR] amend-acceptance --from-tsv FILE [--apply]
//       chore ledger-batch-amend: FILE rows are mg_id, mode (add|replace), ac_text, note. add appends " | ac_text" to
//       the record's acceptance, replace sets it; the note is appended to the record's notes. Only those two fields of
//       the ledger record change (never the state or the plan entry). Refused, with nothing written, for
//       an unknown id, a passed id or a gate-recorded id (evidence or source_revision set; cycle-time rule 8), a bad
//       mode or text, or a new validator violation. One ledger load and one write. Without --apply a dry run.
//   mg_ledger [--root DIR] note --from-tsv FILE [--apply]
//       chore ledger-batch-amend: FILE rows are id, note. Each row does what `set ID <its current state> --note NOTE`
//       does (note appended, started_utc filled when empty, updated_utc set); passed ids included, the state and
//       every other field unchanged. Unknown ids, empty notes and validator problems of the noted ids refuse the
//       whole batch with nothing written. One ledger load and one write. Without --apply a dry run.
//   mg_ledger [--root DIR] respec --from-tsv FILE [--apply]
//       FILE rows are id, new spec_path, note. Corrects the spec_path of a feature whose ledger record names a folder
//       that does not exist (validate refuses its pass otherwise). The record gets the new path and the note, with the
//       old and the new path added to it; no other field changes. Refused, with nothing written, for: an unknown id, an
//       id named twice, a passed or an archived feature; a path that is not specs/<name> with the id's number at the
//       start of <name>, written as in the id (138-..., 0138-... is refused); a folder that does not exist (upper and
//       lower case count) or lacks spec.md, plan.md, tasks.md or checklists/requirements.md; a path another feature
//       has; the path the feature already has; an empty note; a new validator violation. Without --apply a dry run.
//
// Exit codes: 0 ok, 1 refused or internal error, 2 usage error.
#pragma once

#include "ledger.h"

#include <string>
#include <vector>

namespace mgledger {

int cmdBacklog(const Paths& paths, const std::vector<std::string>& rest);
int cmdAllocate(const Paths& paths, const std::vector<std::string>& rest);
int cmdAmendAcceptance(const Paths& paths, const std::vector<std::string>& rest);
int cmdNote(const Paths& paths, const std::vector<std::string>& rest);
int cmdRespec(const Paths& paths, const std::vector<std::string>& rest);

}  // namespace mgledger
