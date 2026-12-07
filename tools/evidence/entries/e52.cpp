// E52 entry analysis (Round 7 M2, MG-937): stub until the port lands; see specs/937-*/plan.md.
#include "entry.h"

namespace mgevidence::entries {

EntryDef e52Entry() {
    EntryDef e;
    e.id = "E52";
    e.summary = "E52 (MG-937): not yet ported";
    e.analyze = [](const EntryInput&) -> EntryOutput {
        throw EvidenceError(kExitInternal, "entry.internal.not_ported", "E52 is not ported yet");
    };
    return e;
}

}  // namespace mgevidence::entries
