// MG-3620 / F13 lossless readback. Argument 1 is the fixture root (tests/fixtures). For every chart fixture of both
// dialects (and CHART 3), every section and every lane with notes: an unchanged chart-extract (preserve) and chart-write
// must change one TAKE line only, keep every other byte and the line ending, and reproduce the same MIDI bytes. Extra
// cases: comments and CRLF, an empty lane, an ordered TAKE, tied notes across a boundary, a same-tick chord in a
// protected section (the 058 tick 29414 case: keep the order or refuse), an incomplete TAKE order clause completed by
// the order retry and reported (R8 chart-write item 5, the 057 C2 shape), and an incompatible chart version refused
// before any output. Optional argument 2 is a local list of chart paths (one per line, `dialect<TAB>path`) for a sweep
// over private charts; it is never used in CI. Reads only.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/mgl/chart_check.h"
#include "midigenesis/mgl/chart_writer.h"
#include "midigenesis/midi/smf.h"

namespace fs = std::filesystem;
using namespace mg;
using namespace mg::chart;

#define CK(x) do { if (!(x)) { std::printf("chart_lossless_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

std::string slurp(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}

std::vector<std::string> linesOf(const std::string& t) {  // each line keeps its own ending
    std::vector<std::string> out;
    std::size_t pos = 0;
    while (pos < t.size()) {
        const auto nl = t.find('\n', pos);
        const auto end = nl == std::string::npos ? t.size() : nl + 1;
        out.push_back(t.substr(pos, end - pos));
        pos = end;
    }
    return out;
}

bool startsTake(const std::string& line) {
    const auto at = line.find_first_not_of(" \t");
    return at != std::string::npos && line.compare(at, 5, "TAKE ") == 0;
}

bool crlf(const std::string& line) { return line.size() >= 2 && line[line.size() - 2] == '\r'; }

// The written chart equals the base, or differs from it by one TAKE line, replaced or inserted, with the same line
// ending.
std::string untouched(const std::string& base, const std::string& written) {
    if (base == written) return {};  // an existing TAKE written back byte for byte
    const auto a = linesOf(base), b = linesOf(written);
    std::size_t head = 0;
    while (head < a.size() && head < b.size() && a[head] == b[head]) ++head;
    std::size_t tail = 0;
    while (tail < a.size() - head && tail < b.size() - head && a[a.size() - 1 - tail] == b[b.size() - 1 - tail]) ++tail;
    const std::size_t changedA = a.size() - head - tail, changedB = b.size() - head - tail;
    if (changedB != 1 || changedA > 1) return "more than one line changed";
    if (!startsTake(b[head])) return "the changed line is not a TAKE";
    if (changedA == 1 && !startsTake(a[head])) return "a non-TAKE line was replaced";
    const std::string& ref = changedA == 1 ? a[head] : (head > 0 ? a[head - 1] : a.front());
    if (crlf(ref) != crlf(b[head])) return "the line ending changed";
    return {};
}

std::string eventText(const midi::RawEvent& e) {
    std::string row = "tick " + std::to_string(e.tick) + " status " + std::to_string(e.status);
    if (e.isMeta()) row += " meta " + std::to_string(e.metaType);
    for (auto b : e.data) row += " " + std::to_string(b);
    return row;
}

// Ordered events of every track (pitch, onset, release, velocity, channel, controllers, meta, order): "" when the
// two files carry the same events in the same order and the same bytes.
std::string eventDiff(const std::vector<std::uint8_t>& a, const std::vector<std::uint8_t>& b) {
    const auto x = midi::readSmf(a), y = midi::readSmf(b);
    if (!x.ok() || !y.ok()) return "a MIDI file is unreadable";
    if (x.value().tracks.size() != y.value().tracks.size()) return "the track count changed";
    for (std::size_t t = 0; t < x.value().tracks.size(); ++t) {
        const auto& p = x.value().tracks[t].events;
        const auto& q = y.value().tracks[t].events;
        for (std::size_t i = 0; i < std::max(p.size(), q.size()); ++i) {
            const bool same = i < p.size() && i < q.size() && p[i].tick == q[i].tick && p[i].status == q[i].status &&
                              p[i].metaType == q[i].metaType && p[i].data == q[i].data;
            if (!same)
                return "track " + std::to_string(t) + " event " + std::to_string(i) + " before: " +
                       (i < p.size() ? eventText(p[i]) : "end") + ", after: " + (i < q.size() ? eventText(q[i]) : "end");
        }
    }
    return a == b ? "" : "same events, different MIDI bytes";
}

