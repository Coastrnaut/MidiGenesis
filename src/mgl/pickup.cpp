// MG-831 (R6-255, RP-178 F4-04): silent-pickup warning (see header).
#include "midigenesis/mgl/pickup.h"

namespace mg::mgl {

std::vector<Diagnostic> pickupEmptyDiagnostics(const Document& doc) {
    std::vector<Diagnostic> out;
    if (!doc.pickup) return out;
    for (const auto& p : doc.patches)
        for (const auto& op : p.ops)
            if (op.op == "note" && op.at && op.at->bar == 0) return out;
    const std::string track = doc.tracks.empty() ? std::string("<track>") : doc.tracks.front().name;
    Diagnostic d;
    d.severity = Severity::Warning;
    d.code = "mgl.compile.pickup_empty";
    d.message = "PICKUP " + doc.pickup->toString() +
                " adds a bar 0, but nothing is written into it: sections, themes and engines start at bar 1, so the pickup stays silent";
    d.path = "/pickup";
    d.location = doc.loc;
    d.hint = "write the pickup notes with PATCH TRACK " + track + " BAR 0 { NOTE <pitch> AT BAR 0 BEAT <beat> LENGTH <length> }, or remove PICKUP";
    out.push_back(std::move(d));
    return out;
}

}  // namespace mg::mgl
