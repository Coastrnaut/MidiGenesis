// `midigenesis events FILE.mid` and `midigenesis events pair A.mid B.mid`: stable note event ids and their pairing.
// MG-3676: `pair --match identity|edit-2tick` (mg.match/1, ties listed as groups), `hook` (hook-legacy-ppq8) and
// `compare` (edit-2tick v1 and identity v1 side by side over a steps file).
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/analysis/match_compare.h"
#include "midigenesis/analysis/must_sound.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/midi/match.h"
#include "midigenesis/midi/note_events.h"
#include "midigenesis/midi/song_open.h"

namespace mg::cli {
namespace {
Json eventJson(const midi::NoteEvent& n) {
    return JsonObject{{"id", n.id}, {"track", static_cast<std::int64_t>(n.track)}, {"track_name", n.trackName},
                      {"onset", static_cast<std::int64_t>(n.onset)}, {"end", static_cast<std::int64_t>(n.end)},
                      {"pitch", static_cast<std::int64_t>(n.pitch)}, {"velocity", static_cast<std::int64_t>(n.velocity)},
                      {"channel", static_cast<std::int64_t>(n.channel + 1)}, {"occurrence", static_cast<std::int64_t>(n.occurrence)}};
}
int failWith(int code, const std::string& message) {
    std::cerr << "error: " << message << "\n";
    return code;
}
bool readText(const std::filesystem::path& p, std::string& out) {
    std::ifstream f(p, std::ios::binary);
    if (!f) return false;
    std::ostringstream s;
    s << f.rdbuf();
    out = s.str();
    return true;
}
std::vector<std::string> splitTabs(const std::string& line) {
    std::vector<std::string> cells;
    std::string cell;
    for (char c : line) {
        if (c == '\t') { cells.push_back(cell); cell.clear(); }
        else if (c != '\r') cell += c;
    }
    cells.push_back(cell);
    return cells;
}

// events hook MIDI --map MAP.json --o-sha256 HEX
int runHook(const std::vector<std::string>& positional, const std::map<std::string, std::string>& opts) {
    if (positional.size() != 2 || !opts.count("map") || !opts.count("o-sha256"))
        return failWith(2, "usage: midigenesis events hook MIDI --map MAP.json --o-sha256 HEX [--json]");
    auto raw = midi::readMidiFile(positional[1]);
    if (!raw) return failWith(3, raw.error().message);
    std::string text;
    if (!readText(opts.at("map"), text)) return failWith(3, "cannot read hook map " + opts.at("map"));
    auto map = Json::parse(text);
    if (!map || !map.value().isObject()) return failWith(4, "hook map is not a JSON object: " + opts.at("map"));
    auto r = midi::hookSurvival(map.value(), raw.value(), opts.at("o-sha256"));
    if (!r) return failWith(4, "[" + r.error().code + "] " + r.error().message);
    Json out = r.value();
    out["schema"] = "mg.hook.survival/1";
    out["midi_sha256"] = sha256Hex(raw.value());
    std::cout << out.dump(1) << "\n";
    return 0;
}

// events compare STEPS.tsv: header step, final, parent[, original][, keymap]; paths relative to the file.
int runCompare(const std::vector<std::string>& positional) {
    if (positional.size() != 2) return failWith(2, "usage: midigenesis events compare STEPS.tsv [--json]");
    const std::filesystem::path file(positional[1]);
    std::string text;
    if (!readText(file, text)) return failWith(3, "cannot read steps file " + positional[1]);
    std::istringstream in(text);
    std::string line;
    std::map<std::string, std::size_t> col;
    if (!std::getline(in, line)) return failWith(2, "steps file is empty: expected a header step, final, parent[, original][, keymap]");
    const auto head = splitTabs(line);
    for (std::size_t i = 0; i < head.size(); ++i) col[head[i]] = i;
    for (const char* need : {"step", "final", "parent"})
        if (!col.count(need)) return failWith(2, std::string("steps file header lacks the column '") + need + "'");
    auto oldM = midi::matcherOf("edit-2tick").value();
    auto newM = midi::matcherOf("identity").value();
    const auto base = file.parent_path();
    auto resolve = [&](const std::string& p) { std::filesystem::path q(p); return q.is_absolute() ? q : base / q; };
    JsonArray rows;
    std::int64_t compared = 0, changed = 0, failed = 0;
    std::size_t lineNo = 1;
    while (std::getline(in, line)) {
        ++lineNo;
        if (line.empty() || line == "\r") continue;
        const auto cells = splitTabs(line);
        if (cells.size() != head.size())
            return failWith(2, "steps file line " + std::to_string(lineNo) + " has " + std::to_string(cells.size()) +
                                   " cells, the header " + std::to_string(head.size()));
        auto cell = [&](const char* name) { return col.count(name) ? cells[col.at(name)] : std::string(); };
        Json row = Json::object();
        row["step"] = cell("step");
        std::string why;
        auto load = [&](const std::string& p, const char* what, std::vector<std::uint8_t>& bytes,
                        std::vector<midi::NoteEvent>& ev) {
            auto raw = midi::readMidiFile(resolve(p).string());
            if (!raw) { why = std::string(what) + ": " + raw.error().message; return false; }
            auto e = midi::noteEvents(raw.value());
            if (!e) { why = std::string(what) + ": " + e.error().message; return false; }
            bytes = std::move(raw).take();
            ev = std::move(e).take();
            return true;
        };
        std::vector<std::uint8_t> fb, pb, ob;
        std::vector<midi::NoteEvent> fe, pe, oe;
        bool ok = load(cell("final"), "final", fb, fe) && load(cell("parent"), "parent", pb, pe);
        const bool hasO = !cell("original").empty();
        if (ok && hasO) ok = load(cell("original"), "original", ob, oe);
        std::optional<analysis::sound::Keymap> km;
        if (ok && !cell("keymap").empty()) {
            std::string kt;
            if (!readText(resolve(cell("keymap")), kt)) { ok = false; why = "keymap: cannot read " + cell("keymap"); }
            else if (auto k = analysis::sound::readKeymap(kt); !k) { ok = false; why = "keymap: " + k.error().message; }
            else km = std::move(k).take();
        }
        if (!ok) {
            row["failed"] = why;
            ++failed;
            rows.push_back(row);
            continue;
        }
        row["final_sha256"] = sha256Hex(fb);
        row["parent_sha256"] = sha256Hex(pb);
        row["original_sha256"] = hasO ? Json(sha256Hex(ob)) : Json();
        row["keymap_sha256"] = km ? Json(km->sha256) : Json();
        const Json c = analysis::match::compareStep(fe, pe, hasO ? &oe : nullptr, km ? &*km : nullptr, oldM, newM);
        for (const char* k : {"old", "new", "changed"}) row[k] = c[k];
        ++compared;
        if (!c["changed"].asArray().empty()) ++changed;
        rows.push_back(row);
    }
    Json out = Json::object();
    out["schema"] = analysis::match::kCompareSchema;
    out["steps_sha256"] = sha256Hex(std::vector<std::uint8_t>(text.begin(), text.end()));
    out["old"] = midi::describe(oldM);
    out["new"] = midi::describe(newM);
    out["steps"] = Json(rows);
    out["summary"] = JsonObject{{"compared", compared}, {"changed", changed}, {"failed", failed}};
    std::cout << out.dump(1) << "\n";
    return 0;
}
}  // namespace

int runEvents(const std::vector<std::string>& positional, const std::map<std::string, std::string>& opts) {
    if (!positional.empty() && positional[0] == "hook") return runHook(positional, opts);
    if (!positional.empty() && positional[0] == "compare") return runCompare(positional);
    const bool pair = positional.size() == 3 && positional[0] == "pair";
    if (!pair && positional.size() != 1) return failWith(2, "usage: midigenesis events FILE.mid | events pair A.mid B.mid [--match identity|edit-2tick] [--tolerance 2] | events hook MIDI --map MAP.json --o-sha256 HEX | events compare STEPS.tsv");
    std::vector<std::vector<std::uint8_t>> bytes;
    std::vector<std::vector<midi::NoteEvent>> events;
    for (std::size_t i = pair ? 1 : 0; i < positional.size(); ++i) {
        auto raw = midi::readMidiFile(positional[i]);
        if (!raw) return failWith(3, raw.error().message);
        auto ev = midi::noteEvents(raw.value());
        if (!ev) return failWith(4, "[" + ev.error().code + "] " + ev.error().message);
        bytes.push_back(std::move(raw).take());
        events.push_back(std::move(ev).take());
    }
    if (!pair) {
        JsonArray list;
        for (const auto& n : events[0]) list.push_back(eventJson(n));
        std::cout << Json(JsonObject{{"schema", "mg.events/1"}, {"midi_sha256", sha256Hex(bytes[0])},
                                     {"notes", static_cast<std::int64_t>(list.size())}, {"events", std::move(list)}}).dump(1) << "\n";
        return 0;
    }
    auto matcher = midi::matcherOf(opts.count("match") ? opts.at("match") : std::string("edit-2tick"));
    if (!matcher || matcher.value().mode == midi::MatchMode::HookLegacyPpq8)
        return failWith(2, "--match needs identity or edit-2tick (the hook mode is `events hook`)");
    long long tolerance = 2;
    if (auto it = opts.find("tolerance"); it != opts.end()) {
        if (matcher.value().mode == midi::MatchMode::Identity) return failWith(2, "--tolerance applies to --match edit-2tick only");
        try {
            std::size_t used = 0;
            tolerance = std::stoll(it->second, &used);
            if (used != it->second.size() || tolerance < 0 || tolerance > 960) throw std::invalid_argument("range");
        } catch (const std::exception&) {
            return failWith(2, "--tolerance needs a whole number of ticks 0..960");
        }
    }
    const auto& a = events[0];
    const auto& b = events[1];
    midi::Matcher m = matcher.value();
    if (m.mode == midi::MatchMode::Edit2Tick && tolerance != 2) {
        m.tolerance = tolerance;
        m.toleranceOverride = true;
    }
    const auto matched = midi::matchEvents(a, b, m);
    const auto& r = matched.pairing;
    JsonArray pairs, ua, ub;
    std::map<std::string, std::int64_t> kinds;
    for (const auto& p : r.pairs) {
        ++kinds[p.kind];
        pairs.push_back(JsonObject{{"a", a[p.a].id}, {"b", b[p.b].id}, {"track_name", b[p.b].trackName}, {"kind", p.kind},
                                   {"velocity_changed", p.velocityChanged}, {"length_changed", p.lengthChanged}});
    }
    for (auto i : r.unresolvedA) ua.push_back(eventJson(a[i]));
    for (auto j : r.unresolvedB) ub.push_back(eventJson(b[j]));
    JsonObject counts;
    for (const auto& [k, n] : kinds) counts[k] = n;
    counts["unresolved_a"] = static_cast<std::int64_t>(ua.size());
    counts["unresolved_b"] = static_cast<std::int64_t>(ub.size());
    counts["ambiguous_a"] = static_cast<std::int64_t>(matched.ambiguousA);
    counts["ambiguous_b"] = static_cast<std::int64_t>(matched.ambiguousB);
    JsonArray groups;
    for (const auto& g : matched.groups) {
        JsonArray ga, gb;
        for (auto i : g.a) ga.push_back(a[i].id);
        for (auto j : g.b) gb.push_back(b[j].id);
        groups.push_back(JsonObject{{"track_name", g.track}, {"first_onset", static_cast<std::int64_t>(g.firstOnset)},
                                    {"last_onset", static_cast<std::int64_t>(g.lastOnset)}, {"a", std::move(ga)},
                                    {"b", std::move(gb)}, {"ambiguous", g.ambiguous}});
    }
    std::cout << Json(JsonObject{{"schema", "mg.events.pair/1"}, {"a_sha256", sha256Hex(bytes[0])}, {"b_sha256", sha256Hex(bytes[1])},
                                 {"tolerance", static_cast<std::int64_t>(tolerance)}, {"counts", std::move(counts)},
                                 {"matcher", midi::describe(m)}, {"groups", std::move(groups)},
                                 {"pairs", std::move(pairs)},
                                 {"unresolved", JsonObject{{"a", std::move(ua)}, {"b", std::move(ub)}}}}).dump(1) << "\n";
    return 0;
}
}  // namespace mg::cli
