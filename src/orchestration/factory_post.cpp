// MG-3657: the song factory post-step, events and checker (include/midigenesis/orchestration/factory_post.h).
#include "midigenesis/orchestration/factory_post.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <set>
#include <sstream>

#include "midigenesis/ai/factory.h"
#include "midigenesis/analysis/corpus.h"
#include "midigenesis/analysis/factory_extra.h"
#include "midigenesis/analysis/factory_judge.h"
#include "midigenesis/analysis/genre_selection.h"
#include "midigenesis/analysis/must_sound.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/record_append.h"
#include "midigenesis/midi/note_events.h"
#include "midigenesis/mgl/chart_check.h"
#include "midigenesis/mgl/edit_trace.h"
#include "midigenesis/orchestration/factory_record.h"
#include "midigenesis/orchestration/factory_provenance.h"

namespace mg::orch::factory {

namespace fs = std::filesystem;
namespace judge = mg::analysis::factory;
namespace frec = mg::factory;

namespace {

template <class T>
Result<T> failR(const std::string& code, const std::string& message) { return Result<T>::fail(code, message); }

bool strictOutcomeText(const std::string& v) { return v == "strict pass" || v == "strict_pass"; }

Status guardPath(const std::string& path) {
    if (path.empty()) return okStatus();
    auto g = analysis::corpus::holdoutGuard(path);
    if (!g.ok()) return Status::fail("factory.holdout_path", g.error().message);
    return okStatus();
}

Result<std::string> readFile(const std::string& path, std::size_t limit = 64u * 1024u * 1024u) {
    auto r = platform::readLimited(pathFromUtf8(path), limit);
    if (!r.ok()) return failR<std::string>("factory.io", "cannot read " + path + ": " + r.error().message);
    return r.value();
}

// MG-4204: the tempo and metre the reply's request asked for. No request, or one that gives no single pair, is no error.
std::optional<frec::AskedTempo> askedTempo(const PostOptions& o) {
    if (o.asked) return o.asked->felt > 0 ? o.asked : std::nullopt;
    std::string request;
    for (const auto& [n, p] : o.pins)
        if (n == "prompt") request = p;
    if (request.empty() && !o.reply.empty()) {
        std::error_code ec;
        const fs::path dir = fs::absolute(pathFromUtf8(o.reply), ec).parent_path();
        if (ec) return std::nullopt;
        std::vector<fs::path> places{dir / "request.txt"};
        if (pathToUtf8(dir.filename()).rfind("attempt-", 0) == 0) places.push_back(dir.parent_path() / "request.txt");
        for (const auto& p : places)
            if (request.empty() && fs::is_regular_file(p, ec)) request = pathToUtf8(p);
    }
    if (request.empty() || !guardPath(request).ok()) return std::nullopt;
    const auto text = readFile(request, std::size_t{1} << 20);
    return text.ok() ? frec::askedTempoOf(text.value()) : std::nullopt;
}

// MG-4204: the remark on a compound song that starts at the felt number (it plays at two thirds of the asked speed), or
// null. The speed and metre are the ones the MIDI starts with, whichever chart line set them.
Json feltTempoRemark(const frec::AskedTempo& asked, const chart::BuiltSong& song) {
    double tempo = 0;
    std::string metre;
    for (const auto& m : song.meta) {
        if (m.tick != 0) continue;
        if (m.kind == 0x51 && m.data.size() == 3) {
            const int usPerQuarter = (m.data[0] << 16) | (m.data[1] << 8) | m.data[2];
            if (usPerQuarter > 0) tempo = std::round(60e6 / usPerQuarter * 100.0) / 100.0;
        } else if (m.kind == 0x58 && m.data.size() >= 2 && m.data[1] < 8) {
            metre = std::to_string(m.data[0]) + "/" + std::to_string(1 << m.data[1]);
        }
    }
    if (!frec::isCompoundMetre(asked.metre) || !frec::isCompoundMetre(metre) || tempo != static_cast<double>(asked.felt)) return Json();
    const int expected = frec::writtenTempo(asked.felt);
    const std::string felt = std::to_string(asked.felt);
    Json r = Json::object();
    r["code"] = "factory.tempo.felt";
    r["message"] = "the song starts at TEMPO " + felt + ", the felt tempo asked for; in " + asked.metre + " the felt " + felt +
                   " is written as TEMPO " + std::to_string(expected);
    r["felt"] = asked.felt;
    r["expected"] = expected;
    r["metre"] = asked.metre;
    r["request_sha256"] = asked.requestSha256;
    return r;
}

// Writes a new file and never replaces one (placeNewFile: the name is taken only if nothing has it).
Status writeNew(const fs::path& target, const std::string& bytes) {
    static std::atomic<unsigned> counter{0};
    const fs::path tmp = target.parent_path() /
                         ("." + pathToUtf8(target.filename()) + ".new-" + std::to_string(++counter) + "-" +
                          std::to_string(std::chrono::steady_clock::now().time_since_epoch().count() % 1000000007));
    {
        std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
        if (!out) return Status::fail("factory.io", "cannot create " + pathToUtf8(tmp));
        out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
        out.flush();
        if (!out) {
            out.close();
            std::error_code ec;
            fs::remove(tmp, ec);
            return Status::fail("factory.io", "cannot write " + pathToUtf8(tmp));
        }
    }
    auto st = platform::placeNewFile(tmp, target);
    if (!st.ok() && st.error().code != "io.folder_flush") {
        std::error_code ec;
        fs::remove(tmp, ec);
        return Status::fail(st.error().code == "io.exists" ? "factory.attempt_exists" : "factory.io",
                            "cannot place " + pathToUtf8(target) + ": " + st.error().message);
    }
    return okStatus();
}

// The attempt numbers present in the song folder.
std::vector<int> attempts(const fs::path& dir) {
    std::vector<int> out;
    std::error_code ec;
    if (!fs::is_directory(dir, ec)) return out;
    for (const auto& e : fs::directory_iterator(dir, ec)) {
        const std::string name = pathToUtf8(e.path().filename());
        if (!e.is_directory() || name.rfind("attempt-", 0) != 0) continue;
        try {
            std::size_t used = 0;
            const int n = std::stoi(name.substr(8), &used);
            if (used == name.size() - 8 && n > 0) out.push_back(n);
        } catch (...) {
        }
    }
    std::sort(out.begin(), out.end());
    return out;
}

std::string genericRel(const fs::path& base, const fs::path& p) { return pathToGenericUtf8(fs::relative(p, base)); }

// The chart text of a reply: the lines between BEGIN CHART and END CHART when both are there, else the whole reply.
std::string chartOfReply(const std::string& reply) {
    std::vector<std::string> lines;
    std::string cur;
    std::istringstream in(reply);
    std::string line;
    int begin = -1, end = -1, i = 0;
    std::vector<std::string> all;
    while (std::getline(in, line)) {
        std::string t = line;
        if (!t.empty() && t.back() == '\r') t.pop_back();
        const auto a = t.find_first_not_of(" \t");
        const auto b = t.find_last_not_of(" \t");
        const std::string trimmed = a == std::string::npos ? "" : t.substr(a, b - a + 1);
        if (trimmed == "BEGIN CHART" && begin < 0) begin = i;
        else if (trimmed == "END CHART" && begin >= 0 && end < 0) end = i;
        all.push_back(line);
        ++i;
    }
    if (begin < 0 || end < 0) return reply;
    std::string out;
    for (int k = begin + 1; k < end; ++k) out += all[static_cast<std::size_t>(k)] + "\n";
    return out;
}

bool hasChartStatement(const std::string& text) {
    std::istringstream in(text);
    std::string line;
    while (std::getline(in, line)) {
        const auto a = line.find_first_not_of(" \t");
        if (a == std::string::npos) continue;
        const std::string t = line.substr(a);
        auto word = [&](const char* w) {
            const std::size_t n = std::char_traits<char>::length(w);
            return t.compare(0, n, w) == 0 && (t.size() == n || t[n] == ' ' || t[n] == '\t' || t[n] == '\r');
        };
        if (word("SONG") || word("PAT")) return true;
    }
    return false;
}

Json reason(const std::string& code, const std::string& message) {
    Json r = Json::object();
    r["code"] = code;
    r["message"] = message;
    return r;
}

// Fingerprints from a file (number -> fingerprint) or a folder (every */fingerprint.json with its number).
Status loadCatalogue(const std::string& path, std::vector<std::pair<std::string, judge::Fingerprint>>& out, Json& inputs) {
    if (auto g = guardPath(path); !g.ok()) return g;
    std::error_code ec;
    const fs::path p = pathFromUtf8(path);
    if (fs::is_directory(p, ec)) {
        std::vector<fs::path> files;
        for (auto it = fs::recursive_directory_iterator(p, ec); !ec && it != fs::recursive_directory_iterator(); it.increment(ec)) {
            if (it->is_regular_file() && it->path().filename() == "fingerprint.json") files.push_back(it->path());
        }
        if (ec) return Status::fail("factory.io", "cannot list the catalogue folder " + path);
        std::sort(files.begin(), files.end());
        std::string listing;
        for (const auto& f : files) {
            auto bytes = readFile(pathToUtf8(f));
            if (!bytes.ok()) return bytes.error();
            auto j = Json::parse(bytes.value());
            if (!j.ok()) return Status::fail("factory.catalogue.bad", pathToUtf8(f) + ": " + j.error().message);
            auto fp = judge::fingerprintFromJson(j.value());
            if (!fp.ok()) return Status::fail(fp.error().code, pathToUtf8(f) + ": " + fp.error().message);
            out.emplace_back(j.value()["number"].asString(), fp.value());
            listing += genericRel(p, f) + " " + sha256Hex(bytes.value()) + "\n";
        }
        inputs["catalogue:" + path] = sha256Hex(listing);
        return okStatus();
    }
    auto bytes = readFile(path);
    if (!bytes.ok()) return bytes.error();
    auto j = Json::parse(bytes.value());
    if (!j.ok() || !j.value().isObject()) return Status::fail("factory.catalogue.bad", path + ": not a JSON object of fingerprints");
    for (const auto& [nr, v] : j.value().asObject()) {
        auto fp = judge::fingerprintFromJson(v);
        if (!fp.ok()) return Status::fail(fp.error().code, path + " " + nr + ": " + fp.error().message);
        out.emplace_back(nr, fp.value());
    }
    inputs["catalogue:" + path] = sha256Hex(bytes.value());
    return okStatus();
}

}  // namespace

std::string toolAuthor() { return std::string("tool:midigenesis@") + MIDIGENESIS_VERSION; }

bool validAuthor(const std::string& a) {
    for (const char* p : {"person:", "agent:"})
        if (a.rfind(p, 0) == 0 && a.size() > std::char_traits<char>::length(p)) return true;
    if (a.rfind("tool:", 0) == 0) {
        const auto at = a.find('@');
        return at != std::string::npos && at > 5 && at + 1 < a.size();
    }
    return false;
}

Result<std::string> fileSha256(const std::string& path) {
    std::error_code ec;
    if (!fs::exists(pathFromUtf8(path), ec)) return std::string();
    auto h = sha256File(path);
    if (!h.ok()) return failR<std::string>("factory.io", "cannot read " + path + ": " + h.error().message);
    return h.value().first;
}


namespace {

// "person:NAME" | "tool:NAME@VERSION" | "agent:SESSION" as an MG-3659 event author.
frec::EventInput authorInput(const std::string& author) {
    frec::EventInput in;
    const auto c = author.find(':');
    in.authorKind = author.substr(0, c);
    const std::string rest = author.substr(c + 1);
    if (in.authorKind == "tool") {
        const auto at = rest.find('@');
        in.author = rest.substr(0, at);
        in.authorVersion = rest.substr(at + 1);
    } else if (in.authorKind == "agent") {
        in.author = "agent";
        in.session = rest;
    } else {
        in.author = rest;
    }
    return in;
}

// The record must exist, check clean and have no open send before the factory writes into the song folder.
Status recordReady(const std::string& songDir) {
    const auto c = frec::checkRecord(songDir);
    if (c.state == "unreadable")
        return Status::fail("factory.record_missing", "the song folder has no readable record.json (midigenesis factory record init)");
    if (!c.problems.empty()) return Status::fail(c.problems.front().code, "the song record does not check clean: " + c.problems.front().detail);
    if (c.state == "uncertain") return Status::fail("factory.record_chain", "a send is open; record its result first");
    return okStatus();
}

// The events of a record that checks clean (MG-3659 events.jsonl), parsed read-only.
std::vector<Json> recordEvents(const std::string& songDir) {
    std::vector<Json> out;
    auto text = readText(pathToUtf8(pathFromUtf8(songDir) / frec::kEventsFile));
    if (!text.ok()) return out;
    std::istringstream in(text.value());
    for (std::string line; std::getline(in, line);) {
        auto j = Json::parse(line);
        if (j.ok()) out.push_back(j.value());
    }
    return out;
}

int newestAttempt(const fs::path& dir) {
    int n = 0;
    for (int a : attempts(dir))
        if (fs::exists(dir / ("attempt-" + std::to_string(a)) / "post.json")) n = a;
    return n;
}

}  // namespace

Result<Json> songState(const std::string& songDir) {
    Json s = Json::object();
    s["state"] = "empty";
    s["attempt"] = Json();
    s["reasons"] = Json::array();
    s["overrides"] = Json::array();
    const int attempt = newestAttempt(pathFromUtf8(songDir));
    if (!attempt) return s;
    s["attempt"] = attempt;
    auto bytes = readFile(pathToUtf8(pathFromUtf8(songDir) / ("attempt-" + std::to_string(attempt)) / "post.json"));
    if (!bytes.ok()) return bytes.error();
    auto post = Json::parse(bytes.value());
    if (!post.ok()) return failR<Json>("factory.record_mismatch", "attempt " + std::to_string(attempt) + " post.json is not JSON");
    std::set<std::string> waived;
    bool delivered = false;
    Json overrides = Json::array();
    for (const auto& e : recordEvents(songDir)) {
        const Json& d = e["data"];
        if (d["attempt"].asInt(-1) != attempt) continue;
        if (e["kind"].asString() == "override") {
            waived.insert(d["rule"].asString());
            Json o = Json::object();
            o["rule"] = d["rule"];
            o["author"] = e["author"];
            o["reason"] = e["reason"];
            o["seq"] = e["seq"];
            overrides.push(o);
        }
        if (e["kind"].asString() == "state" && d["value"].asString() == "delivered") delivered = true;
    }
    Json reasons = Json::array();
    for (const auto& r : post.value()["reasons"].asArray()) {
        const std::string code = r["code"].asString();
        // An exemption never clears a repair without an owner order, nor a riff likeness above kOverrideRiffCap (owner 200).
        const bool capped = code == "factory.likeness.riff" && r["value"].asDouble() > kOverrideRiffCap;
        if (waived.count(code) && code != "factory.repair.no_owner_order" && !capped) continue;
        reasons.push(r);
    }
    s["reasons"] = reasons;
    s["overrides"] = overrides;
    s["state"] = delivered ? "delivered" : reasons.size() ? "held" : "ready";
    return s;
}

Result<Json> checkSong(const std::string& songDir) {
    Json out = Json::object();
    out["schema"] = kCheckSchema;
    const auto c = frec::checkRecord(songDir);
    Json problems = Json::array();
    for (const auto& p : c.problems) {
        Json x = Json::object();
        x["code"] = p.code;
        x["detail"] = p.detail;
        problems.push(x);
    }
    if (c.state == "unreadable" && c.problems.empty()) {
        Json x = Json::object();
        x["code"] = "factory.record_missing";
        x["detail"] = "no readable record.json";
        problems.push(x);
    }
    out["ok"] = problems.size() == 0;
    out["record_state"] = c.state;
    out["events"] = c.events;
    out["problems"] = problems;
    auto st = songState(songDir);
    if (!st.ok()) return st.error();
    out["state"] = st.value()["state"];
    out["attempt"] = st.value()["attempt"];
    out["reasons"] = st.value()["reasons"];
    out["overrides"] = st.value()["overrides"];
    return out;
}

// MG-3912: the seam warnings that the import wrote in the song record's header; only for the imported text itself.
static std::vector<std::string> importedSeamWarnings(const fs::path& song, const std::string& textSha) {
    std::vector<std::string> out;
    auto h = readFile(pathToUtf8(song / frec::kRecordFile));
    if (!h.ok()) return out;
    const auto j = Json::parse(h.value());
    if (!j.ok()) return out;
    const Json& text = j.value()["from_cell"]["text"];
    if (text["sha256"].asString() != textSha || !text["warnings"].isArray()) return out;
    for (const auto& w : text["warnings"].asArray()) out.push_back(w.asString());
    return out;
}

namespace {

constexpr const char* kFilledRowCode = "chart.count.bar_steps";

// MG-4253: one remark for each drum row that was filled with rests; a remark never holds a song.
Json filledRowRemarks(const chart::ChartCheck& check) {
    Json remarks = Json::array();
    for (const auto& row : check.filledRows)
        for (const auto& d : check.findings) {
            if (d.code != kFilledRowCode || d.span.line != row.line) continue;
            Json r = Json::object();
            r["code"] = d.code;
            r["line"] = row.line;
            r["message"] = "line " + std::to_string(row.line) + ": " + d.message;
            r["steps"] = row.steps;
            r["bar"] = row.barSteps == std::round(row.barSteps) ? Json(static_cast<std::int64_t>(row.barSteps)) : Json(row.barSteps);
            remarks.push(r);
            break;
        }
    return remarks;
}

// MG-4188: one remark for each unplayed-control code of the chart check (marks and options with no effect), with its
// lines, count and unit; never a reason, so it never holds a song. Empty when there is none.
Json unplayedRemarks(const chart::ChartCheck& check) {
    Json remarks = Json::array();
    for (const auto& u : check.unplayed) {
        Json r = Json::object();
        r["code"] = u.code;
        Json lines = Json::array();
        for (const int l : u.lines) lines.push(Json(l));
        r["lines"] = lines;
        r["count"] = u.count;
        r["unit"] = u.unit;
        r["message"] = u.message();
        remarks.push(r);
    }
    return remarks;
}

// MG-4188: the index note of a delivered song with such remarks, "" without any.
std::string unplayedNote(const Json& record) {
    std::string parts;
    if (record["remarks"].isArray())
        for (const auto& m : record["remarks"].asArray()) {
            if (!chart::isUnplayedControlCode(m["code"].asString())) continue;
            parts += (parts.empty() ? "" : ", ") + m["code"].asString() + " " + std::to_string(m["count"].asInt()) + " " + m["unit"].asString();
        }
    return parts.empty() ? std::string() : "; marks with no effect: " + parts;
}

// MG-4253: the index note of a delivered song with filled drum rows, "" without any.
std::string filledRowNote(const Json& record) {
    int rows = 0;
    std::string first;
    if (record["remarks"].isArray())
        for (const auto& m : record["remarks"].asArray()) {
            if (m["code"].asString() != kFilledRowCode || rows++ > 0) continue;
            char bar[32];
            std::snprintf(bar, sizeof bar, "%g", m["bar"].asDouble());
            first = "line " + std::to_string(m["line"].asInt()) + ", " + std::to_string(m["steps"].asInt()) + " steps, bar of " + bar;
        }
    if (rows == 0) return {};
    if (rows == 1) return "; 1 drum row filled with rests (" + first + ")";
    return "; " + std::to_string(rows) + " drum rows filled with rests (first: " + first + ")";
}

}  // namespace

Result<ComputedAttempt> computeAttempt(const PostOptions& o, const std::string& replyBytes, int attempt, std::optional<int> parent,
                                        const std::string& number) {
    using R = Result<ComputedAttempt>;
    const auto ruleSet = judge::ruleSetFromName(o.rules);
    if (!ruleSet) return R::fail("factory.usage", "--rules must be judge-400 or judge-strict");
    for (const auto& p : {o.parentChart, o.binding, o.coverage, o.keymap})
        if (auto g = guardPath(p); !g.ok()) return g.error();
    for (const auto& [n, p] : o.pins)
        if (auto g = guardPath(p); !g.ok()) return g.error();
    // Every input is read and hashed before anything is computed (and, in postReply, before anything is written).
    Json inputs = Json::object();
    inputs["reply"] = sha256Hex(replyBytes);
    for (const auto& [n, p] : o.pins) {
        auto h = fileSha256(p);
        if (!h.ok()) return h.error();
        if (h.value().empty()) return R::fail("factory.io", "pinned file not found: " + p);
        inputs["pin:" + n] = h.value();
    }
    std::optional<analysis::sound::Keymap> keymap;  // MG-3678
    Json selection;                                  // MG-3688
    if (o.genreKeymap) {
        if (!o.keymap.empty()) return R::fail("factory.usage", "give --genre-keymap or --keymap, not both");
        auto sel = analysis::genreSelection(chart::dialectName(o.dialect));
        if (!sel.ok()) {
            if (sel.error().code == "genre.no_keymap") return R::fail("factory.genre_no_keymap", sel.error().message);
            return R::fail("factory.genre", sel.error().message);
        }
        auto km = analysis::sound::readKeymap(analysis::selectionKeymapText(sel.value()));
        if (!km.ok()) return R::fail("factory.genre", "genre key map: " + km.error().message);
        inputs["keymap"] = sha256Hex(analysis::selectionKeymapText(sel.value()));
        keymap = std::move(km.value());
        selection = sel.value();
    }
    if (!o.keymap.empty()) {
        auto k = readFile(o.keymap);
        if (!k.ok()) return k.error();
        auto km = analysis::sound::readKeymap(k.value());
        if (!km.ok()) return R::fail("factory.usage", "--keymap: " + km.error().message);
        inputs["keymap"] = sha256Hex(k.value());
        keymap = std::move(km.value());
    }
    std::vector<std::pair<std::string, judge::Fingerprint>> catalogue;
    for (const auto& c : o.catalogues)
        if (auto st = loadCatalogue(c, catalogue, inputs); !st.ok()) return st.error();
    Json binding;
    std::string bindingSha, coverageSha;
    Json coverageDoc;
    if (!o.parentChart.empty()) {
        auto h = fileSha256(o.parentChart);
        if (!h.ok()) return h.error();
        if (h.value().empty()) return R::fail("factory.io", "parent chart not found: " + o.parentChart);
        inputs["parent_chart"] = h.value();
        if (!o.binding.empty()) {
            auto b = readFile(o.binding);
            if (!b.ok()) return b.error();
            auto j = Json::parse(b.value());
            if (!j.ok() || !j.value().isObject()) return R::fail("factory.io", o.binding + " is not a JSON object");
            binding = j.value();
            bindingSha = sha256Hex(b.value());
            inputs["binding"] = bindingSha;
        }
        if (!o.coverage.empty()) {
            auto c = readFile(o.coverage);
            if (!c.ok()) return c.error();
            auto j = Json::parse(c.value());
            if (!j.ok() || !j.value().isObject()) return R::fail("factory.io", o.coverage + " is not a JSON object");
            coverageDoc = j.value();
            coverageSha = sha256Hex(c.value());
            inputs["coverage"] = coverageSha;
        }
    }


    ComputedAttempt result;
    Json files = Json::object(), outputs = Json::object();
    auto put = [&](const std::string& name, const std::string& bytes) -> Status {
        files[name] = sha256Hex(bytes);
        result.files.emplace_back(name, bytes);
        return okStatus();
    };
    if (auto st = put("reply.txt", replyBytes); !st.ok()) return st.error();
    const std::string chartText = chartOfReply(replyBytes);
    if (auto st = put("chart.mgchart", chartText); !st.ok()) return st.error();
    inputs["chart"] = sha256Hex(chartText);

    Json reasons = Json::array();
    Json record = Json::object();
    record["schema"] = kPostSchema;
    record["number"] = number;
    record["dialect"] = chart::dialectName(o.dialect);
    record["attempt"] = attempt;
    record["kind"] = o.kind;
    record["parent"] = parent ? Json(*parent) : Json();
    // MG-3681 (amendment 001 to MG-3657): a reply the runner joined from several turns is never a first pass. The
    // runner's attempt record (mg.factory.attempt/1) sits beside the reply; its `joined` object or turns > 1 marks it.
    bool joinedReply = o.joinedReply.value_or(false);  // MG-3680: a re-proof gives the archived fact (no runner record)
    if (!o.joinedReply) {
        const fs::path beside = pathFromUtf8(o.reply).parent_path();
        if (auto rec = readFile(pathToUtf8(beside / "record.json")); rec.ok()) {
            const auto j = Json::parse(rec.value());
            joinedReply = j.ok() && j.value()["schema"].asString() == "mg.factory.attempt/1" &&
                          ai::factory::severalReplies(ai::factory::withAcceptedJoin(beside, j.value()));  // MG-1373: also of a record that never ended
        }
    }
    record["first_pass"] = o.kind == "first" && !joinedReply;
    if (joinedReply) record["joined_reply"] = true;
    record["credit"] = "none";
    if (!o.ownerOrder.empty()) record["owner_order"] = o.ownerOrder;
    record["title"] = "";
    record["built"] = false;
    const auto& profile = judge::profileFor(o.dialect);
    record["rule_set"] = judge::ruleSetName(*ruleSet);
    record["judge_constants_sha256"] = judge::judgeConstantsSha256(profile, *ruleSet);
    record["built_with_errors"] = 0;

    std::string midiSha;
    Json filledRows = Json::array();  // MG-4253: remarks
    Json unplayed = Json::array();    // MG-4188: remarks after those
    std::string keymapUnused;  // MG-4847: why the key map judges nothing here
    Json soundAbs;  // MG-3678: the absolute sound check of the built MIDI (null when not built or no key map)
    if (!hasChartStatement(chartText)) {
        reasons.push(reason("factory.reply.no_chart", "the reply holds no chart (no SONG or PAT line)"));
    } else {
        // MG-4253: in a joined reply a drum row that stops inside a bar may be text lost at the join, so it is not filled.
        const bool wholeDrumRows = o.wholeDrumRows || joinedReply;
        chart::CheckOptions checkOptions;
        checkOptions.wholeDrumRows = wholeDrumRows;
        checkOptions.marks = o.checkMarks;  // MG-4187
        checkOptions.hits = o.checkHits;    // MG-4221
        const auto check = chart::checkChart(chartText, o.dialect, checkOptions);
        filledRows = filledRowRemarks(check);
        // a refused chart gets no entries (reader V 4188-7), nor a check that reads no marks: a song filed under /3 to /9 is
        // re-proved by its own rules as it was filed (reader V 4188-3)
        if (o.checkMarks && check.accepted) unplayed = unplayedRemarks(check);
        Json c = Json::object();
        c["accepted"] = check.accepted;
        c["errors"] = check.errors;
        c["warnings"] = check.warnings;
        c["first_error"] = chart::firstErrorText(check);
        c["rules"] = check.rules();
        record["check"] = c;
        judge::ChartFindings findings;
        for (const auto& d : check.findings) {
            const bool error = d.severity == chart::Severity::Error;
            if (!error && d.severity != chart::Severity::Warning) continue;
            (error ? findings.errors : findings.warnings).push_back(d.code + ": " + d.text());
            (error ? findings.errorLines : findings.warningLines).push_back(d.songLevel ? 0 : d.span.line);  // MG-4577
        }
        // judge-400 builds a chart with 1-4 unreadable lines, as the 400 were delivered (MG-3670 FR-004).
        const bool tolerated = *ruleSet == judge::RuleSet::Judge400 && !findings.errors.empty() && findings.errors.size() <= 4;
        if (!check.accepted && !tolerated) {
            std::string msg = chart::firstErrorText(check);
            for (const auto& d : check.findings)
                if (d.severity == chart::Severity::Error) {
                    msg += ": " + d.message;
                    break;
                }
            reasons.push(reason("factory.check.error", msg));
        } else {
            chart::ExpandOptions eo;
            eo.credit = o.credit.empty() ? "MG Chart" : o.credit;
            eo.wholeDrumRows = wholeDrumRows;
            eo.hitsLine = check.hits;
            auto built = chart::compileChart(chartText, o.dialect, eo);
            if (!built.ok()) {
                reasons.push(reason("factory.build.failed", built.error().code + ": " + built.error().message));
            } else if (built.value().smf.empty()) {
                reasons.push(reason("factory.build.nothing_written", "the chart makes no sounding notes"));
            } else {
                const auto& out = built.value();
                const std::string smf(out.smf.begin(), out.smf.end());
                if (auto st = put("song.mid", smf); !st.ok()) return st.error();
                midiSha = sha256Hex(smf);
                outputs["midi"] = midiSha;
                record["built"] = true;
                record["title"] = out.doc.title;
                record["tempo"] = out.doc.tempo;
                record["timing_rules"] = out.song.timingRules;
                if (const auto asked = askedTempo(o))  // MG-4204: a remark, never a reason
                    if (const Json remark = feltTempoRemark(*asked, out.song); remark.isObject()) {
                        Json remarks = Json::array();
                        remarks.push(remark);
                        record["remarks"] = remarks;
                    }
                if (tolerated) record["built_with_errors"] = static_cast<std::int64_t>(findings.errors.size());
                const auto view = judge::songViewFromChart(out.song, out.doc);
                const auto jd = judge::judgeSong(view, profile, *ruleSet, findings);
                Json jj = judge::judgementJson(jd, o.judgePlaces);
                jj["midi_sha256"] = midiSha;
                record["judge"] = jj;
                for (const auto* g : jd.holds()) {
                    Json r = reason(g->code, g->message);
                    if (o.judgePlaces) r["where"] = g->place.where;  // MG-4577
                    reasons.push(r);
                }
                if (keymap) {  // MG-3678: each note's own key state under the render setup's kit (no parent: absolute)
                    auto ev = midi::noteEvents(out.smf);
                    if (ev.ok()) {
                        soundAbs = analysis::sound::absoluteSound(*keymap, ev.value());
                        keymapUnused = analysis::sound::keymapUnused(*keymap, ev.value());
                    }
                }
                // MG-3671: unisons (written grid against the delivered build), answers, bend reset on the delivered bytes.
                Json extras = Json::object();
                extras["midi_sha256"] = midiSha;
                {
                    chart::ExpandOptions go = eo;
                    go.writtenGrid = true;
                    auto gridBuilt = chart::compileChart(chartText, o.dialect, go);
                    if (gridBuilt.ok()) extras["unisons"] = judge::unisonsJson(judge::unisonsOf(out.song, gridBuilt.value().song));
                }
                extras["answers"] = judge::answersJson(judge::answersOf(out.doc));
                auto bend = judge::bendResetOf(out.smf);
                if (bend.ok()) {
                    extras["bend_reset"] = judge::bendJson(bend.value());
                    if (bend.value().holds())
                        reasons.push(reason("factory.bend_reset", std::to_string(bend.value().lateReset) + " late bend resets and " +
                                                                      std::to_string(bend.value().leftBent) + " notes left bent"));
                } else {
                    reasons.push(reason(bend.error().code, bend.error().message));
                }
                record["extras"] = extras;
                const auto fp = judge::fingerprintOf(view, profile);
                Json fj = judge::fingerprintJson(fp);
                fj["number"] = number;
                fj["midi_sha256"] = midiSha;
                if (auto st = put("fingerprint.json", fj.dump(1) + "\n"); !st.ok()) return st.error();
                outputs["fingerprint"] = files["fingerprint.json"];
                const auto matches = judge::compareCatalogue(fp, catalogue, number);
                Json lk = Json::object();
                lk["compared"] = static_cast<std::int64_t>(catalogue.size());
                lk["midi_sha256"] = midiSha;
                Json ms = Json::array();
                for (const auto& m : matches) {
                    Json x = Json::object();
                    x["kind"] = m.kind;
                    x["number"] = m.number;
                    x["value"] = m.value;
                    ms.push(x);
                }
                lk["matches"] = ms;
                lk["verdict"] = matches.empty() ? "pass" : "hold";
                record["likeness"] = lk;
                for (const char* kind : {"riff", "hook"}) {
                    const judge::LikenessMatch* best = nullptr;
                    for (const auto& m : matches)
                        if (m.kind == kind && (!best || m.value > best->value)) best = &m;
                    if (best) {
                        char buf[96];
                        std::snprintf(buf, sizeof buf, "%g", best->value);
                        Json r = reason(std::string("factory.likeness.") + kind, std::string(kind) + " too close to " + best->number + " (" + buf + ")");
                        r["value"] = best->value;
                        r["match"] = best->number;
                        reasons.push(r);
                    }
                }
            }
        }
    }

    // Accept and coverage: read, never run (accept.py and coverage.py stay the independent tools, FR-013).
    Json acc = Json::object(), cov = Json::object();
    if (o.parentChart.empty()) {
        acc["state"] = "not_applicable";
        cov["state"] = "not_applicable";
    } else {
        if (o.binding.empty()) {
            acc["state"] = "missing";
            reasons.push(reason("factory.accept.missing", "a song made from a parent needs its mg.binding/1 record (accept.py --out)"));
        } else {
            acc["binding_sha256"] = bindingSha;
            // MG-3652: the same check as `factory binding-check`; a credited label must sit on a strict pass.
            BindingCheckOptions bo;
            bo.chartSha256 = inputs["chart"].asString();
            bo.midiSha256 = midiSha;
            bo.coverageSha256 = coverageSha;
            const BindingCheck bc = checkBinding(binding, bo);
            acc["verdict"] = bc.outcome;
            acc["credit_label"] = bc.label;
            if (bc.bound && !strictOutcomeText(bc.outcome)) {
                acc["state"] = "not_strict";
                reasons.push(reason("factory.accept.not_strict", "the acceptance verdict is " + (bc.outcome.empty() ? std::string("missing") : bc.outcome)));
            } else if (!bc.bound && bc.code == "binding.not_strict") {
                acc["state"] = "not_strict";
                reasons.push(reason("factory.accept.not_strict", bc.message));
            } else if (!bc.bound) {
                acc["state"] = "mismatch";
                acc["binding_code"] = bc.code;
                reasons.push(reason("factory.accept.mismatch", bc.code + ": " + bc.message));
            } else {
                acc["state"] = "strict_pass";
            }
        }
        if (o.coverage.empty()) {
            cov["state"] = "missing";
        } else {
            cov["state"] = "recorded";
            cov["receipt_sha256"] = coverageSha;
            cov["summary"] = coverageDoc["summary"].isString() ? coverageDoc["summary"] : Json(coverageDoc["summary"].dump());
        }
    }
    record["accept"] = acc;
    record["coverage"] = cov;
    // MG-3678: sound with the key map's hash; pending (never pass) without a key map, a built MIDI or with unknown notes.
    Json sound = Json::object();
    sound["keymap_sha256"] = keymap ? Json(keymap->sha256) : Json();
    if (keymap && o.laneRulesMark) sound["lane_rules"] = analysis::sound::kLaneRules;  // MG-4847
    if (!keymap || soundAbs.isNull()) {
        sound["status"] = "pending";
        sound["reason"] = !keymap ? "no keymap" : "no MIDI built";
    } else {
        Json check = Json::object();
        check["keymap_sha256"] = keymap->sha256;
        check["absolute"] = soundAbs;
        if (!keymapUnused.empty()) {
            check["keymap_unused"] = keymapUnused;
            sound["reason"] = keymapUnused;
        }
        sound["status"] = analysis::sound::soundStatus(check);
        sound["silent"] = soundAbs["silent"];
        sound["unknown"] = soundAbs["unknown"];
        sound["lanes"] = soundAbs["lanes"];
        sound["first"] = soundAbs["first"];
    }
    record["sound"] = sound;
    if (selection.isObject()) record["selection"] = selection;  // MG-3688: the versions this attempt was judged with
    if (sound["status"].asString() == "fail")
        reasons.push(reason("factory.sound_silent", std::to_string(sound["silent"].asInt()) + " notes the kit does not sound (decision 140, key map " +
                                                        keymap->sha256.substr(0, 12) + ")"));
    else if (sound["status"].asString() == "pending" && o.requireSound)
        reasons.push(reason("factory.sound_pending", "sound is pending: " + (sound.contains("reason") ? sound["reason"].asString()
                                                                                                       : std::to_string(sound["unknown"].asInt()) + " notes on keys the map has not probed")));
    if ((o.kind == "repair" || o.kind == "hand") && o.ownerOrder.empty())
        reasons.push(reason("factory.repair.no_owner_order", "an edit to model text needs a logged owner order (--owner-order); it cannot be delivered"));
    if (filledRows.size() > 0) {  // MG-4253: after the remarks that are there already
        Json remarks = record.contains("remarks") ? record["remarks"] : Json::array();
        for (const auto& m : filledRows.asArray()) remarks.push(m);
        record["remarks"] = remarks;
    }
    if (unplayed.size() > 0) {  // MG-4188: after MG-4253's; adds no reason
        Json remarks = record.contains("remarks") ? record["remarks"] : Json::array();
        for (const auto& m : unplayed.asArray()) remarks.push(m);
        record["remarks"] = remarks;
    }
    record["inputs"] = inputs;
    record["outputs"] = outputs;
    record["files"] = files;
    record["reasons"] = reasons;
    record["state"] = reasons.size() ? "held" : "ready";
    result.files.emplace_back("post.json", record.dump(1) + "\n");
    result.record = record;
    result.midiSha = midiSha;
    return result;
}

Result<PostResult> postReply(const PostOptions& o) {
    using R = Result<PostResult>;
    static const std::set<std::string> kinds = {"first", "join", "repair", "hand", "rebuild"};
    if (!kinds.count(o.kind)) return R::fail("factory.usage", "--kind must be first, join, repair, hand or rebuild");
    if (!judge::ruleSetFromName(o.rules)) return R::fail("factory.usage", "--rules must be judge-400 or judge-strict");
    const std::string author = o.author.empty() ? toolAuthor() : o.author;
    if (!validAuthor(author)) return R::fail("factory.usage", "--author must be person:NAME, tool:NAME@VERSION or agent:SESSION");
    if (o.kind != "first" && o.reason.empty()) return R::fail("factory.usage", "a " + o.kind + " attempt needs --reason");
    if (!o.binding.empty() && o.parentChart.empty()) return R::fail("factory.usage", "--binding belongs to a song with --parent");
    if (!o.coverage.empty() && o.parentChart.empty()) return R::fail("factory.usage", "--coverage belongs to a song with --parent");
    for (const auto& p : {o.reply, o.songDir, o.parentChart, o.binding, o.coverage, o.keymap})
        if (auto g = guardPath(p); !g.ok()) return g.error();
    for (const auto& [n, p] : o.pins) {
        if (n.empty()) return R::fail("factory.usage", "--pin needs NAME=FILE");
        if (auto g = guardPath(p); !g.ok()) return g.error();
    }

    // Every input is read and hashed before anything is written.
    auto reply = readFile(o.reply, 16u * 1024u * 1024u);
    if (!reply.ok()) return reply.error();
    // MG-3912: the runner's reply.txt of a joined song is only its last part; the song is joined.txt.
    std::vector<std::string> seamWarnings;
    const fs::path beside = pathFromUtf8(o.reply).parent_path();
    if (auto rec = readFile(pathToUtf8(beside / "record.json")); rec.ok()) {
        const auto j = Json::parse(rec.value());
        const bool ofAttempt = j.ok() && j.value()["schema"].asString() == "mg.factory.attempt/1" &&
                               (pathFromUtf8(o.reply).filename() == "reply.txt" || sha256Hex(reply.value()) == j.value()["reply_sha256"].asString());
        const Json a = ofAttempt ? ai::factory::withAcceptedJoin(beside, j.value()) : Json();
        const std::string cls = a["class"].asString(), unfinished = ofAttempt ? ai::factory::unfinishedAnswer(a) : std::string();
        // MG-4119: only a finished answer is built; a held song of class ok gets its own code from songText below
        if (!unfinished.empty() && cls != "ok" && cls != "safety_retried")
            return Error{"factory.reply_incomplete", "the attempt has " + unfinished + "; its reply.txt is not a finished song; nothing was written" + ai::factory::storedAnswerHint(beside)};
        if (!unfinished.empty() && cls == "safety_retried")
            return Error{"factory.safety_retry_unaccepted", "this answer came from Claude Code's own second try after Claude's safety check "
                                                            "stopped the first; accept it with factory accept-retry first; nothing was written"};
        if (ofAttempt && a["joined"].isObject()) {  // MG-1373: also a joined reply that a recovery kept
            auto whole = ai::factory::songText(beside, j.value());
            if (!whole.ok()) return whole.error();
            reply = whole.value().text;
            seamWarnings = whole.value().warnings;
        }
    }
    // MG-3689: the edit trace (MG-3649) of this chart, checked before anything is written.
    std::string traceSha;
    if (!o.trace.empty()) {
        if (auto g = guardPath(o.trace); !g.ok()) return g.error();
        auto tb = readFile(o.trace, 16u * 1024u * 1024u);
        if (!tb.ok()) return tb.error();
        auto tj = Json::parse(tb.value());
        bool ok = tj.ok() && (tj.value().isObject() || (tj.value().isArray() && tj.value().size() > 0));
        if (ok && tj.value().isObject()) ok = tj.value()["schema"].asString() == chart::kEditTraceSchema;
        if (ok && tj.value().isArray())
            for (const auto& t : tj.value().asArray()) ok = ok && t["schema"].asString() == chart::kEditTraceSchema;
        if (!ok) return R::fail("factory.post_trace", o.trace + " is not an mg.edit.trace/1 trace (or a list of them)");
        traceSha = sha256Hex(tb.value());
    }

    const fs::path dir = pathFromUtf8(o.songDir);
    std::error_code ec;
    if (!fs::is_directory(dir, ec)) return R::fail("factory.record_missing", "the song folder " + o.songDir + " does not exist (midigenesis factory record init)");
    const std::string number = o.number.empty() ? pathToUtf8(dir.filename().empty() ? dir.parent_path().filename() : dir.filename()) : o.number;

    if (auto st = recordReady(o.songDir); !st.ok()) return st.error();
    bool v2 = false;  // MG-3689: version 2 records carry the trace state on the chart event
    if (auto hb = readFile(pathToUtf8(dir / frec::kRecordFile)); hb.ok())
        if (auto hj = Json::parse(hb.value()); hj.ok()) v2 = hj.value()["schema"].asString() == frec::kSongSchemaV2;
    const auto have = attempts(dir);
    const int attempt = have.empty() ? 1 : have.back() + 1;
    std::optional<int> parent;
    if (attempt == 1 && o.kind != "first") return R::fail("factory.usage", "the first attempt of a song has --kind first");
    if (attempt > 1) {
        if (o.kind == "first") return R::fail("factory.usage", "attempt 1 exists: a later attempt names its kind (join, repair, hand, rebuild)");
        parent = o.parentAttempt.value_or(have.back());
        if (std::find(have.begin(), have.end(), *parent) == have.end())
            return R::fail("factory.usage", "parent attempt " + std::to_string(*parent) + " does not exist");
    }
    PostOptions made = o;
    if (o.kind == "first" && !o.joinedReply && frec::importedSeveralReplies(o.songDir)) made.joinedReply = true;  // MG-3912
    // MG-4253: also a later attempt of such a song, and a text that was joined by hand, may have lost text in a drum row.
    if (o.kind == "join" || frec::songReplies(o.songDir) == frec::SongReplies::Several) made.wholeDrumRows = true;
    if (seamWarnings.empty()) seamWarnings = importedSeamWarnings(dir, sha256Hex(reply.value()));
    auto computed = computeAttempt(made, reply.value(), attempt, parent, number);
    if (!computed.ok()) return computed.error();
    const Json& record = computed.value().record;
    const Json& inputs = record["inputs"];
    const Json& reasons = record["reasons"];
    const Json& sound = record["sound"];
    const std::string& midiSha = computed.value().midiSha;
    const fs::path adir = dir / ("attempt-" + std::to_string(attempt));
    if (!fs::create_directory(adir, ec)) return R::fail("factory.attempt_exists", pathToUtf8(adir) + " exists or cannot be created");
    const std::string arel = "attempt-" + std::to_string(attempt) + "/";
    Json files = Json::object();
    std::vector<std::pair<std::string, std::string>> written;  // relative path, sha256
    for (const auto& [name, bytes] : computed.value().files) {
        if (auto st = writeNew(adir / name, bytes); !st.ok()) return st.error();
        const std::string h = sha256Hex(bytes);
        files[name] = h;
        written.emplace_back(arel + name, h);
    }

    // MG-3659 record events: the attempt's chart (as a step, or as the join, repair, hand edit or rebuild it is), its MIDI,
    // its scores, and a held state with the reasons.
    const std::map<std::string, std::string> firstKind = {{"first", "step"}, {"join", "join"}, {"repair", "repair"}, {"hand", "hand_edit"}, {"rebuild", "rebuild"}};
    bool withTrace = true;  // the first event below is the chart's
    auto event = [&](const std::string& kind, const std::string& step, const std::vector<std::string>& names, const std::string& in,
                     const std::string& out, const std::string& why) -> Status {
        frec::EventInput ev = authorInput(author);
        ev.kind = kind;
        ev.reason = why;
        for (const auto& n : names) ev.files.push_back(arel + n);
        Json d = Json::object();
        d["attempt"] = attempt;
        d["attempt_kind"] = o.kind;
        if (parent) d["parent_attempt"] = *parent;
        if (!o.ownerOrder.empty()) d["owner_order"] = o.ownerOrder;
        if (step == "scores") d["sound"] = sound;  // MG-3678
        if (step == "scores" && record["remarks"].isArray()) {  // MG-4253: factory notes and the studio read them here
            Json texts = Json::array();
            for (const auto& m : record["remarks"].asArray())
                if (m["code"].asString() == kFilledRowCode) texts.push(m["code"].asString() + ": " + m["message"].asString());
                else if (chart::isUnplayedControlCode(m["code"].asString()))  // MG-4188
                    texts.push(m["code"].asString() + ": " + m["message"].asString());
            if (texts.size() > 0) d["remarks"] = texts;
        }
        if (!step.empty()) {
            d["name"] = step;
            d["input_sha256"] = in;
            d["output_sha256"] = out;
        }
        if (v2 && withTrace) {  // MG-3689 FR-007
            Json t = Json::object();
            t["state"] = !traceSha.empty() ? "recorded" : (o.kind == "first" ? "none" : "pending");
            if (!traceSha.empty()) t["sha256"] = traceSha;
            d["trace"] = t;
            withTrace = false;
        }
        ev.data = d;
        auto r = frec::appendEvent(o.songDir, ev);
        if (!r.ok()) return r.error();
        return okStatus();
    };
    const std::string why = o.reason.empty() ? "post-step of the first reply" : o.reason;
    const std::string k0 = firstKind.at(o.kind);
    if (auto st = event(k0, k0 == "step" ? "chart" : "", {"reply.txt", "chart.mgchart"}, inputs["reply"].asString(), inputs["chart"].asString(), why); !st.ok())
        return st.error();
    std::vector<std::string> rest;
    for (const auto& [rel, h] : written) {
        const std::string n = rel.substr(arel.size());
        if (n != "reply.txt" && n != "chart.mgchart" && n != "song.mid") rest.push_back(n);
    }
    std::string scoredFrom = inputs["chart"].asString();
    if (!midiSha.empty()) {
        if (auto st = event("step", "midi", {"song.mid"}, inputs["chart"].asString(), midiSha, "the product chart builder (midi-export bytes)"); !st.ok())
            return st.error();
        scoredFrom = midiSha;
    }
    if (auto st = event("step", "scores", rest, scoredFrom, files["post.json"].asString(), "factory judge, likeness and checks"); !st.ok())
        return st.error();
    // MG-3686: the attempt's forward provenance record, beside post.json (never inside it, so re-proofs stay
    // byte-identical), written before the post-step returns and so before any morph can use the attempt.
    {
        namespace pv = mg::orch::provenance;
        pv::ForwardInput fi;
        fi.replyPath = o.reply;
        fi.replySha = inputs["reply"].asString();
        fi.chartSha = inputs["chart"].asString();
        fi.midiSha = midiSha;
        fi.credit = o.credit;
        fi.kind = o.kind;
        fi.parentChartSha = inputs["parent_chart"].asString();
        if (parent) {
            std::string parentSeal = pv::kUnknown;
            if (auto b = readFile(pathToUtf8(dir / ("attempt-" + std::to_string(*parent)) / "provenance.json")); b.ok()) {
                auto j = Json::parse(b.value());
                if (j.ok() && j.value().isObject() && pv::seal(j.value()) == j.value()["sha256"].asString())
                    parentSeal = j.value()["sha256"].asString();
            }
            fi.parentRecordSha = parentSeal;
        }
        const Json prov = pv::buildForward(fi);
        const std::string bytes = prov.dump(1) + "\n";
        if (auto st = writeNew(adir / "provenance.json", bytes); !st.ok()) return st.error();
        if (auto st = event("step", "provenance", {"provenance.json"}, midiSha.empty() ? inputs["chart"].asString() : midiSha,
                            sha256Hex(bytes), "the attempt's provenance record (MG-3686)");
            !st.ok())
            return st.error();
    }
    if (reasons.size()) {
        frec::EventInput ev = authorInput(author);
        ev.kind = "state";
        ev.reason = "held by the post-step";
        Json d = Json::object();
        d["value"] = "held";
        Json codes = Json::array();
        for (const auto& x : reasons.asArray()) codes.push(x["code"]);
        d["reasons"] = codes;
        d["attempt"] = attempt;
        ev.data = d;
        auto r = frec::appendEvent(o.songDir, ev);
        if (!r.ok()) return r.error();
    }
    PostResult r;
    r.warnings = seamWarnings;
    r.attempt = attempt;
    r.ready = reasons.size() == 0;
    r.record = record;
    return r;
}

}  // namespace mg::orch::factory

