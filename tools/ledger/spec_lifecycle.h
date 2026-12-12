// Feature lifecycle and staged spec folder deletion (MG-1086, Round 8 F02-b; R8F02-AC04, AC06).
//
// Builds on the MG-1003 citation file (spec_history.h): a feature's Spec Kit folder is cited at an exact reachable
// commit, then removed from the active tree by an ordinary commit and merge while the citation keeps resolving.
//   mg_ledger [--root DIR] spec-lifecycle status  --citations FILE [--rev REV]
//   mg_ledger [--root DIR] spec-lifecycle plan    --citations FILE --feature ID [--feature ID ...] --out FILE
//   mg_ledger [--root DIR] spec-lifecycle dry-run --plan FILE
//   mg_ledger [--root DIR] spec-lifecycle apply   --plan FILE --citations FILE --authorization FILE
// status: one `<active|cited|retired|blocked> <id> <path>` line per ledger feature with a spec_path, then counts.
// plan: staged deletion path list (schema mg.r8.spec_deletion_plan/1) of cited, reachable, byte-identical, clean
// folders with no reader left; any SPEC_NOT_ELIGIBLE/UNKNOWN/DRIFT/DIRTY/READER line blocks and no plan is written.
// dry-run: compares the plan with `git rm --dry-run` of exactly its paths; never writes.
// apply: the authorization record (schema mg.r8.spec_retirement_authorization/1) is checked FIRST: it must be inside
// the repository, tracked and unmodified at HEAD, complete, and name the plan's SHA-256 and feature ids; otherwise
// exit 3 `SPEC_DELETE_UNAUTHORIZED` before any Git write. Then every plan and dry-run check is repeated at HEAD, the
// listed files are removed with one `git rm` per file (literal pathspecs, never recursive), and the staged change must
// equal the plan (all D). apply never commits, moves refs or pushes.
//
// Owner rule (2026-12-09, steer.md 11.10 Q5/Q6): historical spec folders of this repository are retired only after X06
// and an explicit owner amendment, in signed waves. This repository holds no authorization record, so apply refuses on
// its real tree; the tool is exercised on disposable repositories (tests/ledger_cpp/spec_lifecycle).
//
// Exit 0 ok, 1 findings or blocks, 2 usage (bad arguments, not a Git repository, malformed citation or plan file),
// 3 apply refused for authorization. Every Git call carries `-c protocol.allow=never`. Ordinary ledger commands never
// call this code.
#pragma once

#include <string>
#include <vector>

#include "ledger.h"

namespace mgledger {

int cmdSpecLifecycle(const Paths& paths, const std::vector<std::string>& rest);

}  // namespace mgledger
