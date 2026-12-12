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
//       enforced later-id edge passed), then the start label of docs/lab/engineering/backlog/start-labels.tsv
//       (start_labels.h) must be among the labels opened for this run (LIST: comma-separated PRE, WIN, X06, T6,
//       AFTER-PAID-WINDOW; default PRE). Prints four sections: "open labels:", "recordable:", "held:" (id, label,
//       reason; "unlabelled" when the id has no row) and "graph open:" (id, first open predecessor), ids in number
//       order; --json prints the same as one object. Read only; there is no per-id override. Excludes --state,
//       --write, --check and --out. Exit 1 when a label row is refused (stderr names the row), 2 on usage errors.
//   mg_ledger [--root DIR] allocate [--count N]
//       dry run (the default): prints the next free MG id(s) after every ledger record and plan heading, skipping the
//       reserved MG-994..MG-999. Nothing is written.
//   mg_ledger [--root DIR] allocate --apply --name T --slug S --deps LIST --scope T --acceptance T --note T
//                                   [--phase T] [--manifest P]
//       appends one plan entry for the next free id to docs/lab/engineering/backlog/plan.md (created on first use; read
//       by the plan parser and `mg_ledger bind` after the earlier plans; an MG_PLAN_PATH plan instead), its pending
//       ledger record (the note kept in its notes) and the
//       regenerated append manifest; refused, with nothing written, when the result adds a validator violation.
//       Without --apply the same arguments print the plan entry that would be written.
//
// Exit codes: 0 ok, 1 refused or internal error, 2 usage error.
#pragma once

#include "ledger.h"

#include <string>
#include <vector>

namespace mgledger {

int cmdBacklog(const Paths& paths, const std::vector<std::string>& rest);
int cmdAllocate(const Paths& paths, const std::vector<std::string>& rest);

}  // namespace mgledger
