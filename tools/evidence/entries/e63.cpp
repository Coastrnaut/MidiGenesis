// E63 entry analysis (Round 7 M2, MG-936): stub until the port lands; see specs/936-*/plan.md.
#include "entry.h"

namespace mgevidence::entries {

EntryDef e63Entry() {
    EntryDef e;
    e.id = "E63";
    e.summary = "E63 (MG-936): not yet ported";
    e.analyze = [](const EntryInput&) -> EntryOutput {
        throw EvidenceError(kExitInternal, "entry.internal.not_ported", "E63 is not ported yet");
    };
    return e;
}

}  // namespace mgevidence::entries
