// MG-831 (R6-255, RP-178 F4-04), MG-1478: the warnings about the time before bar 1 (see header).
#include "midigenesis/mgl/pickup.h"

#include <algorithm>
#include <set>

namespace mg::mgl {

std::vector<Diagnostic> pickupDiagnostics(const Document& doc, const Arrangement& a, const MotifResolution& motifs, const MusicalTimeline& tl) {
    std::vector<Diagnostic> out;
    bool sounds = false;           // something is heard in bar 0
    std::set<std::string> silent;  // themes whose first upbeat has no room
    for (const auto& cell : a.cells) {
        if (cell.muted || !cell.engine.empty() || a.sections[cell.section].startBar != 1) continue;
        const auto m = motifs.motifs.find(cell.theme);
        if (m == motifs.motifs.end() || m->second.upbeatItems == 0) continue;
        const auto& notes = m->second.notes;
        Rational length(0, 1);
        bool pitched = false;
        for (std::size_t i = 0; i < m->second.upbeatItems; ++i) {
            length = length + notes[i].length;
            pitched = pitched || notes[i].pitch.has_value();
        }
        if (tl.ticksToWholeNotes(tl.pickupTicks()) < length) silent.insert(cell.theme);
        else sounds = sounds || pitched;
    }
    for (const auto& p : doc.patches)
        for (const auto& op : p.ops) sounds = sounds || (op.op == "note" && op.at && op.at->bar == 0);
    if (doc.pickup && !sounds) {
        const std::string track = doc.tracks.empty() ? std::string("<track>") : doc.tracks.front().name;
        Diagnostic d;
        d.severity = Severity::Warning;
        d.code = "mgl.compile.pickup_empty";
        d.message = "PICKUP " + doc.pickup->toString() +
                    " adds a bar 0, but nothing is written into it: sections, themes and engines start at bar 1, so the pickup stays silent";
        d.path = "/pickup";
        d.location = doc.loc;
        d.hint = "give the theme that starts in bar 1 a PICKUP of its own, write the pickup notes with PATCH TRACK " + track +
                 " BAR 0 { NOTE <pitch> AT BAR 0 BEAT <beat> LENGTH <length> }, or remove PICKUP";
        out.push_back(std::move(d));
    }
    for (std::size_t i = 0; i < doc.themes.size(); ++i) {
        const ThemeStmt& t = doc.themes[i];
        if (!t.pickup || !silent.count(t.name)) continue;
        Diagnostic d;
        d.severity = Severity::Warning;
        d.code = "mgl.compile.upbeat_silent";
        d.message = "the first upbeat of THEME " + t.name + " is not heard: " +
                    (doc.pickup ? "PICKUP " + doc.pickup->toString() + " is shorter than the upbeat " : std::string("the song has no PICKUP for the upbeat ")) +
                    t.pickup->toString();
        d.path = "/themes/" + std::to_string(i) + "/pickup";
        d.location = t.loc;
        d.hint = "write PICKUP " + t.pickup->toString() + " before the sections, so that the song starts with the upbeat";
        if (const auto start = tl.barStart(1); start.ok()) {  // MG-4024: only the first time, however often the theme plays
            d.place = WarningPlace{};
            d.place->tick = start.value();
            d.place->places = 1;
        }
        out.push_back(std::move(d));
    }
    return out;
}

}  // namespace mg::mgl