// ---------------- MG-3658 delivery ----------------
namespace mg::orch::factory {

namespace {

// Splits one CSV line (RFC 4180 quotes) into cells.
std::vector<std::string> csvCells(const std::string& line) {
    std::vector<std::string> out;
    std::string cur;
    bool q = false;
    for (std::size_t i = 0; i < line.size(); ++i) {
        const char c = line[i];
        if (q) {
            if (c == '"' && i + 1 < line.size() && line[i + 1] == '"') { cur += '"'; ++i; }
            else if (c == '"') q = false;
            else cur += c;
        } else if (c == '"') q = true;
        else if (c == ',') { out.push_back(cur); cur.clear(); }
        else cur += c;
    }
    out.push_back(cur);
    return out;
}
// True when a data row of this CSV text has exactly `value` in column `column`. Quoted cells may hold line ends.
bool csvHasCell(const std::string& text, std::size_t column, const std::string& value) {
    std::string cur;
    std::size_t at = 0;
    bool q = false, header = true, found = false;
    const auto cellEnds = [&] {
        found = found || (!header && at == column && cur == value);
        cur.clear();
        ++at;
    };
    for (std::size_t i = 0; i < text.size() && !found; ++i) {
        const char c = text[i];
        if (q) {
            if (c != '"') cur += c;
            else if (i + 1 < text.size() && text[i + 1] == '"') cur += text[++i];
            else q = false;
        } else if (c == '"') q = true;
        else if (c == ',') cellEnds();
        else if (c == '\n' || c == '\r') {
            cellEnds();
            at = 0;
            header = false;  // the empty line between \r and \n is one empty cell and never a path
        } else cur += c;
    }
    cellEnds();
    return found;
}
std::string csvCell(const std::string& v) {
    if (v.find_first_of(",\"\r\n") == std::string::npos) return v;
    std::string o = "\"";
    for (char c : v) o += c == '"' ? std::string("\"\"") : std::string(1, c);
    return o + "\"";
}
std::string lower(std::string s) {
    for (auto& ch : s) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return s;
}
std::string numberText(double v) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "%g", v);
    return buf;
}

}  // namespace

