// CR-19 (living backlog, steer.md section 4): `mg_ledger backlog` and `mg_ledger allocate`.
//
//   mg_ledger [--root DIR] backlog [--state S]
//       lists the open features of .autonomy/ledger.json (every state but pass), ordered by id number, as tab-separated
//       rows: id, state, predecessors, open predecessors, group label, start label, name. Read only.
//   mg_ledger [--root DIR] backlog --write | --check [--out FILE]
//       writes (or compares, exit 1 when stale) the generated page docs/lab/engineering/backlog/backlog.md
//       (CTest governance.backlog_view runs --check).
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