struct Sweep {
    int charts = 0, ineligible = 0;  // ineligible: the chart does not compile or chart check refuses it
    int trips = 0, identical = 0, differing = 0, refused = 0;
    std::vector<std::string> failures;
};

// Unchanged extract (preserve) and write of every section and lane of one chart.
void sweepChart(const std::string& name, const std::string& source, Dialect dialect, Sweep& out) {
    ++out.charts;
    const auto orig = compileChart(source, dialect);
    if (!orig.ok() || !orig.value().doc.finished || !checkChart(source, dialect).accepted) {
        ++out.ineligible;  // extract refuses the whole chart; nothing to read back
        return;
    }
    const auto& info = dialectInfo(dialect);
    const std::string dname = dialect == Dialect::Funk ? "funk" : "industrial";
    for (std::size_t s = 1; s <= orig.value().doc.sections.size(); ++s)
        for (const auto& lane : info.lanes) {
            const Json ask(JsonObject{{"dialect", dname}, {"lane", lane.code}, {"source", source},
                                      {"section", static_cast<std::int64_t>(s)}, {"boundary_policy", "preserve"}});
            const auto extracted = extractChart(ask);
            if (!extracted.ok() && extracted.error().code == "chart.extract.notes") continue;  // no notes here
            const std::string where = name + " " + lane.code + " section " + std::to_string(s) + ": ";
            ++out.trips;
            if (!extracted.ok()) {
                ++out.refused;
                out.failures.push_back(where + "extract " + extracted.error().code + " " + extracted.error().message);
                continue;
            }
            Json request = extracted.value()["request"];
            request["source"] = source;
            const auto written = writeChart(request);
            if (!written.ok()) {
                ++out.refused;
                out.failures.push_back(where + written.error().code + " " + written.error().message);
                continue;
            }
            const std::string text = written.value()["source"].asString();
            const std::string bytes = untouched(source, text);
            const auto again = compileChart(text, dialect);
            std::string events = !again.ok() ? "the written chart does not compile" : eventDiff(orig.value().smf, again.value().smf);
            if (bytes.empty() && events.empty()) {
                ++out.identical;
                continue;
            }
            ++out.differing;
            out.failures.push_back(where + (events.empty() ? bytes : events + (bytes.empty() ? "" : "; " + bytes)));
        }
}

int report(const char* what, const Sweep& s, std::size_t shown = 20) {
    std::printf("chart_lossless_check: %s: %d charts (%d not eligible), %d scopes tried, %d identical, %d differing, "
                "%d refused\n", what, s.charts, s.ineligible, s.trips, s.identical, s.differing, s.refused);
    for (std::size_t i = 0; i < s.failures.size() && i < shown; ++i) std::printf("  %s\n", s.failures[i].c_str());
    return s.failures.empty() ? 0 : 1;
}

std::string toCrlf(const std::string& t) {
    std::string out;
    for (char c : t) {
        if (c == '\n') out += '\r';
        out += c;
    }
    return out;
}

// Channel events of one track in file order.
std::vector<std::string> trackEvents(const std::vector<std::uint8_t>& smf, std::size_t track) {
    std::vector<std::string> out;
    const auto f = midi::readSmf(smf);
    if (!f.ok() || track >= f.value().tracks.size()) return {"unreadable"};
    for (const auto& e : f.value().tracks[track].events) {
        if (e.isMeta() || e.isSysEx()) continue;
        std::string row = std::to_string(e.tick) + ":" + std::to_string(e.status);
        for (auto b : e.data) row += "," + std::to_string(b);
        out.push_back(row);
    }
    return out;
}

// Extract one section of a lane (preserve), re-pitch every note `from` to `to`, and write it back.
Result<Json> repitchWrite(const std::string& source, const std::string& lane, int section, int from, int to) {
    const Json ask(JsonObject{{"dialect", "funk"}, {"lane", lane}, {"source", source}, {"section", section},
                              {"boundary_policy", "preserve"}});
    const auto extracted = extractChart(ask);
    if (!extracted.ok()) return extracted.error();
    Json request = extracted.value()["request"];
    request["source"] = source;
    Json notes = Json::array();
    for (const auto& n : request["notes"].asArray()) {
        Json m = n;
        if (m["pitch"].asInt() == from) m["pitch"] = to;
        notes.push(m);
    }
    request["notes"] = notes;
    return writeChart(request);
}

