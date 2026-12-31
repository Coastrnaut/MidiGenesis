// MG-4183: see include/midigenesis/mgl/silent_cells.h.
#include "midigenesis/mgl/silent_cells.h"

#include <cstdio>

namespace mg::mgl {

const char* const kSettingSilencesCode = "mgl.compile.setting_silences";

std::optional<double> energyEntry(const ArrangementCell& cell, TrackRole role) {
    if (auto ee = cell.params.find(kEnergyEntryParam); ee != cell.params.end()) return ee->second;
    if (role == TrackRole::Pad || role == TrackRole::Strings || role == TrackRole::Arpeggio || role == TrackRole::Winds || role == TrackRole::Brass ||
        role == TrackRole::Percussion)
        return 0.4;
    return std::nullopt;
}

bool energyRests(const Document& doc, const ArrangementCell& cell, TrackRole role) {
    if (!doc.arrangeEnergy || !cell.energyStart) return false;
    const auto entry = energyEntry(cell, role);
    return entry && *cell.energyStart < *entry;
}

std::string settingNumber(double v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%g", v);
    return buf;
}

Diagnostic settingSilencesNote(const Document& doc, std::size_t track, const std::string& section, const std::string& setting,
                               std::size_t engineNotes) {
    Diagnostic d;
    d.severity = Severity::Note;
    d.code = kSettingSilencesCode;
    const std::string name = track < doc.tracks.size() ? doc.tracks[track].name : std::string("<track>");
    d.message = "track " + name + " in section " + section + ": " + setting + " leaves it without notes" +
                (engineNotes > 0 ? " (the engine wrote " + std::to_string(engineNotes) + ")" : std::string());
    d.path = "/tracks/" + std::to_string(track);
    if (track < doc.tracks.size()) d.location = doc.tracks[track].loc;
    d.hint = setting.rfind("ARRANGE ENERGY", 0) == 0
                 ? "give the section ENERGY 0.5 or more, or MUTE the track in this section if it is meant to rest"
                 : "raise DENSITY, or MUTE the track in this section if it is meant to rest";
    return d;
}

bool patchAddsNotes(const Document& doc, std::size_t track, const ArrangementSection& section) {
    if (track >= doc.tracks.size()) return false;
    for (const PatchStmt& p : doc.patches) {
        if (p.track != doc.tracks[track].name) continue;
        for (const PatchOp& op : p.ops)
            if (op.op == "note" && op.at && op.at->bar >= section.startBar && op.at->bar < section.startBar + section.bars) return true;
    }
    return false;
}

std::vector<Diagnostic> silencedCellDiagnostics(const Document& doc, const Arrangement& a) {
    std::vector<Diagnostic> out;
    for (const auto& cell : a.cells) {
        if (cell.muted || cell.engine.empty() || !cell.density || *cell.density != 0.0) continue;
        if (cell.track >= a.tracks.size() || cell.section >= a.sections.size()) continue;
        if (energyRests(doc, cell, a.tracks[cell.track].role) || patchAddsNotes(doc, cell.track, a.sections[cell.section])) continue;
        out.push_back(settingSilencesNote(doc, cell.track, a.sections[cell.section].name, "DENSITY 0", 0));
    }
    return out;
}

}  // namespace mg::mgl
