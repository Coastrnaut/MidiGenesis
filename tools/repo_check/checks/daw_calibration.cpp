// daw-calibration (MG-1091 amendment 001, programme item F27 "REAPER and calibration", owner decision 115).
//
//   mg_repo_check daw-calibration EVIDENCE_DIR [--receipts DIR] [--expect NAME=N ...] [--report FILE]
//
// Reconciles one exported REAPER calibration evidence folder (Music's private calibration batches, read in place:
// evidence.json, events.tsv, titles.tsv and checksums.json) and, optionally, a folder of MG-3608 audibility receipts.
// It never starts REAPER and never writes into the evidence folder.
//
// Counts (each may be pinned with --expect): references (titles in the coverage table), attacks (sum of their
// attacks), probes (measured events), titles (distinct titles probed), batches (completed batches).
// Findings (exit 1):
//   checksum <file>           checksums.json names a file whose sha256 differs or that is missing
//   incomplete                pending batches, invalid batches, completed != total, returned or verified != events
//   duplicate-identity <id>   one event id twice (a duplicate pass identity)
//   reused-stem <sha>         one waveform sha256 behind two events
//   clipped <id>              a clipping status, or a true peak at or above 0 dBTP
//   silent-target <id>        a measured event whose peak is at the -180 dBFS floor
//   wrong-setup <title>       one title probed with two MIDI or mix identities
//   repeat-disagreement <id>  two events of the same exact event cell whose status or final outcome differ, or whose
//                             peaks differ by more than 1 dB
//   tsv-drift                 events.tsv does not hold exactly the evidence's event ids
//   expect <name>             a pinned count differs
//   receipt <file>            a receipt is unreadable, has no cell, or its content address differs
//   receipt-repeat <cell>     two receipts of one cell with different verdicts
// Joins (reported, never a finding): low peaks against unavailable loudness readings by event id; unavailable readings
// by reason; organ openings (an Organ track, or an opening expression swell) whose plateau stays unknown; receipts
// against probes by exact cell (title, track, written key, compensated key, velocity, gate within 1 ms).
// Scope: each result holds for that exact event in that setup only; no key-wide or instrument-wide claim is made.
// Exit 0 no finding; 1 findings; 2 usage or unreadable input; 77 NOT RUN when EVIDENCE_DIR does not exist (the private
// evidence is not in git; a CTest skip, never a pass).
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <sstream>

#include "midigenesis/core/project.h"
#include "repo_check.h"