std::string cleanName(const std::string& text, std::size_t limit) {
    std::string s;
    for (unsigned char c : text) s += (c < 0x20 || std::string("<>:\"/\\|?*").find(static_cast<char>(c)) != std::string::npos) ? ' ' : static_cast<char>(c);
    std::string w;
    bool space = false;
    for (char c : s) {
        const bool ws = c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v';
        if (ws) { space = true; continue; }
        if (space && !w.empty()) w += ' ';
        space = false;
        w += c;
    }
    auto trim = [](std::string x) {
        const auto a = x.find_first_not_of(" .");
        if (a == std::string::npos) return std::string();
        const auto b = x.find_last_not_of(" .");
        return x.substr(a, b - a + 1);
    };
    w = trim(w);
    if (w.size() > limit) w = w.substr(0, limit);
    return trim(w);
}

namespace {

// MG-4777: the index and the print store belong to every delivery of a run. Each is read, checked and saved under its own
// lock, one at a time, so two deliveries never save over each other. `write` false: only the checks.
Result<bool> withStoreLock(const std::string& file, const std::function<Result<bool>()>& step) {
    platform::NamedProcessLock lock(recordLockName(pathFromUtf8(file)));
    if (!waitForLock(lock, std::chrono::seconds(10)))
        return failR<bool>("factory.busy", lock.createFailed() ? "the lock for " + file + " could not be made on this computer; nothing was written to it"
                                                              : "another delivery is using " + file + "; deliver the song again");
    return step();
}

// Adds the print of `number`; true when it was missing. A different print there: factory.prints.duplicate.
Result<bool> addPrint(const std::string& file, const std::string& number, const Json& mine, bool write) {
    return withStoreLock(file, [&]() -> Result<bool> {
        Json prints = Json::object();
        std::error_code ec;
        const bool there = fs::exists(pathFromUtf8(file), ec);
        if (ec) return failR<bool>("factory.catalogue.bad", "cannot look at the print store " + file + ": " + ec.message());  // never taken as empty
        if (there) {
            auto bytes = readFile(file);
            if (!bytes.ok()) return bytes.error();
            auto j = Json::parse(bytes.value());
            if (!j.ok() || !j.value().isObject()) return failR<bool>("factory.catalogue.bad", file + " is not a JSON object of prints");
            prints = j.value();
        }
        if (prints.contains(number)) {
            auto theirs = judge::fingerprintFromJson(prints[number]);
            if (!theirs.ok() || judge::fingerprintJson(theirs.value()).dump() != mine.dump())
                return failR<bool>("factory.prints.duplicate", "the print store holds a different print under " + number);
            return false;
        }
        if (!write) return true;
        prints[number] = mine;
        if (auto st = platform::saveAtomic(pathFromUtf8(file), prints.dump(1) + "\n"); !st.ok() && st.error().code != "io.folder_flush")
            return failR<bool>("factory.io", "cannot write the print store: " + st.error().message);
        return true;
    });
}

// Adds one row for `indexPath` with the cells of the index's own columns; true when it was missing.
Result<bool> addIndexRow(const std::string& file, const std::string& indexPath, const std::map<std::string, std::string>& cells, bool write) {
    return withStoreLock(file, [&]() -> Result<bool> {
        auto bytes = readFile(file);
        if (!bytes.ok()) return failR<bool>("factory.index.bad", "cannot read the index " + file);
        const std::string& old = bytes.value();
        std::string text = old;
        if (text.rfind("\xEF\xBB\xBF", 0) == 0) text = text.substr(3);
        const std::string nl = old.substr(0, 3000).find("\r\n") != std::string::npos ? "\r\n" : "\n";
        const std::vector<std::string> head = csvCells(text.substr(0, text.find_first_of("\r\n")));
        const auto pathColumn = std::find(head.begin(), head.end(), "path");
        if (text.empty() || pathColumn == head.end())
            return failR<bool>("factory.index.bad", file + " has no header with a path column");
        if (csvHasCell(text, static_cast<std::size_t>(pathColumn - head.begin()), indexPath)) return false;
        if (!write) return true;
        std::string row;
        for (std::size_t i = 0; i < head.size(); ++i) {
            auto it = cells.find(head[i]);
            row += (i ? "," : "") + csvCell(it == cells.end() ? "" : it->second);
        }
        const std::string add = (old.empty() || old.back() == '\n' ? "" : nl) + row + nl;
        if (auto st = platform::saveAtomic(pathFromUtf8(file), old + add); !st.ok() && st.error().code != "io.folder_flush")
            return failR<bool>("factory.io", "cannot append to the index: " + st.error().message);
        return true;
    });
}

// N when `midi` is "... - version N.mid" (N from 2) and no delivery record of the folder names it: a delivery stopped before its
// record. Else 0. A record that can't be read counts as naming it, so nothing is written on a guess.
int unfinishedVersion(const fs::path& folder, const fs::path& midi) {
    const std::string name = pathToUtf8(midi.filename()), mark = " - version ";
    const auto at = name.rfind(mark);
    if (at == std::string::npos || name.size() < at + mark.size() + 5) return 0;
    const std::string number = name.substr(at + mark.size(), name.size() - at - mark.size() - 4);
    if (number.empty() || number.size() > 6 || number.find_first_not_of("0123456789") != std::string::npos) return 0;
    std::error_code ec;
    for (const auto& f : fs::directory_iterator(folder, ec)) {
        if (pathToUtf8(f.path().filename()).rfind("delivery", 0) != 0 || f.path().extension() != ".json") continue;
        auto bytes = readFile(pathToUtf8(f.path()));
        if (!bytes.ok()) return 0;
        auto j = Json::parse(bytes.value());
        if (!j.ok() || j.value()["files"].contains(name)) return 0;
    }
    const int n = std::stoi(number);
    return !ec && n >= 2 ? n : 0;
}

}  // namespace