// R8 chart-write item 5: a pitch edit with an incomplete order clause (`incomplete`) is written, reports
// order_completed {section, lane, added_keys}, and gives the same chart text and MIDI bytes as the same edit on the
// chart whose clause lists every key (`complete`, which builds the same MIDI as `incomplete`).
int orderCompleted(const char* what, const std::string& incomplete, const std::string& complete, const std::string& lane,
                   int section, int from, int to, int clauseSection, const std::vector<int>& addedKeys,
                   const std::string& incompleteOrder, const std::string& completeOrder) {
    const auto a = compileChart(incomplete, Dialect::Funk), b = compileChart(complete, Dialect::Funk);
    CK(a.ok() && b.ok() && a.value().smf == b.value().smf);
    const auto direct = repitchWrite(complete, lane, section, from, to);
    if (!direct.ok()) std::printf("chart_lossless_check: %s complete-order write: %s\n", what, direct.error().message.c_str());
    CK(direct.ok() && !direct.value().contains("order_completed"));
    const auto written = repitchWrite(incomplete, lane, section, from, to);
    if (!written.ok()) std::printf("chart_lossless_check: %s: %s\n", what, written.error().message.c_str());
    CK(written.ok());
    const auto& done = written.value()["order_completed"];
    CK(done.isObject() && done["section"].asInt() == clauseSection && done["lane"].asString() == lane);
    std::vector<int> keys;
    for (const auto& k : done["added_keys"].asArray()) keys.push_back(static_cast<int>(k.asInt()));
    CK(keys == addedKeys);
    const auto text = written.value()["source"].asString();
    CK(text == direct.value()["source"].asString());
    const auto x = compileChart(text, Dialect::Funk), y = compileChart(direct.value()["source"].asString(), Dialect::Funk);
    CK(x.ok() && y.ok() && x.value().smf == y.value().smf);
    // The planted shape is real: with the clause left incomplete the same edit changes the MIDI (the chord flips).
    std::string reverted = text;
    const auto at = reverted.find(completeOrder);
    CK(at != std::string::npos);
    reverted.replace(at, completeOrder.size(), incompleteOrder);
    const auto flipped = compileChart(reverted, Dialect::Funk);
    CK(flipped.ok() && flipped.value().smf != x.value().smf);
    std::printf("chart_lossless_check: %s: order completed in section %d (%zu keys added)\n", what, clauseSection, keys.size());
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(chart_lossless_check, int argc, char** argv) {
    if (argc < 2) {
        std::printf("chart_lossless_check: usage <fixtures> [local list]\n");
        return 2;
    }
    const fs::path root = argv[1];

    // 1. Every repo chart fixture, both dialects, CHART 1 and CHART 3, as written and with CRLF line endings.
    {
        Sweep sweep;
        std::vector<fs::path> files;  // every *.mgchart under the fixture root, in a stable order
        for (const auto& e : fs::recursive_directory_iterator(root))
            if (e.is_regular_file() && e.path().extension() == ".mgchart") files.push_back(e.path());
        std::sort(files.begin(), files.end());
        for (const auto& f : files) {
            const std::string text = slurp(f);
            CK(!text.empty());
            const std::string name = fs::relative(f, root).generic_string();
            const Dialect d = f.filename().string().rfind("industrial", 0) == 0 ? Dialect::Industrial : Dialect::Funk;
            sweepChart(name, text, d, sweep);
            sweepChart(name + " (CRLF)", toCrlf(text), d, sweep);
        }
        CK(files.size() >= 40);
        CK(sweep.trips > 100);
        CK(report("fixtures", sweep) == 0);
    }

    const std::string head = "SONG \"t\"\nTEMPO 100\nMETRE 4/4\nSWING 50\nKEY C D E F G A B\n";
    // 2. Comments, an empty lane (EP has no notes) and tied notes across both boundaries of the middle section.
    {
        const std::string base = head +
            "# a comment line\nPAT a BASS\nN 13:8:E1:100  # rings into B\nPAT b BASS\nN 1:2:E1:90 13:8:G1:90\n"
            "PAT c BASS\nN 1:2:G1:80 9:2:A1:80\n\n"
            "SECTION \"A\" bars=1\n1 a\nSECTION \"B\" bars=1  # middle\n1 b\nSECTION \"C\" bars=1\n1 c\nEND OF SONG\n";
        Sweep sweep;
        sweepChart("comments+tied", base, Dialect::Funk, sweep);
        sweepChart("comments+tied (CRLF)", toCrlf(base), Dialect::Funk, sweep);
        CK(sweep.trips == 6);  // BASS in three sections, LF and CRLF
        CK(report("comments, empty lane, tied notes", sweep) == 0);
        // the empty lane keeps its MIDI track: one chunk per lane plus the conductor
        const auto built = compileChart(base, Dialect::Funk);
        CK(built.ok());
        const auto smf = midi::readSmf(built.value().smf);
        CK(smf.ok() && smf.value().tracks.size() == dialectInfo(Dialect::Funk).lanes.size() + 1);
    }

    // 3. An ordered TAKE (wire order) round-trips unchanged.
    {
        const std::string base = head + "PAT a EP\nN 1:4:C4:80 1:4:E4:90 1:4:G4:70\n"
                                        "SECTION \"A\" bars=1\n1 a\nTAKE EP preserve order 3 67 64 60 0 480 60 80 0 480 64 90 0 480 67 70\n"
                                        "SECTION \"B\" bars=1\n1 a\nEND OF SONG\n";
        const auto built = compileChart(base, Dialect::Funk);
        if (!built.ok()) std::printf("chart_lossless_check: ordered TAKE %s\n", built.error().message.c_str());
        CK(built.ok());
        Sweep sweep;
        sweepChart("ordered TAKE", base, Dialect::Funk, sweep);
        CK(report("ordered TAKE", sweep) == 0);
    }

    // 3b. 111 EP section 1: a same-tick chord whose top note a later same-pitch note cuts short. As literal TAKE notes the
    //     cut note sorts first, so the unchanged write needs the original wire order (one proven-permutation retry).
    {
        const std::string base = head + "PAT a EP\nN 1:8:C5:80 1:8:E5:80 1:8:G5:80 5:2:G5:80\n"
                                        "SECTION \"A\" bars=1\n1 a\nSECTION \"B\" bars=1\n1 a\nEND OF SONG\n";
        Sweep sweep;
        sweepChart("same-tick chord", base, Dialect::Funk, sweep);
        CK(sweep.trips == 2);
        CK(report("same-tick chord", sweep) == 0);
    }

    // 4. The 058 tick 29414 case: a same-tick chord in a protected section. An edit of another section keeps the
    //    protected events in their exact file order, or is refused; it never reorders them.
    {
        const std::string base = head + "PAT a EP\nN 1:4:C5:88 1:4:D#5:112 9:4:D5:70\nPAT b EP\nN 1:4:G4:60 9:4:A4:60\n"
                                        "SECTION \"A\" bars=1\n1 b\nSECTION \"B\" bars=1\n1 a\nEND OF SONG\n";
        const auto orig = compileChart(base, Dialect::Funk);
        CK(orig.ok());
        const Json ask(JsonObject{{"dialect", "funk"}, {"lane", "EP"}, {"source", base}, {"section", 1}, {"boundary_policy", "preserve"}});
        const auto extracted = extractChart(ask);
        CK(extracted.ok());
        Json request = extracted.value()["request"];
        request["source"] = base;
        Json notes = Json::array();
        for (const auto& n : request["notes"].asArray()) {
            Json m = n;
            m["velocity"] = 100;  // a real edit of section A
            notes.push(m);
        }
        request["notes"] = notes;
        const auto written = writeChart(request);
        const auto track = static_cast<std::size_t>(dialectInfo(Dialect::Funk).laneIndex("EP")) + 1;
        if (written.ok()) {
            const auto again = compileChart(written.value()["source"].asString(), Dialect::Funk);
            CK(again.ok());
            const auto before = trackEvents(orig.value().smf, track), after = trackEvents(again.value().smf, track);
            std::vector<std::string> keptBefore, keptAfter;  // section B starts at tick 1920
            for (const auto& r : before) if (std::stoi(r) >= 1920) keptBefore.push_back(r);
            for (const auto& r : after) if (std::stoi(r) >= 1920) keptAfter.push_back(r);
            CK(!keptBefore.empty() && keptBefore == keptAfter);
        } else {
            std::printf("chart_lossless_check: 058 order case refused: %s\n", written.error().message.c_str());
            CK(written.error().code.rfind("chart.write.", 0) == 0);
        }
    }

    // 4b. R8 chart-write item 5: an incomplete `TAKE order` clause. Re-pitching 63 in section A moves 60's first
    //     appearance ahead of 63's, which would flip the protected same-tick chord of section B; the order retry
    //     completes the clause (on this section's line) with the prior wire order and reports it.
    {
        const std::string body = "PAT a BASS\nN 1:2:E1:90\n"
                                 "SECTION \"A\" bars=1\n1 a\nTAKE EP preserve order %s 0 240 63 80 240 240 60 80 480 240 67 80\n"
                                 "SECTION \"B\" bars=1\n1 a\nTAKE EP preserve 0 480 60 90 0 480 63 90\nEND OF SONG\n";
        auto with = [&](const std::string& order) {
            std::string t = head + body;
            t.replace(t.find("%s"), 2, order);
            return t;
        };
        CK(orderCompleted("incomplete order, same section", with("1 67"), with("3 67 63 60"), "EP", 1, 63, 62, 1, {63, 60},
                          "order 1 67 ", "order 3 67 63 60 ") == 0);
    }
    // 4c. The 057 C2 shape: the ORGAN clause (section 1) lists only some keys; the lane also plays 70 56 63 58 65 60 in
    //     section 2. Re-pitching 63 there flips 63 and 60 in a protected chord of section 4. The retry completes the
    //     clause on section 1's line (another section) and the section-2 edit then writes.
    {
        const std::string body = "PAT a BASS\nN 1:2:E1:90\n"
                                 "SECTION \"S1\" bars=1\n1 a\nTAKE ORGAN preserve order %s 0 240 72 80 480 240 67 80 960 240 64 80\n"
                                 "SECTION \"S2\" bars=1\n1 a\nTAKE ORGAN preserve 0 100 70 80 120 100 56 80 240 100 63 80 "
                                 "360 100 58 80 480 100 65 80 600 100 60 80\n"
                                 "SECTION \"S3\" bars=1\n1 a\n"
                                 "SECTION \"S4\" bars=1\n1 a\nTAKE ORGAN preserve 0 480 60 90 0 480 63 90\nEND OF SONG\n";
        auto with = [&](const std::string& order) {
            std::string t = head + body;
            t.replace(t.find("%s"), 2, order);
            return t;
        };
        CK(orderCompleted("057 C2 shape", with("3 72 67 64"), with("9 72 67 64 70 56 63 58 65 60"), "ORGAN", 2, 63, 61, 1,
                          {70, 56, 63, 58, 65, 60}, "order 3 72 67 64 ", "order 9 72 67 64 70 56 63 58 65 60 ") == 0);
        // The same edit with CRLF line endings keeps them on both changed lines.
        CK(orderCompleted("057 C2 shape (CRLF)", toCrlf(with("3 72 67 64")), toCrlf(with("9 72 67 64 70 56 63 58 65 60")), "ORGAN",
                          2, 63, 61, 1, {70, 56, 63, 58, 65, 60}, "order 3 72 67 64 ", "order 9 72 67 64 70 56 63 58 65 60 ") == 0);
    }

    // 5. A chart version this reader does not know is refused before any output.
    {
        const std::string base = "CHART 4\n" + head + "PAT a BASS\nN 1:2:E1:90\nSECTION \"A\" bars=1\n1 a\nEND OF SONG\n";
        CK(!compileChart(base, Dialect::Funk).ok());
        const Json ask(JsonObject{{"dialect", "funk"}, {"lane", "BASS"}, {"source", base}, {"section", 1}});
        CK(!extractChart(ask).ok());
        Json notes = Json::array();
        notes.push(Json(JsonObject{{"start", 0}, {"duration", 200}, {"pitch", 28}, {"velocity", 90}}));
        const Json request(JsonObject{{"dialect", "funk"}, {"lane", "BASS"}, {"source", base}, {"source_sha256", sha256Hex(base)},
                                      {"section", 1}, {"notes", notes}});
        const auto written = writeChart(request);
        CK(!written.ok());
    }

    // 6. Optional local sweep over private charts (never in CI): argument 2 lists `funk|industrial<TAB>path` lines.
    if (argc >= 3) {
        std::ifstream list(argv[2]);
        std::string line;
        Sweep sweep;
        int charts = 0;
        while (std::getline(list, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            const auto tab = line.find('\t');
            if (tab == std::string::npos) continue;
            const Dialect d = line.substr(0, tab) == "industrial" ? Dialect::Industrial : Dialect::Funk;
            const std::string path = line.substr(tab + 1);
            ++charts;
            sweepChart(fs::path(path).parent_path().filename().string(), slurp(path), d, sweep);
        }
        std::printf("chart_lossless_check: local sweep over %d charts\n", charts);
        if (report("local", sweep, 1000) != 0) return 1;
    }
    std::printf("chart_lossless_check: OK\n");
    return 0;
}
