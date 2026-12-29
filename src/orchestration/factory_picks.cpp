// MG-3664: listen-first picks. See include/midigenesis/orchestration/factory_picks.h.
#include "midigenesis/orchestration/factory_picks.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <limits>
#include <system_error>
#include <utility>
#include <vector>

#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/factory_record.h"

namespace mg::factory {
namespace fs = std::filesystem;
namespace {

using R = Result<Json>;

constexpr double kTempoSpan = 40.0;
const char* const kCategories[] = {"family", "metre", "scale", "feel"};

struct Candidate {
    int cell = 0;
    std::string dir;
    std::string title;
    Json bpm;  // number or null
    std::string cat[4];
    std::string midi;  // relative path in the song folder
    std::string midiSha;
};

std::string factText(const Json& v) {
    if (v.isString() && !v.asString().empty()) return v.asString();
    if (v.isInt()) return std::to_string(v.asInt());
    return "unknown";
}

double distance(const Candidate& a, const Candidate& b) {
    double d = 0;
    if (a.bpm.isNumber() && b.bpm.isNumber()) d += std::min(1.0, std::fabs(a.bpm.asDouble() - b.bpm.asDouble()) / kTempoSpan);
    else if (a.bpm.isNumber() != b.bpm.isNumber()) d += 1.0;
    for (int i = 0; i < 4; ++i)
        if (a.cat[i] != b.cat[i]) d += 1.0;
    return d;
}

bool endsWithMid(const std::string& p) {
    if (p.size() < 4) return false;
    std::string e = p.substr(p.size() - 4);
    for (auto& c : e) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return e == ".mid";
}

std::string two(int n) { return n < 10 ? "0" + std::to_string(n) : std::to_string(n); }
std::string four(int n) {
    std::string s = std::to_string(n);
    return s.size() < 4 ? std::string(4 - s.size(), '0') + s : s;
}

std::string bpmText(const Json& v) {
    if (v.isInt()) return std::to_string(v.asInt());
    if (v.isNumber()) return v.dump();
    return "unknown";
}

// One song folder: a candidate, or the skip reason (record, state, midi).
std::string gather(const fs::path& d, Candidate& c) {
    const auto check = checkRecord(d.string());
    if (!check.problems.empty()) return "record";
    if (check.state != "delivered") return "state";
    std::ifstream hin(d / kRecordFile, std::ios::binary);
    std::string text((std::istreambuf_iterator<char>(hin)), std::istreambuf_iterator<char>());
    auto parsed = Json::parse(text);
    if (!parsed) return "record";
    const Json h = parsed.value();
    c.cell = h["cell"].isInt() ? static_cast<int>(h["cell"].asInt()) : 0;
    c.dir = d.filename().generic_string();
    c.title = h["brief"]["title"].isString() ? h["brief"]["title"].asString() : std::string();
    Json scores;
    std::string midi, midiSha;
    std::ifstream in(d / kEventsFile, std::ios::binary);
    for (std::string line; std::getline(in, line);) {
        auto e = Json::parse(line);
        if (!e || e.value()["kind"].asString() != "step") continue;
        const Json ev = e.value();
        const auto name = ev["data"]["name"].asString();
        if (name == "scores") scores = ev["data"];
        else if (name == "midi") {
            midi.clear();
            midiSha.clear();
            if (ev["files"].isArray())
                for (const auto& f : ev["files"].asArray())
                    if (endsWithMid(f["path"].asString())) {
                        midi = f["path"].asString();
                        midiSha = f["after"].asString();
                        break;
                    }
        }
    }
    if (midi.empty()) return "midi";
    const auto onDisk = sha256File((d / fs::path(midi)).string());
    if (!onDisk || onDisk.value().first != midiSha) return "midi";
    c.midi = midi;
    c.midiSha = midiSha;
    const Json facts = scores["facts"].isObject() ? scores["facts"] : scores;
    c.bpm = facts["bpm"].isNumber() ? facts["bpm"] : Json();
    c.cat[0] = factText(h["brief"]["family"].isString() ? h["brief"]["family"] : facts["family"]);
    c.cat[1] = factText(facts["metre"]);
    c.cat[2] = factText(h["brief"]["scale"].isString() ? h["brief"]["scale"] : facts["scale"]);
    c.cat[3] = factText(facts["feel"]);
    return {};
}

bool inOutRepo(const fs::path& p) {
    for (const auto& part : fs::absolute(p))
        if (part.generic_string() == "MidiGenesis-out") return true;
    return false;
}

}  // namespace

std::string pickFileTitle(const std::string& title) {
    std::string out;
    for (const char ch : title) {
        const auto u = static_cast<unsigned char>(ch);
        out += (u < 0x80 && (std::isalnum(u) || ch == ' ' || ch == '-' || ch == '_')) ? ch : '_';
        if (out.size() == 60) break;
    }
    return out.empty() ? std::string("untitled") : out;
}

Result<Json> pickPlayFirst(const std::string& runDir, int count, std::string* note) {
    if (count < 1 || count > 200) return R::fail("factory.pick_count", "the count must be 1 to 200; got " + std::to_string(count));
    const fs::path run(runDir);
    if (inOutRepo(run)) return R::fail("factory.pick_out_repo", "the factory never writes into MidiGenesis-out (owner decision 208)");
    std::error_code ec;
    if (!fs::is_directory(run, ec)) return R::fail("factory.pick_empty", "no run folder at " + runDir);

    std::vector<fs::path> dirs;
    for (const auto& e : fs::directory_iterator(run, ec))
        if (e.is_directory() && fs::exists(e.path() / kRecordFile)) dirs.push_back(e.path());
    std::stable_sort(dirs.begin(), dirs.end(), [](const fs::path& a, const fs::path& b) { return a.filename().generic_string() < b.filename().generic_string(); });

    std::vector<Candidate> cands;
    JsonArray skipped;
    for (const auto& d : dirs) {
        Candidate c;
        if (const auto why = gather(d, c); !why.empty())
            skipped.push_back(Json(JsonObject{{"dir", d.filename().generic_string()}, {"reason", why}}));
        else
            cands.push_back(std::move(c));
    }
    if (cands.empty()) return R::fail("factory.pick_empty", "no delivered song with a clean record and a matching MIDI file in " + runDir);
    std::stable_sort(cands.begin(), cands.end(), [](const Candidate& a, const Candidate& b) { return a.cell < b.cell; });

    // farthest-point/1: start at the lowest cell; then the largest smallest-distance, ties to the lower cell.
    std::vector<std::size_t> order{0};
    std::vector<double> nearest(cands.size(), std::numeric_limits<double>::infinity());
    std::vector<bool> taken(cands.size(), false);
    taken[0] = true;
    while (order.size() < static_cast<std::size_t>(count) && order.size() < cands.size()) {
        const auto& last = cands[order.back()];
        std::size_t best = cands.size();
        for (std::size_t i = 0; i < cands.size(); ++i) {
            if (taken[i]) continue;
            nearest[i] = std::min(nearest[i], distance(cands[i], last));
            if (best == cands.size() || nearest[i] > nearest[best] + 1e-12) best = i;
        }
        taken[best] = true;
        order.push_back(best);
    }

    // Earlier picks move aside; nothing is deleted.
    const fs::path out = run / kPlayFirstDir;
    fs::create_directories(out, ec);
    if (ec) return R::fail("io.write", "cannot create " + out.generic_string() + ": " + ec.message());
    std::vector<fs::path> earlier;
    for (const auto& e : fs::directory_iterator(out, ec))
        if (e.path().filename().generic_string() != kEarlierPicksDir) earlier.push_back(e.path());
    if (!earlier.empty()) {
        const fs::path base = out / kEarlierPicksDir;
        int k = 0;
        if (fs::is_directory(base, ec))
            for (const auto& e : fs::directory_iterator(base, ec))
                if (e.is_directory()) ++k;
        fs::path dest = base / std::to_string(++k);
        while (fs::exists(dest)) dest = base / std::to_string(++k);
        fs::create_directories(dest, ec);
        if (ec) return R::fail("io.write", "cannot create " + dest.generic_string() + ": " + ec.message());
        std::stable_sort(earlier.begin(), earlier.end());
        for (const auto& p : earlier) {
            fs::rename(p, dest / p.filename(), ec);
            if (ec) return R::fail("io.write", "cannot move " + p.generic_string() + ": " + ec.message());
        }
    }

    std::string readme =
        "These songs were picked because they differ most from each other.\n"
        "Nobody has listened to them yet.\n"
        "The numbers below are guards recorded by the checks, not quality judgements.\n\n"
        "Rule: farthest-point/1. The first song is the one with the lowest number. Each next song is the one farthest from "
        "the songs already picked. A tempo difference counts up to 1 (a full point at 40 bpm), and each different family, "
        "metre, scale or feel counts 1. Ties go to the lower song number.\n\n";
    std::string m3u = "#EXTM3U\n";
    JsonArray picks;
    for (std::size_t n = 0; n < order.size(); ++n) {
        const auto& c = cands[order[n]];
        const std::string file = two(static_cast<int>(n + 1)) + " - song " + four(c.cell) + " - " + pickFileTitle(c.title) + ".mid";
        fs::copy_file(run / fs::path(c.dir) / fs::path(c.midi), out / file, fs::copy_options::overwrite_existing, ec);
        if (ec) return R::fail("io.write", "cannot copy " + c.midi + " of " + c.dir + ": " + ec.message());
        m3u += file + "\n";
        readme += two(static_cast<int>(n + 1)) + " song " + four(c.cell) + " " + (c.title.empty() ? std::string("(untitled)") : c.title) +
                  ": tempo " + bpmText(c.bpm) + ", metre " + c.cat[1] + ", family " + c.cat[0] + ", scale " + c.cat[2] + ", feel " + c.cat[3] + "\n";
        picks.push_back(Json(JsonObject{{"order", static_cast<int>(n + 1)}, {"cell", c.cell}, {"dir", c.dir}, {"file", file}, {"midi_sha256", c.midiSha}}));
    }
    JsonArray candJson;
    for (const auto& c : cands) {
        JsonObject f{{"bpm", c.bpm}};
        for (int i = 0; i < 4; ++i) f[kCategories[i]] = c.cat[i];
        candJson.push_back(Json(JsonObject{{"cell", c.cell}, {"dir", c.dir}, {"facts", Json(f)}}));
    }
    JsonArray cats;
    for (const char* k : kCategories) cats.push_back(Json(k));
    Json doc = Json::object();
    doc["schema"] = kPicksSchema;
    doc["rule"] = kPicksRule;
    doc["count"] = count;
    doc["picked"] = static_cast<int>(order.size());
    doc["weights"] = JsonObject{{"tempo_span", 40}, {"categories", Json(cats)}};
    doc["candidates"] = candJson;
    doc["skipped"] = skipped;
    doc["picks"] = picks;
    // MG-4760: each file is reported as written only when all of it is on the disk.
    const std::vector<std::pair<std::string, std::string>> files = {{"READ ME.txt", readme}, {"0 Play first.m3u8", m3u}, {"picks.json", doc.dump() + "\n"}};
    for (const auto& [name, text] : files)
        if (const Status st = platform::saveAtomic(out / name, text); !st && st.error().code == "io.folder_flush") {
            if (note) *note = st.error().message;  // the file is in place
        } else if (!st)
            return R::fail("io.write", "cannot write the pick file " + name + " in " + out.generic_string());
    return doc;
}

}  // namespace mg::factory