namespace mg::repo_check {
namespace {

constexpr int kNotRun = 77;

struct Finding {
    std::string kind, detail;
};

struct Event {
    std::string id, title, track, status, final, reason, wav, midi, mix, caution;
    std::int64_t tick = 0;
    int written = 0, trigger = 0, velocity = 0;
    double peak = -180, truePeak = -180, gate = 0;
    bool swell = false, hasTruePeak = false;
    std::string controllers;
    std::string cell() const {
        std::ostringstream s;
        s << title << '|' << track << '|' << tick << '|' << written << '|' << trigger << '|' << velocity << '|' << controllers;
        return s.str();
    }
};

std::string fileSha(const fs::path& p, bool* ok) {
    auto text = readText(p);
    *ok = text.has_value();
    return text ? sha256Hex(*text) : std::string();
}

bool isOrgan(const Event& e) {
    std::string t = e.track;
    for (auto& ch : t) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return t.find("organ") != std::string::npos;
}

struct Totals {
    std::map<std::string, std::int64_t> counts;
    std::vector<Finding> findings;
    std::vector<std::string> lines;  // join report lines
    Json report = Json::object();
};

int usage() {
    std::cout << "usage: mg_repo_check daw-calibration EVIDENCE_DIR [--receipts DIR] [--expect NAME=N ...] [--report FILE]\n";
    return kExitError;
}

void joinReceipts(const fs::path& dir, const std::vector<Event>& events, Totals& t) {
    std::error_code ec;
    if (!fs::is_directory(dir, ec)) {
        t.lines.push_back("receipts: NOT RUN (no receipt folder: " + utf8(dir.filename()) + ")");
        return;
    }
    std::map<std::string, const Event*> byCell;  // title|track|written|trigger|velocity
    auto cellOf = [](const std::string& title, const std::string& track, int key, int trigger, int vel) {
        return title + '|' + track + '|' + std::to_string(key) + '|' + std::to_string(trigger) + '|' + std::to_string(vel);
    };
    std::multimap<std::string, const Event*> probes;
    for (const auto& e : events) probes.emplace(cellOf(e.title, e.track, e.written, e.trigger, e.velocity), &e);
    std::map<std::string, std::string> verdictOfCell;
    std::int64_t receipts = 0, joined = 0, unjoined = 0;
    std::map<std::string, std::int64_t> verdicts;
    std::vector<fs::path> files;
    for (auto it = fs::recursive_directory_iterator(dir, ec); !ec && it != fs::recursive_directory_iterator(); it.increment(ec))
        if (it->is_regular_file() && it->path().extension() == ".json") files.push_back(it->path());
    std::sort(files.begin(), files.end());
    for (const auto& f : files) {
        std::string err;
        auto j = readJson(f, &err);
        const std::string name = utf8(f.filename());
        if (!j || !(*j)["cell"].isObject() || !(*j)["verdict"].isString()) {
            t.findings.push_back({"receipt", name});
            continue;
        }
        if (sha256Hex(j->dump()) != utf8(f.stem())) {
            t.findings.push_back({"receipt", name + " (content address differs)"});
            continue;
        }
        ++receipts;
        const Json& c = (*j)["cell"];
        const std::string verdict = (*j)["verdict"].asString();
        ++verdicts[verdict];
        const std::string cellId = (*j)["cell_id"].asString();
        auto [pos, fresh] = verdictOfCell.emplace(cellId, verdict);
        if (!fresh && pos->second != verdict) t.findings.push_back({"receipt-repeat", cellId.substr(0, 16)});
        const std::string key = cellOf(c["title"].asString(), c["track"].asString(), static_cast<int>(c["key"].asInt()),
                                       static_cast<int>(c["trigger"].asInt()), static_cast<int>(c["velocity"].asInt()));
        bool hit = false;
        auto [lo, hi] = probes.equal_range(key);
        for (auto p = lo; p != hi; ++p)
            if (std::fabs(p->second->gate - c["gate_s"].asDouble()) <= 1e-3) hit = true;
        hit ? ++joined : ++unjoined;
    }
    t.counts["receipts"] = receipts;
    std::ostringstream s;
    s << "receipts: " << receipts << " (";
    bool first = true;
    for (const auto& [v, n] : verdicts) s << (first ? "" : ", ") << v << ' ' << n, first = false;
    s << "); same exact cell as a calibration probe " << joined << ", no calibration probe " << unjoined;
    t.lines.push_back(s.str());
    JsonObject r;
    r["receipts"] = receipts;
    r["joined_exact_cell"] = joined;
    r["without_probe"] = unjoined;
    JsonObject vo;
    for (const auto& [v, n] : verdicts) vo[v] = n;
    r["verdicts"] = Json(vo);
    JsonObject rep = t.report.asObject();
    rep["receipts"] = Json(r);
    t.report = Json(rep);
}

int reconcile(const fs::path& dir, const std::optional<fs::path>& receipts, Totals& t) {
    std::string err;
    // 1. checksums
    if (auto sums = readJson(dir / "checksums.json", &err); sums && sums->isObject()) {
        for (const auto& [name, sha] : sums->asObject()) {
            bool ok = false;
            const std::string got = fileSha(dir / pathFromUtf8(name), &ok);
            if (!ok || got != sha.asString()) t.findings.push_back({"checksum", name});
        }
    } else {
        t.findings.push_back({"checksum", "checksums.json"});
    }
    auto ev = readJson(dir / "evidence.json", &err);
    if (!ev || !(*ev)["events"].isArray() || !(*ev)["coverage"]["titles"].isArray()) {
        std::cout << "daw_calibration: evidence.json unreadable or not a calibration evidence export\n";
        return kExitError;
    }
    const Json& e = *ev;
    // 2. events
    std::vector<Event> events;
    for (const auto& x : e["events"].asArray()) {
        Event v;
        v.id = x["id"].asString();
        v.title = x["title"].asString();
        v.track = x["track"].asString();
        v.status = x["status"].asString();
        v.final = x["final"].asString();
        v.reason = x["reason"].asString();
        v.wav = x["wav_sha256"].asString();
        v.midi = x["midi_sha256"].asString();
        v.mix = x["mix_sha256"].asString();
        v.caution = x["caution"].asString();
        v.tick = x["tick"].asInt();
        v.written = static_cast<int>(x["written"].asInt());
        v.trigger = static_cast<int>(x["trigger"].asInt());
        v.velocity = static_cast<int>(x["velocity"].asInt());
        v.peak = x["peak_dbfs"].isNumber() ? x["peak_dbfs"].asDouble() : -180.0;
        v.hasTruePeak = x["true_peak_dbtp"].isNumber();
        v.truePeak = x["true_peak_dbtp"].asDouble(-180.0);
        v.gate = x["expression"]["gate_seconds"].asDouble(0.0);
        v.swell = x["expression"]["opening_swell"].asBool(false);
        v.controllers = x["controllers"].dump();
        events.push_back(std::move(v));
    }
    // 3. completeness
    const std::int64_t n = static_cast<std::int64_t>(events.size());
    if (e["pending"].asInt() != 0 || (e["invalid"].isArray() && !e["invalid"].asArray().empty()) ||
        e["completed_batches"].asInt() != e["total_batches"].asInt() || e["returned"].asInt() != n ||
        e["reconciled"]["verified"].asInt() != n)
        t.findings.push_back({"incomplete", "batches " + std::to_string(e["completed_batches"].asInt()) + "/" +
                                                std::to_string(e["total_batches"].asInt()) + ", events " + std::to_string(n)});
    // 4. counts
    std::int64_t attacks = 0;
    for (const auto& r : e["coverage"]["titles"].asArray()) attacks += r["attacks"].asInt();
    std::set<std::string> titles;
    for (const auto& v : events) titles.insert(v.title);
    t.counts["references"] = static_cast<std::int64_t>(e["coverage"]["titles"].asArray().size());
    t.counts["attacks"] = attacks;
    t.counts["probes"] = n;
    t.counts["titles"] = static_cast<std::int64_t>(titles.size());
    t.counts["batches"] = e["completed_batches"].asInt();
    // 5. identity, stems, clipping, silence, setup, repeats
    std::map<std::string, int> ids, wavs;
    std::map<std::string, std::pair<std::string, std::string>> setupOf;
    std::map<std::string, const Event*> cells;
    for (const auto& v : events) {
        if (++ids[v.id] == 2) t.findings.push_back({"duplicate-identity", v.id.substr(0, 16)});
        if (!v.wav.empty() && ++wavs[v.wav] == 2) t.findings.push_back({"reused-stem", v.wav.substr(0, 16)});
        if (v.status == "clipping risk" || v.final == "clipping risk" || (v.hasTruePeak && v.truePeak >= 0))
            t.findings.push_back({"clipped", v.id.substr(0, 16)});
        if (v.final == "measured" && v.peak <= -180.0) t.findings.push_back({"silent-target", v.id.substr(0, 16)});
        auto [s, fresh] = setupOf.emplace(v.title, std::make_pair(v.midi, v.mix));
        if (!fresh && s->second != std::make_pair(v.midi, v.mix)) t.findings.push_back({"wrong-setup", v.title});
        auto [c, newCell] = cells.emplace(v.cell(), &v);
        if (!newCell && c->second->id != v.id &&
            (c->second->status != v.status || c->second->final != v.final || std::fabs(c->second->peak - v.peak) > 1.0))
            t.findings.push_back({"repeat-disagreement", v.id.substr(0, 16)});
    }
    // 6. events.tsv holds exactly the ids
    if (auto tsv = readText(dir / "events.tsv")) {
        std::istringstream in(*tsv);
        std::string line, header;
        std::getline(in, header);
        std::vector<std::string> cols;
        {
            std::istringstream h(header);
            for (std::string col; std::getline(h, col, '\t');) cols.push_back(col);
        }
        const auto idCol = std::find(cols.begin(), cols.end(), "id") - cols.begin();
        std::multiset<std::string> rows;
        while (std::getline(in, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (line.empty()) continue;
            std::istringstream r(line);
            std::string cell;
            for (long i = 0; std::getline(r, cell, '\t'); ++i)
                if (i == idCol) rows.insert(cell);
        }
        std::multiset<std::string> want;
        for (const auto& v : events) want.insert(v.id);
        if (rows != want) t.findings.push_back({"tsv-drift", std::to_string(rows.size()) + " rows, " + std::to_string(want.size()) + " events"});
    } else {
        t.findings.push_back({"tsv-drift", "events.tsv missing"});
    }
    // 7. joins
    std::set<std::string> low, unavailable;
    std::map<std::string, std::int64_t> reasons;
    std::int64_t organUnknown = 0, swellUnknown = 0, organOpenings = 0;
    for (const auto& v : events) {
        if (v.status == "low" || v.final == "low") low.insert(v.id);
        if (v.final == "unavailable") {
            unavailable.insert(v.id);
            ++reasons[v.reason.empty() ? "(no reason)" : v.reason];
            if (isOrgan(v)) ++organOpenings;
        }
        if (isOrgan(v) && v.swell) ++organUnknown;
        if (v.swell) ++swellUnknown;
    }
    std::int64_t both = 0;
    for (const auto& id : low) both += unavailable.count(id);
    t.lines.push_back("low peaks " + std::to_string(low.size()) + ", unavailable loudness " + std::to_string(unavailable.size()) +
                      ", joined by id " + std::to_string(both) + " (low only " + std::to_string(low.size() - both) +
                      ", unavailable only " + std::to_string(unavailable.size() - both) + ")");
    t.lines.push_back("organ openings unavailable " + std::to_string(organOpenings) + "; opening swells with the plateau unknown " +
                      std::to_string(swellUnknown) + " (organ " + std::to_string(organUnknown) + ")");
    for (const auto& [r, k] : reasons) t.lines.push_back("unavailable: " + std::to_string(k) + " x " + r);
    t.lines.push_back("scope: per exact event and setup; no key-wide or instrument-wide claim; evidence stops at the probed events");
    JsonObject rep;
    for (const auto& [k, v] : t.counts) rep[k] = v;
    rep["low"] = static_cast<std::int64_t>(low.size());
    rep["unavailable"] = static_cast<std::int64_t>(unavailable.size());
    rep["low_and_unavailable"] = both;
    rep["organ_openings_unavailable"] = organOpenings;
    rep["swell_plateau_unknown"] = swellUnknown;
    JsonArray lowIds, unIds;
    for (const auto& id : low) lowIds.push_back(id);
    for (const auto& id : unavailable) unIds.push_back(id);
    rep["low_ids"] = Json(lowIds);
    rep["unavailable_ids"] = Json(unIds);
    rep["set_sha256"] = e["set_sha256"];
    rep["setup_sha256"] = e["setup"];
    rep["scope"] = "per exact event and setup; no key-wide or instrument-wide claim";
    t.report = Json(rep);
    if (receipts) joinReceipts(*receipts, events, t);
    return kExitOk;
}

int calibrationMain(const Context& ctx) {
    if (ctx.args.empty()) return usage();
    const fs::path dir = pathFromUtf8(ctx.args[0]);
    std::optional<fs::path> receipts, reportFile;
    std::map<std::string, std::int64_t> expect;
    for (std::size_t i = 1; i < ctx.args.size(); ++i) {
        const std::string& a = ctx.args[i];
        if (i + 1 >= ctx.args.size()) return usage();
        const std::string& v = ctx.args[++i];
        if (a == "--receipts") receipts = pathFromUtf8(v);
        else if (a == "--report") reportFile = pathFromUtf8(v);
        else if (a == "--expect") {
            const auto eq = v.find('=');
            if (eq == std::string::npos) return usage();
            try {
                expect[v.substr(0, eq)] = std::stoll(v.substr(eq + 1));
            } catch (...) {
                return usage();
            }
        } else {
            return usage();
        }
    }
    std::error_code ec;
    if (!fs::is_directory(dir, ec)) {
        std::cout << "daw_calibration: NOT RUN (calibration evidence not available: " << utf8(dir.filename()) << "; private, not in git)\n";
        return kNotRun;
    }
    Totals t;
    if (int rc = reconcile(dir, receipts, t); rc != kExitOk) return rc;
    for (const auto& [k, want] : expect) {
        auto it = t.counts.find(k);
        if (it == t.counts.end() || it->second != want)
            t.findings.push_back({"expect", k + " " + (it == t.counts.end() ? std::string("absent") : std::to_string(it->second)) +
                                               " != " + std::to_string(want)});
    }
    std::cout << "daw_calibration: references " << t.counts["references"] << ", attacks " << t.counts["attacks"] << ", probes "
              << t.counts["probes"] << ", titles " << t.counts["titles"] << ", batches " << t.counts["batches"] << "\n";
    for (const auto& l : t.lines) std::cout << "daw_calibration: " << l << "\n";
    for (const auto& f : t.findings) std::cout << "FINDING " << f.kind << " " << f.detail << "\n";
    if (reportFile) {
        JsonObject rep = t.report.asObject();
        JsonArray fs_;
        for (const auto& f : t.findings) fs_.push_back(f.kind + " " + f.detail);
        rep["findings"] = Json(fs_);
        rep["schema"] = "mg.daw.calibration-reconcile/1";
        std::ofstream(*reportFile, std::ios::binary) << Json(rep).dump(1) << "\n";
    }
    if (!t.findings.empty()) {
        std::cout << "daw_calibration: " << t.findings.size() << " finding(s)\n";
        return kExitDefects;
    }
    std::cout << "daw_calibration: OK\n";
    return kExitOk;
}

// ---------------------------------------------------------------- planted cases

std::string eventJson(const std::string& id, const std::string& title, const std::string& track, int key, int vel,
                      const std::string& status, const std::string& final, double peak, const std::string& wav,
                      bool swell = false, const std::string& reason = "", double truePeak = -20, const std::string& mix = "m1") {
    std::ostringstream s;
    s << R"({"id": ")" << id << R"(", "title": ")" << title << R"(", "track": ")" << track << R"(", "tick": 0, "written": )" << key
      << R"(, "trigger": )" << key << R"(, "velocity": )" << vel << R"(, "controllers": {}, "status": ")" << status
      << R"(", "final": ")" << final << R"(", "reason": ")" << reason << R"(", "peak_dbfs": )" << peak
      << R"(, "true_peak_dbtp": )" << truePeak << R"(, "wav_sha256": ")" << wav << R"(", "midi_sha256": "d1", "mix_sha256": ")"
      << mix << R"(", "expression": {"gate_seconds": 0.5, "opening_swell": )" << (swell ? "true" : "false") << "}}";
    return s.str();
}

