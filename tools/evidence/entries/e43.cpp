// E43 entry analysis (Round 7 M2, MG-935): stub until the port lands; see specs/935-*/plan.md.
#include "entry.h"

namespace mgevidence::entries {

EntryDef e43Entry() {
    EntryDef e;
    e.id = "E43";
    e.summary = "E43 (MG-935): not yet ported";
    e.analyze = [](const EntryInput&) -> EntryOutput {
        throw EvidenceError(kExitInternal, "entry.internal.not_ported", "E43 is not ported yet");
    };
    return e;
}

}  // namespace mgevidence::entries