Result<DeliverResult> deliverSong(const DeliverOptions& o) {
    using R = Result<DeliverResult>;
    for (const auto& p : {o.songDir, o.album, o.index, o.indexRoot, o.prints, o.prompt, o.run})
        if (auto g = guardPath(p); !g.ok()) return g.error();
    if (o.songDir.empty() || o.album.empty()) return R::fail("factory.usage", "factory deliver needs SONGDIR and --album DIR");
    if (o.run.empty()) return R::fail("factory.usage", "factory deliver needs --run DIR (the arm's run folder)");
    // Owner decision 208: delivery writes inside the arm's run folder only, never into the MidiGenesis-out repository
    // (pushing to it stays outside the app, decision 202).
    {
        std::error_code rec_;
        const fs::path run = fs::weakly_canonical(fs::absolute(pathFromUtf8(o.run), rec_), rec_);
        for (const auto& p : {o.songDir, o.album, o.index, o.prints}) {
            if (p.empty()) continue;
            const fs::path q = fs::weakly_canonical(fs::absolute(pathFromUtf8(p), rec_), rec_);
            for (const auto& part : q)
                if (lower(pathToUtf8(part)) == "midigenesis-out")
                    return R::fail("factory.deliver.out_repo", "delivery never writes into MidiGenesis-out: " + p);
            const auto rel = q.lexically_relative(run);
            if (rel.empty() || *rel.begin() == "..")
                return R::fail("factory.deliver.outside_run", p + " is outside the run folder " + o.run);
        }
        for (const auto& part : run)
            if (lower(pathToUtf8(part)) == "midigenesis-out")
                return R::fail("factory.deliver.out_repo", "the run folder may not be inside MidiGenesis-out: " + o.run);
    }
    const std::string author = o.author.empty() ? toolAuthor() : o.author;
    if (!validAuthor(author)) return R::fail("factory.usage", "--author must be person:NAME, tool:NAME@VERSION or agent:SESSION");
    auto check = checkSong(o.songDir);
    if (!check.ok()) return check.error();
    const Json& c = check.value();
    if (!c["ok"].asBool()) {
        const auto& p = c["problems"].asArray().front();
        return R::fail(p["code"].asString(), "the song record does not check clean: " + p["detail"].asString());
    }
    const std::string state = c["state"].asString();
    if (state == "held" || state == "empty") {
        std::string why;
        for (const auto& r : c["reasons"].asArray()) why += (why.empty() ? "" : ", ") + r["code"].asString();
        return R::fail("factory.deliver.held", state == "empty" ? "the song has no attempt" : "the song is held: " + why);
    }
    const int attempt = static_cast<int>(c["attempt"].asInt());
    const fs::path sdir = pathFromUtf8(o.songDir);
    const fs::path adir = sdir / ("attempt-" + std::to_string(attempt));
    auto postBytes = readFile(pathToUtf8(adir / "post.json"));
    if (!postBytes.ok()) return postBytes.error();
    auto post = Json::parse(postBytes.value());
    if (!post.ok()) return R::fail("factory.record_mismatch", "post.json is not JSON");
    const Json& rec = post.value();
    const std::string number = rec["number"].asString();
    const auto dialect = chart::dialectFromName(rec["dialect"].asString());
    if (!dialect) return R::fail("factory.record_mismatch", "post.json names no dialect");
    const std::string title = cleanName(rec["title"].asString(), 40);
    const std::string idea = cleanName(o.idea.empty() ? rec["dialect"].asString() : o.idea, 34);
    const long long bpm = std::llround(rec["tempo"].asDouble(120));
    const std::string name = number + " " + title + " - " + std::to_string(bpm) + " bpm, " + idea;
    const std::size_t tracks = chart::dialectInfo(*dialect).lanes.size();

    // The files of this delivery, before anything is written.
    std::vector<std::pair<std::string, std::string>> want;  // base name, bytes
    auto add = [&](const std::string& n, const fs::path& from) -> Status {
        auto b = readFile(pathToUtf8(from));
        if (!b.ok()) return b.error();
        want.emplace_back(n, b.value());
        return okStatus();
    };
    std::error_code ec;
    auto midi = readFile(pathToUtf8(adir / "song.mid"));
    if (!midi.ok()) return midi.error();
    auto chartText = readFile(pathToUtf8(adir / "chart.mgchart"));
    if (!chartText.ok()) return chartText.error();
    auto reply = readFile(pathToUtf8(adir / "reply.txt"));
    if (!reply.ok()) return reply.error();

    // Album folder: ours (delivery.json of this number), foreign, or new.
    const fs::path albumDir = pathFromUtf8(o.album);
    fs::create_directories(albumDir, ec);
    fs::path folder;
    for (const auto& e : fs::directory_iterator(albumDir, ec)) {
        const std::string fn = pathToUtf8(e.path().filename());
        if (!e.is_directory() || fn.rfind(number + " ", 0) != 0) continue;
        auto d = readFile(pathToUtf8(e.path() / "delivery.json"));
        bool ours = false;
        if (d.ok()) {
            auto j = Json::parse(d.value());
            ours = j.ok() && j.value()["schema"].asString() == kDeliverySchema && j.value()["number"].asString() == number;
        }
        if (!ours) return R::fail("factory.folder_foreign", "the album folder " + fn + " was not delivered by the factory; it is left alone");
        folder = e.path();
    }
    int version = 1;
    std::string midiName = title + " - " + std::to_string(tracks) + " tracks.mid", sourceName = "source.txt", recName = "delivery.json";
    const std::string midiSha = sha256Hex(midi.value());

    // MG-4777: the entries of this delivery in the shared index and print store, for the MIDI file `mid` of the album folder.
    std::string indexPath;
    std::map<std::string, std::string> cells;
    Json mine;
    const auto prepareEntries = [&](const fs::path& mid) -> Status {
        if (!o.prints.empty()) {
            auto fpBytes = readFile(pathToUtf8(adir / "fingerprint.json"));
            if (!fpBytes.ok()) return fpBytes.error();
            auto fpj = Json::parse(fpBytes.value());
            if (!fpj.ok()) return Status::fail("factory.record_mismatch", "fingerprint.json is not JSON");
            auto fpv = judge::fingerprintFromJson(fpj.value());
            if (!fpv.ok()) return fpv.error();
            mine = judge::fingerprintJson(fpv.value());
        }
        if (o.index.empty()) return okStatus();
        const fs::path root = o.indexRoot.empty() ? pathFromUtf8(o.index).parent_path() : pathFromUtf8(o.indexRoot);
        indexPath = pathToGenericUtf8(fs::absolute(mid, ec).lexically_normal().lexically_relative(
            fs::absolute(root.empty() ? fs::path(".") : root, ec).lexically_normal()));
        // The note: "not listened to" plus every likeness exemption of the delivered attempt.
        std::string note = "not listened to";
        for (const auto& e : recordEvents(o.songDir))
            if (e["kind"].asString() == "override" && e["data"]["attempt"].asInt(-1) == attempt && e["data"]["rule"].asString().rfind("factory.likeness.", 0) == 0)
                note += "; likeness exemption: " + e["reason"].asString();
        if (rec["joined_reply"].asBool(false)) note += "; from several replies";  // MG-3912
        note += filledRowNote(rec);  // MG-4253
        note += unplayedNote(rec);   // MG-4188
        const Json& facts = rec["judge"]["facts"];
        cells = {{"path", indexPath}, {"idea_in_words", (o.idea.empty() ? rec["dialect"].asString() : o.idea) + " - " + rec["title"].asString()},
                 {"idea", o.idea.empty() ? rec["dialect"].asString() : o.idea}, {"brief", number}, {"form", "full-song"}, {"label", o.label},
                 {"workflow", o.workflow}, {"model", o.model}, {"bars", facts.contains("bars") ? std::to_string(facts["bars"].asInt()) : ""},
                 {"seconds", facts.contains("seconds") ? numberText(facts["seconds"].asDouble()) : ""}, {"note", note}, {"sha256", midiSha},
                 {"arm", o.arm}};
        return okStatus();
    };
    // The song's "delivered" event for delivery record `d`, saved as `name`. `row`, `print`: it is there, added now or before.
    const auto recordDelivered = [&](const Json& d, const std::string& name, const std::string& recordSha, bool row, bool print) -> Status {
        const int v = static_cast<int>(d["version"].asInt());
        frec::EventInput ev = authorInput(author);
        ev.kind = "state";
        ev.reason = v == 1 ? "delivered to the album" : "delivered as version " + std::to_string(v);
        Json delivered = Json::object();
        delivered["folder"] = pathToUtf8(folder);
        delivered["version"] = v;
        Json all = d["files"];
        all[name] = recordSha;
        delivered["files"] = all;
        delivered["index_row"] = row ? Json(indexPath) : Json();
        delivered["prints"] = print;
        Json data = Json::object();
        data["value"] = "delivered";
        data["reasons"] = Json::array();
        data["attempt"] = attempt;
        data["delivered"] = delivered;
        ev.data = data;
        auto appended = frec::appendEvent(o.songDir, ev);
        return appended.ok() ? okStatus() : Status(appended.error());
    };
    if (!folder.empty()) {
        // Unchanged when any delivered MIDI of this folder has the same bytes.
        for (const auto& e : fs::directory_iterator(folder, ec)) {
            if (e.path().extension() != ".mid") continue;
            auto h = fileSha256(pathToUtf8(e.path()));
            if (h.ok() && h.value() == midiSha) {
                if (const int unfinished = unfinishedVersion(folder, e.path()); unfinished > 0) {
                    version = unfinished;  // MG-4777: finished below; the files that are there already stay
                    midiName = pathToUtf8(e.path().filename());
                    break;
                }
                auto d = readFile(pathToUtf8(folder / "delivery.json"));
                DeliverResult r;
                r.state = "unchanged";
                r.folder = pathToUtf8(folder);
                if (d.ok()) {
                    auto j = Json::parse(d.value());
                    if (j.ok()) r.record = j.value();
                }
                // MG-4777: put back what a delivery that stopped, or another one that ran beside it, left out.
                if (auto st = prepareEntries(e.path()); !st.ok()) return st.error();
                bool print = false, row = false, printThere = false;
                if (!o.prints.empty()) {
                    auto added = addPrint(o.prints, number, mine, true);
                    if (!added.ok() && added.error().code != "factory.prints.duplicate") return added.error();
                    printThere = added.ok();  // another print of this number, from a later version, stays
                    print = added.ok() && added.value();
                }
                if (!o.index.empty()) {
                    auto added = addIndexRow(o.index, indexPath, cells, true);
                    if (!added.ok()) return added.error();
                    row = added.value();
                }
                if (print) r.putBack.push_back("print");
                if (row) r.putBack.push_back("index row");
                bool told = false;
                for (const auto& ev : recordEvents(o.songDir))
                    told = told || (ev["kind"].asString() == "state" && ev["data"]["value"].asString() == "delivered" && ev["data"]["attempt"].asInt(-1) == attempt);
                if (told) return r;
                // The delivery record of this MIDI, when this very attempt was delivered.
                for (const auto& f : fs::directory_iterator(folder, ec)) {
                    const std::string fn = pathToUtf8(f.path().filename());
                    if (fn.rfind("delivery", 0) != 0 || f.path().extension() != ".json") continue;
                    auto bytes = readFile(pathToUtf8(f.path()));
                    if (!bytes.ok()) continue;
                    auto j = Json::parse(bytes.value());
                    if (!j.ok() || j.value()["attempt"].asInt(-1) != attempt || !j.value()["files"].contains(pathToUtf8(e.path().filename()))) continue;
                    if (auto st = recordDelivered(j.value(), fn, sha256Hex(bytes.value()), !o.index.empty(), printThere); !st.ok()) return st.error();
                    r.putBack.push_back("delivered event");
                    break;
                }
                return r;
            }
        }
        if (version == 1) {
            version = 2;
            while (fs::exists(folder / (title + " - version " + std::to_string(version) + ".mid"), ec)) ++version;
            midiName = title + " - version " + std::to_string(version) + ".mid";
        }
        sourceName = "source - version " + std::to_string(version) + ".txt";
        recName = "delivery - version " + std::to_string(version) + ".json";
    } else {
        folder = albumDir / name;
    }
    want.emplace_back(midiName, midi.value());
    want.emplace_back(sourceName, chartText.value());
    if (!o.prompt.empty() && version == 1) {
        auto pr = readFile(o.prompt);
        if (!pr.ok()) return pr.error();
        if (sha256Hex(pr.value()) != rec["inputs"]["pin:prompt"].asString())
            return R::fail("factory.record_mismatch", "--prompt is not the file pinned as prompt when the reply was posted");
        want.emplace_back("prompt.txt", pr.value());
    }
    if (version == 1) {
        if (reply.value() != chartText.value()) want.emplace_back("reply-original.txt", reply.value());
        if (auto st = add("post.json", adir / "post.json"); !st.ok()) return st.error();
        if (fs::exists(adir / "fingerprint.json", ec))
            if (auto st = add("fingerprint.json", adir / "fingerprint.json"); !st.ok()) return st.error();
    } else {
        want.emplace_back("post - version " + std::to_string(version) + ".json", postBytes.value());
    }

    // The print store and the index are checked before the album is touched.
    if (auto st = prepareEntries(folder / midiName); !st.ok()) return st.error();
    if (!o.prints.empty())
        if (auto ok = addPrint(o.prints, number, mine, false); !ok.ok()) return ok.error();
    if (!o.index.empty())
        if (auto ok = addIndexRow(o.index, indexPath, cells, false); !ok.ok()) return ok.error();

    // Write: every file once.
    fs::create_directories(folder, ec);
    if (!fs::is_directory(folder, ec)) return R::fail("factory.io", "cannot create " + pathToUtf8(folder));
    Json files = Json::object();
    for (const auto& [n, bytes] : want) {
        if (auto same = fileSha256(pathToUtf8(folder / n)); version > 1 && same.ok() && same.value() == sha256Hex(bytes)) {
            files[n] = same.value();  // MG-4777: written by the delivery that stopped
            continue;
        }
        if (auto st = writeNew(folder / n, bytes); !st.ok())
            return R::fail(st.error().code == "factory.attempt_exists" ? "factory.io" : st.error().code, st.error().message);
        files[n] = sha256Hex(bytes);
    }
    // do-not-commit.txt: the audio files present (a new version when the list changes).
    std::string audio;
    for (const auto& e : fs::directory_iterator(folder, ec)) {
        const std::string ext = lower(pathToUtf8(e.path().extension()));
        if (ext == ".wav" || ext == ".flac" || ext == ".mp3" || ext == ".ogg" || ext == ".aif" || ext == ".aiff") audio += pathToUtf8(e.path().filename()) + "\n";
    }
    if (!audio.empty()) {
        const std::string dn = version == 1 ? "do-not-commit.txt" : "do-not-commit - version " + std::to_string(version) + ".txt";
        if (!fs::exists(folder / dn, ec)) (void)writeNew(folder / dn, audio);
        if (auto h = fileSha256(pathToUtf8(folder / dn)); h.ok() && h.value() == sha256Hex(audio)) files[dn] = h.value();
    }
    Json d = Json::object();
    d["schema"] = kDeliverySchema;
    d["number"] = number;
    d["title"] = rec["title"];
    d["attempt"] = attempt;
    d["rule_set"] = rec["rule_set"];
    d["credit"] = "none";
    d["folder"] = pathToUtf8(folder.filename());
    d["version"] = version;
    d["files"] = files;
    if (auto st = writeNew(folder / recName, d.dump(1) + "\n"); !st.ok()) return R::fail("factory.io", st.error().message);
    // MG-4777: read again under the lock, so an entry that another delivery added since the check stays.
    if (!o.prints.empty())
        if (auto added = addPrint(o.prints, number, mine, true); !added.ok()) return added.error();
    if (!o.index.empty())
        if (auto added = addIndexRow(o.index, indexPath, cells, true); !added.ok()) return added.error();
    if (auto st = recordDelivered(d, recName, sha256Hex(d.dump(1) + "\n"), !o.index.empty(), !o.prints.empty()); !st.ok()) return st.error();
    DeliverResult r;
    r.state = "delivered";
    r.folder = pathToUtf8(folder);
    r.record = d;
    return r;
}

}  // namespace mg::orch::factory

