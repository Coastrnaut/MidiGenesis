// MG-3605. A pure note-event serializer. It does not invoke a strategy or open a workspace.
#include "midigenesis/mgl/chart_writer.h"

#include <algorithm>
#include <array>
#include <map>
#include <set>
#include <tuple>
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/chart_check.h"

namespace mg::chart {
namespace {
using Row = std::array<int, 4>;
using Rows = std::vector<Row>;
using R = Result<Json>;

bool bounded(const Json& n, int lo, int hi) {
    return n.isInt() && n.asInt() >= lo && n.asInt() <= hi;
}

Rows events(const Track& t) {
    Rows rows;
    for (const auto& n : t.notes)
        rows.push_back({static_cast<int>(n.start), static_cast<int>(n.duration), n.pitch, n.velocity});
    std::sort(rows.begin(), rows.end());
    return rows;
}

int span(const Section& s) {
    int ticks = 0;
    for (const auto& m : s.metres) ticks += m.num * 1920 / m.den;
    return ticks;
}
}  // namespace

Result<Json> writeChart(const Json& request) {
    const auto dialect = dialectFromName(request["dialect"].asString());
    if (!dialect) return R::fail("chart.write.dialect", "Specify funk or industrial");
    const auto lane = request["lane"].asString();
    const int index = dialectInfo(*dialect).laneIndex(lane);
    if (index < 0) return R::fail("chart.write.lane", "Unknown lane in this dialect");
    const auto target = static_cast<std::size_t>(index);
    const bool revision = request.contains("source");
    const auto& notes = request["notes"];
    if (!notes.isArray() || notes.size() == 0 || notes.size() > 4096)
        return R::fail("chart.write.notes", "Supply 1 to 4096 note records");
    static const std::set<std::string> fields{"dialect","lane","notes","source","source_sha256","section","bars","tempo"};
    for (const auto& [name, value] : request.asObject()) {
        (void)value;
        if (!fields.count(name)) return R::fail("chart.write.request", "Unexpected input field: " + name);
    }

    std::string base;
    std::size_t section = 0;
    if (revision) {
        base = request["source"].asString();
        if (base.empty() || base.size() > 262144 || sha256Hex(base) != request["source_sha256"].asString())
            return R::fail("chart.write.stale", "Supply the original bytes and their SHA-256");
        if (!bounded(request["section"], 1, 262144) || request.contains("bars") || request.contains("tempo"))
            return R::fail("chart.write.scope", "Specify one 1-based section. Its length and tempo are fixed");
        section = static_cast<std::size_t>(request["section"].asInt() - 1);
    } else {
        if (request.contains("section") || request.contains("source_sha256") || !bounded(request["bars"], 1, 200) ||
            (request.contains("tempo") && !bounded(request["tempo"], 20, 400)))
            return R::fail("chart.write.scope", "New charts need bars (1..200) and optional integer tempo (20..400)");
        base = "CHART 2\nTEMPO " + std::to_string(request["tempo"].asInt(120)) +
               "\nSECTION \"Main\" bars=" + std::to_string(request["bars"].asInt()) + "\nEND OF SONG\n";
    }
    const auto original = compileChart(base, *dialect);
    if (!original) return original.error();
    const auto& doc = original.value().doc;
    if (!doc.finished || section >= doc.sections.size() ||
        std::any_of(doc.problems.begin(), doc.problems.end(), [](const auto& d) { return d.severity == Severity::Error; }))
        return R::fail("chart.write.base", "Check the source, section number and END OF SONG first");
    const auto& sec = doc.sections[section];
    int begin = 0;
    for (std::size_t i = 0; i < section; ++i) begin += span(doc.sections[i]);
    const int length = span(sec);
    Rows wanted;
    static const std::set<std::string> noteFields{"start","duration","pitch","velocity","end","bar","tick_in_bar"};
    for (const auto& n : notes.asArray()) {
        if (!n.isObject() || !bounded(n["start"], 0, length - 1) || !bounded(n["duration"], 1, length) ||
            !bounded(n["pitch"], 0, 127) || !bounded(n["velocity"], 1, 127))
            return R::fail("chart.write.note", "Expected integer section-relative start, duration, pitch and velocity");
        for (const auto& field : n.asObject())
            if (!noteFields.count(field.first)) return R::fail("chart.write.note", "Unsupported note field: " + field.first);
        const auto end = n["start"].asInt() + n["duration"].asInt();
        if (end > length || (n.contains("end") && (!n["end"].isInt() || n["end"].asInt() != end)))
            return R::fail("chart.write.end", "A note exceeds the section or has an inconsistent end");
        wanted.push_back({static_cast<int>(n["start"].asInt()), static_cast<int>(n["duration"].asInt()),
                          static_cast<int>(n["pitch"].asInt()), static_cast<int>(n["velocity"].asInt())});
    }
    std::sort(wanted.begin(), wanted.end());
    std::string line = "TAKE " + lane;
    for (const auto& row : wanted)
        for (int v : row) line += " " + std::to_string(v);

    // Edit only one line, retaining the actual line endings and comments elsewhere.
    auto old = sec.takes.find(lane);
    const int anchor = old == sec.takes.end() ? sec.line : old->second.line;
    std::size_t pos = 0;
    for (int i = 1; i < anchor; ++i) {
        const auto next = base.find('\n', pos);
        if (next == std::string::npos) return R::fail("chart.write.lines", "Use LF or CRLF line endings");
        pos = next + 1;
    }
    const auto next = base.find('\n', pos);
    if (next == std::string::npos) return R::fail("chart.write.lines", "Cannot locate a complete section line");
    const bool crlf = next > pos && base[next - 1] == '\r';
    std::string text = base;
    if (old == sec.takes.end()) text.insert(next + 1, line + (crlf ? "\r\n" : "\n"));
    else text.replace(pos, next - pos - (crlf ? 1u : 0u), line);
    if (text.size() > 262144) return R::fail("chart.write.size", "Candidate exceeds the chart reader limit");
    const auto built = compileChart(text, *dialect);
    if (!built) return built.error();
    const auto check = checkChart(text, *dialect);
    if (!check.accepted) return R::fail("chart.write.check", firstErrorText(check));
    const auto& a = original.value().song;
    const auto& b = built.value().song;
    const auto before = toComposition(a, doc);
    const auto after = toComposition(b, built.value().doc);
    if (before.tracks.size() != after.tracks.size() || target >= after.tracks.size() || a.now != b.now)
        return R::fail("chart.write.layout", "Timeline or lane count changed");
    std::size_t replaced = 0;
    for (std::size_t i = 0; i < before.tracks.size(); ++i) {
        if (before.tracks[i].name != after.tracks[i].name || a.lanes[i].events != b.lanes[i].events)
            return R::fail("chart.write.routing", "Lane names or controls changed");
        auto expected = events(before.tracks[i]);
        if (i == target) {
            replaced = std::erase_if(expected, [&](const Row& r) { return r[0] >= begin && r[0] < begin + length; });
            for (auto row : wanted) {
                row[0] += begin;
                expected.push_back(row);
            }
            std::sort(expected.begin(), expected.end());
        }
        if (expected != events(after.tracks[i]))
            return R::fail("chart.write.readback", "Expansion changed supplied events or affected another section");
    }
    return Json(JsonObject{{"source",text},{"source_sha256",sha256Hex(text)},{"base_sha256",revision ? sha256Hex(base) : ""},
                           {"lane",lane},{"section",static_cast<int>(section + 1)},{"begin_tick",begin},{"end_tick",begin+length},
                           {"replaced",static_cast<int>(replaced)},{"note_count",static_cast<int>(wanted.size())},
                           {"line",anchor + (old == sec.takes.end() ? 1 : 0)}});
}
}  // namespace mg::chart