void writeEvidence(const TempTree& t, const std::vector<std::string>& events, int completed = 2, int pending = 0,
                   bool tsvOk = true) {
    std::string ev = R"({"completed_batches": )" + std::to_string(completed) + R"(, "total_batches": 2, "pending": )" +
                     std::to_string(pending) + R"(, "invalid": [], "returned": )" + std::to_string(events.size()) +
                     R"(, "reconciled": {"verified": )" + std::to_string(events.size()) +
                     R"(}, "set_sha256": "s", "setup": "u", "coverage": {"titles": [{"id": "001", "attacks": 10}, {"id": "002", "attacks": 5}, {"id": "003", "attacks": 0}]}, "events": [)";
    std::string tsv = "title\tid\n";
    for (std::size_t i = 0; i < events.size(); ++i) {
        ev += (i ? ", " : "") + events[i];
        auto j = Json::parse(events[i]).value();
        if (tsvOk || i) tsv += j["title"].asString() + "\t" + j["id"].asString() + "\n";
    }
    ev += "]}";
    t.write("ev/evidence.json", ev);
    t.write("ev/events.tsv", tsv);
    t.write("ev/titles.tsv", "title\tattacks\n");
    t.write("ev/checksums.json", R"({"evidence.json": ")" + sha256Hex(ev) + R"(", "events.tsv": ")" + sha256Hex(tsv) +
                                     R"(", "titles.tsv": ")" + sha256Hex(std::string("title\tattacks\n")) + R"("})");
}

