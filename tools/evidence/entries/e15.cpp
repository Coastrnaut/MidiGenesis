// MG-947/948 (Round 7 M7): E15 entry analysis (work in progress: filled in by its migration task).
#include "entry.h"

namespace mgevidence::entries {

EntryDef e15Entry() {
    EntryDef e;
    e.id = "E15";
    e.summary = "work in progress (M7)";
    e.analyze = [](const EntryInput&) { return EntryOutput{}; };
    return e;
}

}  // namespace mgevidence::entries
