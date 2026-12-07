// E57 entry analysis (Round 7 M2, MG-936): stub until the port lands; see specs/936-*/plan.md.
#include "entry.h"

namespace mgevidence::entries {

EntryDef e57Entry() {
    EntryDef e;
    e.id = "E57";
    e.summary = "E57 (MG-936): not yet ported";
    e.analyze = [](const EntryInput&) -> EntryOutput {
        throw EvidenceError(kExitInternal, "entry.internal.not_ported", "E57 is not ported yet");
    };
    return e;
}

}  // namespace mgevidence::entries
