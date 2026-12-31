// NE5' Q10 sidecar check (MG-1149 T016; q10-rule-v2 §5). The MG-1134 sidecar is compared with the rebuild, never
// used to give an origin: per exported note of a checked window, a current record with the same tuple and
// multiplicity index must name the rebuild's origin and cause, transform chain, binary identity and run label; parent
// links must resolve and must not form a cycle. Every failure here is instrument-caused (§6 step 3).
#include "q10.h"

namespace ne5::q10 {

std::vector<Failure> sidecarCheck(const Case& c, const std::vector<std::pair<Entry, int>>& exported,
                                  const std::set<int>& checkedWindows) {
    std::vector<Failure> out;
    auto fail = [&](const std::string& kind, int window, const std::string& note, const std::string& detail) {
        out.push_back(Failure{"sidecar", kind, window, note, detail, "instrument", ""});
    };
    std::map<std::string, const SideRecord*> byId;
    for (const SideRecord& r : c.sidecar)
        if (!r.noteId.empty()) byId[r.noteId] = &r;

    std::set<const SideRecord*> used;
    for (const auto& [e, k] : exported) {
        if (!checkedWindows.count(e.window)) continue;
        if (!c.sidecarPresent) {
            fail("missing_sidecar_record", e.window, e.noteId, "sidecar.jsonl absent");
            continue;
        }
        const SideRecord* cur = nullptr;
        bool supersededOnly = false;
        for (const SideRecord& r : c.sidecar) {
            if (r.tuple != e.t || r.mult != k) continue;
            if (r.state == "current") {
                cur = &r;
                break;
            }
            supersededOnly = true;
        }
        if (!cur) {
            if (supersededOnly) fail("superseded_record", e.window, e.noteId, "no current record");
            else if (c.sidecarUnparseable > 0) fail("truncated_sidecar_record", e.window, e.noteId, "record unreadable");
            else fail("missing_sidecar_record", e.window, e.noteId, "no record");
            continue;
        }
        used.insert(cur);
        if (cur->origin != e.origin || cur->causeRef != e.causeRef)
            fail("wrong_cause", e.window, e.noteId, cur->origin + " " + cur->causeRef + " != " + e.origin + " " + e.causeRef);
        if (cur->chain != e.chain) fail("wrong_chain", e.window, e.noteId, "transform chain differs");
        if (cur->identity != c.run.actualIdentity) fail("wrong_identity", e.window, e.noteId, cur->identity);
        if (cur->label != c.run.actualLabel) fail("wrong_label", e.window, e.noteId, cur->label);
        // Parent links: each must resolve; following them must never return to a record already seen.
        std::set<std::string> seen{cur->noteId};
        const SideRecord* at = cur;
        int steps = 0;
        while (!at->parent.empty()) {
            if (++steps > kMaxDepth)  // FR-011
                throw Q10Refusal("ne5.bounds", "more than 32 sidecar parents in a row in " + c.song.id);
            auto p = byId.find(at->parent);
            if (p == byId.end()) {
                fail("missing_parent", e.window, e.noteId, "parent " + at->parent + " not found");
                break;
            }
            if (!seen.insert(p->second->noteId).second) {
                fail("cycle", e.window, e.noteId, "transform chain returns to " + p->second->noteId);
                break;
            }
            at = p->second;
        }
    }
    return out;
}

}  // namespace ne5::q10
