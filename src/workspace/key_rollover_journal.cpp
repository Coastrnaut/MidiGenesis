// MG-871 rollover journal events. See include/midigenesis/workspace/key_rollover_journal.h.
#include "midigenesis/workspace/key_rollover_journal.h"

#include <algorithm>

namespace mg::ws {

Status appendKeyRolloverEvent(WorkspaceStore& store, IdGenerator& ids, const ai::RolloverRecord& record, UtcTime at) {
    auto eid = ids.next<IdKind::Event>();
    if (!eid.ok()) return eid.error();
    auto tx = store.write();
    if (!tx.ok()) return tx.error();
    if (auto s = tx.value()->appendEvent(EventRecord{eid.value(), ai::kKeyRolloverEvent, std::nullopt, ai::rolloverRecordJson(record).dump(), at});
        !s.ok())
        return s.error();
    return tx.value()->commit();
}

Result<std::vector<EventRecord>> keyRolloverEvents(WorkspaceStore& store) {
    auto r = store.read();
    if (!r.ok()) return r.error();
    auto all = r.value()->events(1'000'000);
    if (!all.ok()) return all.error();
    std::vector<EventRecord> out;
    for (const auto& e : all.value())
        if (e.kind == ai::kKeyRolloverEvent) out.push_back(e);
    std::reverse(out.begin(), out.end());
    return out;
}

}  // namespace mg::ws
