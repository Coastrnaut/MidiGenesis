// MG-1514: `mg_evidence song-report` (specs/1514-mg-1514-experiment-runner-mg-evidence-musician-present).
// Builds an MG Chart with the product's builder and note traces (MG-3571, MG-3595) and says, per section, whether its
// notes were authored (written events and literal takes) or made by the builder from other notes (DERIVE lines and
// LAYERs: the engine), the edit deltas against an earlier version of the chart, and what it cannot tell. Read-only.
#include "../commands.h"
#include "../files.h"

#include "midigenesis/mgl/chart.h"

#include <map>
#include <optional>
#include <set>
#include <tuple>

namespace mgevidence {

namespace {

using mg::Json;
namespace ch = mg::chart;

// lane, start from the section start, pitch, length; on the written grid (no looseness, swing or late=). Velocity is left
// out: the builder spreads it at random per note, so it is a performance, not an edit (research.md).
using NoteKey = std::tuple<std::string, int, int, int>;

struct SectionData {
    std::string name;
    int occurrence = 1, bars = 0;
    int authored = 0, engine = 0;
    std::multiset<NoteKey> notes;
};
struct Built {
    std::vector<SectionData> sections;
    int unplaced = 0;
    bool startsKnown = true;
};

// "s<N>." -> N-1, else -1.
int sectionOf(const std::string& placement) {
    if (placement.size() < 3 || placement[0] != 's') return -1;
    std::size_t i = 1;
    int n = 0;
    while (i < placement.size() && placement[i] >= '0' && placement[i] <= '9') n = n * 10 + (placement[i++] - '0');
    if (i == 1 || i >= placement.size() || placement[i] != '.') return -1;
    return n - 1;
}

Built build(const std::string& file, ch::Dialect dialect) {
    const auto text = readBytes(pathFromUtf8(file));
    if (!text) throw EvidenceError(kExitIo, "evidence.io.read", "cannot read " + file);
    ch::ChartDocument doc = ch::readChart(*text, dialect);
    if (!doc.fatal.empty()) throw EvidenceError(kExitValidation, "evidence.song_report.chart", file + ": " + doc.fatal);
    ch::ExpandOptions grid;
    grid.writtenGrid = true;  // MG-3671: no random timing, so an edit in one section moves no note in another
    auto song = ch::expandChart(doc, grid);
    if (!song.ok()) throw EvidenceError(kExitValidation, "evidence.song_report.chart", file + ": " + song.error().message);
    Built b;
    std::map<std::string, int> seen;
    for (const auto& s : doc.sections) {
        SectionData d;
        d.name = s.name;
        d.occurrence = ++seen[s.name];
        d.bars = s.bars;
        b.sections.push_back(d);
    }
    std::vector<int> starts;
    for (const auto& m : song.value().meta)
        if (m.kind == 6) starts.push_back(m.tick);
    if (starts.size() != b.sections.size()) {
        b.startsKnown = false;
        starts.assign(b.sections.size(), 0);
    }
    for (const auto& lane : song.value().lanes)
        for (const auto& n : lane.notes) {
            const int si = sectionOf(n.trace.placement);
            if (si < 0 || si >= static_cast<int>(b.sections.size())) {
                ++b.unplaced;
                continue;
            }
            auto& sec = b.sections[static_cast<std::size_t>(si)];
            if (n.trace.derivation.empty()) ++sec.authored;
            else ++sec.engine;
            sec.notes.insert({lane.info.code, n.start - starts[static_cast<std::size_t>(si)], n.pitch, n.length});
        }
    return b;
}

Outcome run(const Args& a) {
    const std::string chart = a.value("chart").value_or(""), dialectName = a.value("dialect").value_or("");
    if (chart.empty() || dialectName.empty()) throw EvidenceError(kExitUsage, "evidence.usage.argument", "give --chart FILE and --dialect funk|industrial");
    const auto dialect = ch::dialectFromName(dialectName);
    if (!dialect) throw EvidenceError(kExitUsage, "evidence.usage.argument", "--dialect is funk or industrial");
    const Built now = build(chart, *dialect);
    const auto beforeFile = a.value("before");
    std::optional<Built> before;
    if (beforeFile) before = build(*beforeFile, *dialect);  // FR-004a: refused whole when it cannot be built

    std::map<std::pair<std::string, int>, const SectionData*> earlier;
    if (before)
        for (const auto& s : before->sections) earlier[{s.name, s.occurrence}] = &s;
    Json rows = Json::array();
    std::string text;
    for (const auto& s : now.sections) {
        Json r = Json::object();
        r["name"] = s.name;
        r["occurrence"] = s.occurrence;
        r["bars"] = s.bars;
        r["source"] = s.authored + s.engine == 0 ? "empty" : s.engine == 0 ? "authored" : s.authored == 0 ? "engine" : "mixed";
        r["authored_notes"] = s.authored;
        r["engine_notes"] = s.engine;
        Json unknowns = Json::array();
        Json deltas;
        std::string deltaText = "?";
        if (!before) {
            unknowns.push("no_earlier_version");
        } else if (auto it = earlier.find({s.name, s.occurrence}); it == earlier.end()) {
            unknowns.push("new_section");
        } else {
            const SectionData& e = *it->second;
            std::int64_t added = 0, removed = 0;
            std::multiset<NoteKey> rest = e.notes;
            for (const auto& n : s.notes) {
                if (auto f = rest.find(n); f != rest.end()) rest.erase(f);
                else ++added;
            }
            removed = static_cast<std::int64_t>(rest.size());
            deltas = Json::object();
            deltas["notes_added"] = added;
            deltas["notes_removed"] = removed;
            deltas["bars_before"] = e.bars;
            deltas["bars_after"] = s.bars;
            deltaText = "+" + std::to_string(added) + " -" + std::to_string(removed);
            earlier.erase(it);
        }
        r["deltas"] = deltas;
        r["unknowns"] = unknowns;
        rows.push(r);
        std::string u;
        for (const auto& x : unknowns.asArray()) u += (u.empty() ? "" : ",") + x.asString();
        text += s.name + " #" + std::to_string(s.occurrence) + "\t" + r["source"].asString() + "\tauthored=" + std::to_string(s.authored) +
                "\tengine=" + std::to_string(s.engine) + "\t" + deltaText + "\tunknown: " + (u.empty() ? "none" : u) + "\n";
    }
    Json removedSections = Json::array();
    for (const auto& [key, s] : earlier) {
        Json x = Json::object();
        x["name"] = key.first;
        x["occurrence"] = key.second;
        removedSections.push(x);
    }
    Json result = Json::object();
    result["schema"] = "mg.evidence.song_report/1";
    result["sections"] = rows;
    result["unplaced_notes"] = now.unplaced;
    result["removed_sections"] = removedSections;
    Json songUnknowns = Json::array();
    if (now.unplaced > 0) songUnknowns.push("unplaced_notes");
    if (!now.startsKnown || (before && !before->startsKnown)) songUnknowns.push("section_starts");
    result["unknowns"] = songUnknowns;
    Outcome o = Outcome::ok(result);
    o.text = "section\tsource\tauthored\tengine\tdeltas\tunknowns\n" + text;
    return o;
}

}  // namespace

Command songReportCommand() {
    Command c;
    c.name = "song-report";
    c.summary = "per chart section: authored or engine-written notes, edit deltas against an earlier chart, unknowns (MG-1514)";
    c.schema = "mg.evidence.song_report/1";
    c.usage = "--chart FILE --dialect funk|industrial [--before FILE] [--json]";
    c.valueOptions = {"chart", "dialect", "before"};
    c.run = run;
    return c;
}

}  // namespace mgevidence