std::vector<std::string> goodEvents() {
    return {eventJson("e1", "001", "02 Snare", 38, 88, "response", "measured", -13, "w1"),
            eventJson("e2", "001", "15 Organ", 47, 20, "low", "unavailable", -70, "w2", true, "quiet opening"),
            eventJson("e3", "002", "17 Trumpet", 64, 40, "response", "unavailable", -40, "w3", false, "render too short"),
            eventJson("e4", "002", "16 Strings", 98, 30, "low", "low", -75, "w4")};
}

void calibrationSelfTest(Cases& c, const Context& base) {
    auto run = [&](const TempTree& t, std::vector<std::string> extra = {}) {
        Context ctx = base;
        ctx.args = {utf8(t.root() / "ev")};
        ctx.args.insert(ctx.args.end(), extra.begin(), extra.end());
        return runCaptured(calibrationMain, ctx);
    };
    {
        TempTree t("daw_cal_ok");
        writeEvidence(t, goodEvents());
        const auto o = run(t, {"--expect", "references=3", "--expect", "attacks=15", "--expect", "probes=4", "--expect", "titles=2",
                               "--expect", "batches=2"});
        c.expect("ok", o.exit == 0 && o.contains("daw_calibration: OK"), "complete evidence passes");
        c.expect("join", o.contains("low peaks 2, unavailable loudness 2, joined by id 1 (low only 1, unavailable only 1)"),
                 "low and unavailable joined by id");
        c.expect("organ", o.contains("organ openings unavailable 1; opening swells with the plateau unknown 1 (organ 1)"), "organ openings");
        c.expect("scope", o.contains("no key-wide or instrument-wide claim"), "scope line");
        const auto bad = run(t, {"--expect", "probes=5"});
        c.expect("expect", bad.exit == 1 && bad.contains("FINDING expect probes 4 != 5"), "pinned count differs");
    }
    {
        TempTree t("daw_cal_none");
        Context ctx = base;
        ctx.args = {utf8(t.root() / "missing")};
        const auto o = runCaptured(calibrationMain, ctx);
        c.expect("not-run", o.exit == kNotRun && o.contains("NOT RUN"), "missing evidence is NOT RUN, never OK");
    }
    struct Planted {
        const char* name;
        std::vector<std::string> events;
        const char* finding;
    };
    auto ev = goodEvents();
    const std::vector<Planted> planted = {
        {"duplicate-identity", {ev[0], eventJson("e1", "001", "02 Snare", 38, 88, "response", "measured", -13, "w9")}, "FINDING duplicate-identity e1"},
        {"reused-stem", {ev[0], eventJson("e5", "001", "02 Snare", 40, 88, "response", "measured", -13, "w1")}, "FINDING reused-stem w1"},
        {"clipped", {ev[0], eventJson("e5", "001", "03 Kick", 36, 127, "clipping risk", "clipping risk", 0, "w5", false, "", 0.2)}, "FINDING clipped e5"},
        {"silent-target", {ev[0], eventJson("e5", "001", "03 Kick", 36, 127, "response", "measured", -180, "w5")}, "FINDING silent-target e5"},
        {"wrong-setup", {ev[0], eventJson("e5", "001", "03 Kick", 36, 127, "response", "measured", -10, "w5", false, "", -10, "m2")}, "FINDING wrong-setup 001"},
        {"repeat-disagreement", {ev[0], eventJson("e5", "001", "02 Snare", 38, 88, "low", "low", -70, "w5")}, "FINDING repeat-disagreement e5"},
    };
    for (const auto& p : planted) {
        TempTree t(std::string("daw_cal_") + p.name);
        writeEvidence(t, p.events);
        const auto o = run(t);
        c.expect(p.name, o.exit == 1 && o.contains(p.finding), p.finding);
    }
    {
        TempTree t("daw_cal_repeat_agree");
        writeEvidence(t, {ev[0], eventJson("e5", "001", "02 Snare", 38, 88, "response", "measured", -13.4, "w5")});
        c.expect("repeat-agree", run(t).exit == 0, "an agreeing repeat of one cell is no finding");
    }
    {
        TempTree t("daw_cal_pending");
        writeEvidence(t, goodEvents(), 1, 3);
        c.expect("incomplete", run(t).contains("FINDING incomplete"), "pending batches");
    }
    {
        TempTree t("daw_cal_tsv");
        writeEvidence(t, goodEvents(), 2, 0, false);
        c.expect("tsv-drift", run(t).contains("FINDING tsv-drift"), "events.tsv missing a row");
    }
    {
        TempTree t("daw_cal_sum");
        writeEvidence(t, goodEvents());
        t.write("ev/titles.tsv", "changed\n");
        c.expect("checksum", run(t).contains("FINDING checksum titles.tsv"), "changed file");
    }
    {
        TempTree t("daw_cal_receipts");
        writeEvidence(t, goodEvents());
        auto receipt = [&](const std::string& cellId, const std::string& verdict, int vel) {
            const std::string body = Json::parse(R"({"cell_id": ")" + cellId + R"(", "verdict": ")" + verdict +
                                                 R"(", "cell": {"title": "001", "track": "15 Organ", "key": 47, "trigger": 47, "velocity": )" +
                                                 std::to_string(vel) + R"(, "gate_s": 0.5}})").value().dump();
            t.write("rc/" + cellId.substr(0, 4) + "/" + sha256Hex(body) + ".json", body);
        };
        receipt("cellA", "pass", 20);
        receipt("cellB", "fail", 5);
        const auto o = run(t, {"--receipts", utf8(t.root() / "rc")});
        c.expect("receipts-join", o.exit == 0 && o.contains("receipts: 2 (fail 1, pass 1); same exact cell as a calibration probe 1, no calibration probe 1"),
                 "receipts joined by exact cell");
        receipt("cellA", "fail", 21);
        c.expect("receipt-repeat", run(t, {"--receipts", utf8(t.root() / "rc")}).contains("FINDING receipt-repeat cellA"),
                 "one cell with two verdicts");
        t.write("rc/x/0000.json", R"({"cell": {}, "verdict": "pass"})");
        c.expect("receipt-address", run(t, {"--receipts", utf8(t.root() / "rc")}).contains("FINDING receipt 0000.json"),
                 "content address differs");
    }
}

}  // namespace

MG_REPO_CHECK(daw_calibration, "daw-calibration",
              "REAPER calibration evidence reconciled by event id and joined with audibility receipts (F27, MG-1091 amendment 001)",
              calibrationMain, calibrationSelfTest);

}  // namespace mg::repo_check
