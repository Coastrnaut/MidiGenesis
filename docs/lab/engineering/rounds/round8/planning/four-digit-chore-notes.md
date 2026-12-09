# Four-digit MG id chore: review notes

The chore (round8/chore-mg-four-digit, head 11187e2bb, merged into round8/integ) adds MG-1000 to MG-9999 to
mg_ledger and mg_repo_check. Research QA passed it at 11187e2bb (read-only review). The review left two non-blocking
notes. Both are Round 8 backlog and are not fixed by the chore.

(a) `tools/ledger/round.cpp:121` `isMgId` still accepts three-digit ids only. Its one use is `mapPred` (:296), which
keeps a predecessor below `first` unchanged. Every Round 8 predecessor of that kind is MG-993 or lower, so Round 8 is
not affected.

(b) `tools/ledger/commands.cpp` `fnum` (:165) and `mgIdAtLeast3` (:885) accept more than the canonical `mgid` form:
leading zeros and five or more digits. The validator keeps such ids out of the ledger. The backlog item is to repoint
both helpers at `mgid` (tools/ledger/mgid.h).