// ---------------- MG-3652 binding record ----------------
namespace mg::orch::factory {

namespace {
bool isHex(const std::string& s, std::size_t n) {
    if (s.size() != n) return false;
    for (char c : s)
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return false;
    return true;
}
bool strictOutcome(const std::string& v) { return v == "strict pass" || v == "strict_pass"; }
}  // namespace

BindingCheck checkBinding(const Json& b, const BindingCheckOptions& o) {
    BindingCheck r;
    auto refuse = [&](const std::string& code, const std::string& msg) {
        r.code = code;
        r.message = msg;
        return r;
    };
    auto shaOf = [&](const char* k) { return b.contains(k) && b[k].isObject() ? b[k]["sha256"].asString() : std::string(); };
    if (!b.isObject() || b["schema"].asString() != kBindingSchema) return refuse("binding.schema", "not an mg.binding/1 record");
    if (!isHex(shaOf("chart"), 64) || !isHex(shaOf("midi"), 64) || !isHex(shaOf("verdict"), 64) || !b["verdict"]["outcome"].isString() ||
        !b["rules_stamp"].isString() || !b["rule_hashes"].isObject() || !b["credit_label"].isString() || !b.contains("coverage") || !b.contains("trace") ||
        !b["build"].isObject())
        return refuse("binding.schema", "the binding lacks chart, midi, verdict, rules_stamp, rule_hashes, build, coverage, trace or credit_label");
    r.label = b["credit_label"].asString();
    r.outcome = b["verdict"]["outcome"].asString();
    static const char* labels[] = {"none", "strict", "first_pass", "grandfathered", "lead_hook_replaced", "prototype"};
    if (std::find(std::begin(labels), std::end(labels), r.label) == std::end(labels))
        return refuse("binding.label_invalid", "credit label " + r.label + " is not one of none, strict, first_pass, grandfathered, lead_hook_replaced, prototype");
    if (r.label == "prototype" && !isHex(b["drop_sha"].asString(), 40)) return refuse("binding.label_invalid", "the prototype label needs drop_sha (40 hex)");
    if (shaOf("chart") != o.chartSha256) return refuse("binding.chart_mismatch", "the binding names chart " + shaOf("chart").substr(0, 12) + ", not " + o.chartSha256.substr(0, 12));
    if (shaOf("midi") != o.midiSha256) return refuse("binding.midi_mismatch", "the binding names MIDI " + shaOf("midi").substr(0, 12) + ", not " + o.midiSha256.substr(0, 12));
    if (!o.verdictSha256.empty() && shaOf("verdict") != o.verdictSha256) return refuse("binding.verdict_mismatch", "the verdict file is not the one bound");
    if (r.label != "none" && !strictOutcome(r.outcome)) return refuse("binding.not_strict", "label " + r.label + " needs a strict pass; the verdict is " + r.outcome);
    if (!o.rulesStamp.empty() && b["rules_stamp"].asString() != o.rulesStamp)
        return refuse("binding.stamp_mismatch", "rules stamp " + b["rules_stamp"].asString() + ", expected " + o.rulesStamp);
    if (!o.constantsSha256.empty() && b["rule_hashes"]["constants_sha256"].asString() != o.constantsSha256)
        return refuse("binding.constants_changed", "the acceptance constants changed since the binding was written");
    const bool hasCov = b["coverage"].isObject() && isHex(b["coverage"]["sha256"].asString(), 64);
    if ((o.requireCoverage || !o.coverageSha256.empty()) && !hasCov) return refuse("binding.receipt_missing", "the binding names no coverage receipt");
    if (o.requireCoverage && o.coverageSha256.empty()) return refuse("binding.receipt_missing", "no coverage receipt in hand");
    if (!o.coverageSha256.empty() && b["coverage"]["sha256"].asString() != o.coverageSha256)
        return refuse("binding.receipt_mismatch", "the coverage receipt is not the one bound");
    r.bound = true;
    return r;
}

}  // namespace mg::orch::factory
