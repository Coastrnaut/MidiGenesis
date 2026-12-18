// MG-3666: the song factory parity proof (include/midigenesis/orchestration/factory_parity.h).
#include "midigenesis/orchestration/factory_parity.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <set>
#include <sstream>

#include "midigenesis/analysis/corpus.h"
#include "midigenesis/core/build_provenance.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/orchestration/factory_post.h"
#include "midigenesis/orchestration/factory_record.h"

namespace mg::orch::factory {

namespace fs = std::filesystem;

namespace {

template <class T>
Result<T> failR(const std::string& code, const std::string& message) { return Result<T>::fail(code, message); }

std::string lower(std::string s) {
    for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

Result<std::string> readText(const fs::path& p) {
    auto r = platform::readLimited(p, 64u * 1024u * 1024u);
    if (!r.ok()) return failR<std::string>("factory.io", "cannot read " + pathToUtf8(p) + ": " + r.error().message);
    return r.value();
}

std::vector<std::string> splitTab(const std::string& line) {
    std::vector<std::string> out;
    std::string cell;
    std::istringstream in(line);
    while (std::getline(in, cell, '\t')) out.push_back(cell);
    if (!line.empty() && line.back() == '\t') out.emplace_back();
    return out;
}

std::vector<std::string> lines(const std::string& text) {
    std::vector<std::string> out;
    std::istringstream in(text);
    std::string l;
    while (std::getline(in, l)) {
        if (!l.empty() && l.back() == '\r') l.pop_back();
        if (!l.empty()) out.push_back(l);
    }
    return out;
}

// A header-named table: rows of the named columns. `required` columns must exist.
Result<std::vector<std::map<std::string, std::string>>> table(const std::string& path, const std::vector<std::string>& required,
                                                             const std::vector<std::string>& optional) {
    using R = Result<std::vector<std::map<std::string, std::string>>>;
    auto text = readText(pathFromUtf8(path));
    if (!text.ok()) return text.error();
    auto ls = lines(text.value());
    if (ls.empty()) return R::fail("factory.parity_status_column", path + " has no header row");
    const auto head = splitTab(ls.front());
    std::map<std::string, std::size_t> at;
    for (std::size_t i = 0; i < head.size(); ++i) at[head[i]] = i;
    for (const auto& c : required)
        if (!at.count(c)) return R::fail("factory.parity_status_column", path + " has no column " + c);
    std::vector<std::map<std::string, std::string>> rows;
    for (std::size_t i = 1; i < ls.size(); ++i) {
        const auto cells = splitTab(ls[i]);
        std::map<std::string, std::string> row;
        for (const auto& group : {required, optional})
            for (const auto& c : group)
                if (auto it = at.find(c); it != at.end()) row[c] = it->second < cells.size() ? cells[it->second] : "";
        rows.push_back(std::move(row));
    }
    return rows;
}

// The newest file of a song folder whose name matches `stem` + optional " - vN" / "-vN" + ext; "" when none.
std::string newest(const fs::path& dir, const std::string& ext, bool chart) {
    std::error_code ec;
    std::string best;
    int bestVersion = -1;
    for (const auto& e : fs::directory_iterator(dir, ec)) {
        if (!e.is_regular_file()) continue;
        const std::string name = pathToUtf8(e.path().filename());
        if (name.size() < ext.size() || lower(name.substr(name.size() - ext.size())) != ext) continue;
        if (chart && name.rfind("source", 0) != 0) continue;
        int version = 1;
        const std::string base = name.substr(0, name.size() - ext.size());
        if (auto v = base.rfind("v"); v != std::string::npos && v > 0 && (base[v - 1] == '-' || base[v - 1] == ' ') &&
                                      v + 1 < base.size() &&
                                      std::all_of(base.begin() + static_cast<long>(v) + 1, base.end(), [](char c) { return std::isdigit(static_cast<unsigned char>(c)); }))
            version = std::stoi(base.substr(v + 1));
        if (version > bestVersion || (version == bestVersion && name < best)) {
            bestVersion = version;
            best = name;
        }
    }
    return best.empty() ? std::string() : pathToUtf8(dir / pathFromUtf8(best));
}

fs::path canon(const std::string& p) {
    std::error_code ec;
    return fs::weakly_canonical(fs::absolute(pathFromUtf8(p), ec), ec);
}

bool inside(const fs::path& child, const fs::path& parent) {
    const auto rel = child.lexically_relative(parent);
    return !rel.empty() && *rel.begin() != "..";
}

std::set<std::string> splitReasons(const std::string& text) {
    std::set<std::string> out;
    std::string cur;
    for (char c : text + ";") {
        if (c == ';' || c == '|') {
            while (!cur.empty() && cur.front() == ' ') cur.erase(cur.begin());
            while (!cur.empty() && cur.back() == ' ') cur.pop_back();
            if (!cur.empty()) out.insert(cur);
            cur.clear();
        } else {
            cur += c;
        }
    }
    return out;
}

Json strings(const std::set<std::string>& s) {
    Json a = Json::array();
    for (const auto& x : s) a.push(x);
    return a;
}

// The SMF bytes with the conductor track's text events (FF 01: the credit line, "MG Chart") left out, every other
// conductor event kept at its absolute tick; "" when the bytes are not a plain SMF. Two files equal under this form
// differ at most in credit text.
std::string withoutConductorText(const std::string& b) {
    auto u = [&](std::size_t i) { return static_cast<unsigned char>(b[i]); };
    auto be32 = [&](std::size_t i) { return (std::size_t(u(i)) << 24) | (std::size_t(u(i + 1)) << 16) | (std::size_t(u(i + 2)) << 8) | u(i + 3); };
    if (b.size() < 22 || b.compare(0, 4, "MThd") != 0 || be32(4) != 6 || b.compare(14, 4, "MTrk") != 0) return {};
    const std::size_t start = 22, end = start + be32(18);
    if (end > b.size()) return {};
    std::string out = b.substr(0, 14);
    std::size_t i = start;
    std::uint64_t tick = 0;
    auto varint = [&](std::uint64_t& v) {
        v = 0;
        for (int n = 0; n < 4 && i < end; ++n) {
            const unsigned char c = u(i++);
            v = (v << 7) | (c & 0x7f);
            if (!(c & 0x80)) return true;
        }
        return false;
    };
    while (i < end) {
        std::uint64_t delta = 0, len = 0;
        if (!varint(delta)) return {};
        tick += delta;
        if (i >= end) return {};
        const unsigned char status = u(i);
        std::size_t from = i;
        if (status == 0xff) {
            if (i + 2 > end) return {};
            const unsigned char type = u(i + 1);
            i += 2;
            if (!varint(len) || i + len > end) return {};
            i += static_cast<std::size_t>(len);
            if (type == 0x01) continue;
        } else if (status == 0xf0 || status == 0xf7) {
            ++i;
            if (!varint(len) || i + len > end) return {};
            i += static_cast<std::size_t>(len);
        } else {
            return {};  // a channel event in the conductor: compare raw bytes instead
        }
        out += std::to_string(tick) + ":" + b.substr(from, i - from) + "|";
    }
    return out + b.substr(end);
}

// The SMF bytes after the conductor track (the header's track count and every other track); "" when not a plain SMF.
std::string afterConductor(const std::string& b) {
    if (b.size() < 22 || b.compare(0, 4, "MThd") != 0 || b.compare(14, 4, "MTrk") != 0) return {};
    const std::size_t n = (std::size_t(static_cast<unsigned char>(b[18])) << 24) | (std::size_t(static_cast<unsigned char>(b[19])) << 16) |
                          (std::size_t(static_cast<unsigned char>(b[20])) << 8) | static_cast<unsigned char>(b[21]);
    return 22 + n > b.size() ? std::string() : b.substr(0, 14) + b.substr(22 + n);
}

// Re-judges one chart: a fresh scratch song folder with an MG-3659 record, then the post-step. Returns {state, reasons,
// midi_sha256} or the post-step's error.
Result<Json> rejudge(const std::string& chartPath, const std::string& profile, const std::string& songDir, const std::string& rules,
                     const std::string& prints, const std::string& number, const std::string& binarySha256) {
    auto text = readText(pathFromUtf8(chartPath));
    if (!text.ok()) return text.error();
    std::error_code ec;
    fs::create_directories(pathFromUtf8(songDir), ec);
    const std::string sha = sha256Hex(text.value());
    // MG-3666 amendment 003: a record that never sends is a version 2 conformance record with route none, naming the
    // binary (gated unknown, so false) and no protocol. Without the program's hash a v2 header is not possible, so the
    // re-judge then writes the version 1 record it wrote before (route api, model "none", no key).
    Json header;
    if (!binarySha256.empty()) {
        header = Json::parse(R"({"schema":"mg.factory.song/2","run_id":"parity","purpose":"conformance","mock":true,
            "build":{"version":"","commit":"","gated":false},"prompt":{"schema":"mg.factory.prompt/1"},
            "arm":{"label":"parity re-judge","route":"none","model":"none","effort":"default","tools":"none"},
            "protocol_sha256":null,"consent":"none: no send"})").value();
        header["build"]["binary_sha256"] = binarySha256;
    } else {
        header = Json::parse(R"({"schema":"mg.factory.song/1","run_id":"parity","purpose":"dev","mock":true,
            "build":{"version":"","commit":""},"prompt":{"schema":"mg.factory.prompt/1"},
            "arm":{"label":"parity re-judge","route":"api","model":"none","effort":"default","tools":"none"},
            "api":{"model_id":"none","key_label":"none"},"consent":"none: no send"})").value();
    }
    // The re-judging build's identity, not a placeholder (lead follow-up to MG-3666).
    header["build"]["version"] = thisBuild().engineVersion;
    header["build"]["commit"] = thisBuild().sourceCommit;
    header["cell"] = static_cast<std::int64_t>(std::max(1, std::atoi(number.c_str())));
    header["brief"] = JsonObject{{"sha256", sha}, {"seed", "0"}};
    header["prompt"]["sha256"] = sha;
    if (auto h = mg::factory::writeHeader(songDir, header); !h.ok()) return h.error();
    PostOptions o;
    o.reply = chartPath;
    o.songDir = songDir;
    o.number = number;
    auto dialect = chart::dialectFromName(profile);
    if (!dialect) return failR<Json>("factory.usage", "unknown profile " + profile);
    o.dialect = *dialect;
    o.rules = rules;
    o.reason = "MG-3666 parity re-judge";
    if (!prints.empty()) o.catalogues.push_back(prints);
    auto post = postReply(o);
    if (!post.ok()) return post.error();
    auto st = songState(songDir);
    if (!st.ok()) return st.error();
    Json out = Json::object();
    out["state"] = st.value()["state"];
    std::set<std::string> reasons;
    for (const auto& r : st.value()["reasons"].asArray())
        reasons.insert(r.isObject() ? r["code"].asString(r["rule"].asString()) : r.asString());
    out["rules"] = strings(reasons);
    auto midi = fileSha256(pathToUtf8(pathFromUtf8(songDir) / ("attempt-" + std::to_string(post.value().attempt)) / "song.mid"));
    // fileSha256 gives "" for a file that does not exist: the post-step built no MIDI (a refused chart).
    out["midi_sha256"] = midi.ok() && !midi.value().empty() ? Json(midi.value()) : Json();
    out["midi_built"] = midi.ok() && !midi.value().empty();
    out["midi_path"] = pathToUtf8(pathFromUtf8(songDir) / ("attempt-" + std::to_string(post.value().attempt)) / "song.mid");
    return out;
}

}  // namespace

Result<std::vector<std::map<std::string, std::string>>> statusRows(const std::string& path) {
    return table(path, {"number", "state", "reasons"}, {"folder"});
}

Result<Json> runCounts(const std::string& runDir) {
    using R = Result<Json>;
    const fs::path run = pathFromUtf8(runDir);
    auto pin = readText(run / "run.json");
    if (!pin.ok()) return R::fail("factory.parity_run", runDir + " is not a factory run folder (no run.json)");
    auto pj = Json::parse(pin.value());
    if (!pj.ok()) return R::fail("factory.parity_run", "run.json does not parse");
    std::map<std::string, std::int64_t> states{{"replied", 0}, {"held", 0}, {"refused", 0}, {"failed", 0}, {"uncertain", 0}, {"pending", 0}};
    std::map<std::string, std::int64_t> seams;
    std::int64_t joins = 0, attempts = 0, mock = 0, real = 0, cells = 0, reruns = 0;
    for (const auto& c : pj.value()["cells"].asArray()) {
        ++cells;
        char num[16];
        std::snprintf(num, sizeof num, "%03d", static_cast<int>(c["number"].asInt()));
        const fs::path cdir = run / "cells" / num;
        int latest = 0;
        std::error_code ec;
        for (const auto& e : fs::directory_iterator(cdir, ec)) {
            const std::string n = pathToUtf8(e.path().filename());
            if (e.is_directory() && n.rfind("attempt-", 0) == 0 && fs::exists(e.path() / "record.json")) {
                ++attempts;
                latest = std::max(latest, std::atoi(n.c_str() + 8));
                auto rec = readText(e.path() / "record.json");
                auto rj = rec.ok() ? Json::parse(rec.value()) : Result<Json>::fail("x", "x");
                if (rj.ok() && rj.value()["mock"].asBool()) ++mock;
                else ++real;
            }
        }
        if (latest == 0) {
            ++states["pending"];
            continue;
        }
        if (latest > 1) reruns += latest - 1;
        auto rec = readText(cdir / ("attempt-" + std::to_string(latest)) / "record.json");
        if (!rec.ok()) return rec.error();
        auto rj = Json::parse(rec.value());
        if (!rj.ok()) return R::fail("factory.parity_run", "a cell record does not parse");
        std::string state = rj.value()["state"].asString();
        if (state == "sending") state = "uncertain";
        ++states[state];
        const Json& joined = rj.value()["joined"];
        if (joined.isObject() && !joined["seams"].asArray().empty()) {
            ++joins;
            for (const auto& s : joined["seams"].asArray()) ++seams[s["kind"].asString()];
        }
    }
    Json st = Json::object();
    for (const auto& [k, v] : states) st[k] = v;
    Json sm = Json::object();
    for (const auto& [k, v] : seams) sm[k] = v;
    Json out = Json::object();
    out["cells"] = cells;
    out["states"] = st;
    out["joins"] = joins;
    out["seams"] = sm;
    out["attempts"] = attempts;
    out["reruns"] = reruns;
    out["mock_records"] = mock;
    out["real_records"] = real;
    return out;
}

Result<ParityResult> parity(const ParityOptions& o) {
    using R = Result<ParityResult>;
    for (const char* name : {"ANTHROPIC_API_KEY", "ANTHROPIC_AUTH_TOKEN", "CLAUDE_CODE_OAUTH_TOKEN", "MIDIGENESIS_DEV_ANTHROPIC_API_KEY"})
        if (const char* v = std::getenv(name); v && *v)
            return R::fail("factory.parity_key_variable", std::string("the parity proof makes no real call; unset ") + name);
    if (o.out.empty() || (o.catalogues.empty() && o.fakeRun.empty()))
        return R::fail("factory.usage", "factory parity needs --out and at least one --catalogue or --fake-run");
    if (!o.fakeRun.empty() && o.expected.empty()) return R::fail("factory.usage", "--fake-run needs --expected");
    if (o.rules != "judge-400" && o.rules != "judge-strict") return R::fail("factory.usage", "--rules is judge-400 or judge-strict");
    std::vector<std::string> paths{o.out, o.fakeRun, o.expected};
    for (const auto& c : o.catalogues)
        for (const auto& p : {c.catalogue, c.status, c.overrides, c.reasonMap, c.prints}) paths.push_back(p);
    for (const auto& p : paths)
        if (!p.empty())
            if (auto g = analysis::corpus::holdoutGuard(p); !g.ok()) return R::fail("factory.holdout_path", g.error().message);
    // The report and its scratch songs: never inside MidiGenesis-out or a catalogue folder (owner decision 208).
    const fs::path outFile = canon(o.out);
    const fs::path outDir = outFile.parent_path();
    for (const auto& part : outDir)
        if (lower(pathToUtf8(part)) == "midigenesis-out")
            return R::fail("factory.parity_out_path", "the report is never written inside MidiGenesis-out: " + o.out);
    for (const auto& c : o.catalogues) {
        if (c.profile != "funk" && c.profile != "industrial") return R::fail("factory.usage", "--profile is funk or industrial");
        if (c.catalogue.empty() || c.status.empty()) return R::fail("factory.usage", "each --catalogue needs --status and --profile");
        const fs::path cat = canon(c.catalogue);
        if (outDir == cat || inside(outDir, cat)) return R::fail("factory.parity_out_path", "the report may not be inside the catalogue " + c.catalogue);
    }
    const fs::path scratch = outDir / (pathToUtf8(outFile.stem()) + ".songs");
    std::error_code ec;
    if (fs::exists(scratch, ec)) {
        if (!fs::exists(scratch / ".mg-parity-scratch", ec))
            return R::fail("factory.parity_out_path", pathToUtf8(scratch) + " exists and is not a parity scratch folder");
        fs::remove_all(scratch, ec);
    }
    fs::create_directories(scratch, ec);
    if (auto w = writeTextAtomic(pathToUtf8(scratch / ".mg-parity-scratch"), "MG-3666 parity scratch\n", false); !w.ok())
        return R::fail("factory.io", w.error().message);

    Json inputs = Json::array();
    Json rows = Json::array();
    Json totals = Json::object();
    bool clean = true;
    for (const auto& c : o.catalogues) {
        auto status = statusRows(c.status);
        if (!status.ok()) return status.error();
        std::map<std::string, std::map<std::string, std::string>> overrides;
        if (!c.overrides.empty()) {
            auto t = table(c.overrides, {"number", "rule", "author", "reason"}, {});
            if (!t.ok()) return t.error();
            for (auto& r : t.value()) overrides[r["number"]] = r;
        }
        std::map<std::string, std::string> reasonMap;
        if (!c.reasonMap.empty()) {
            auto t = readText(pathFromUtf8(c.reasonMap));
            if (!t.ok()) return t.error();
            auto j = Json::parse(t.value());
            if (!j.ok() || !j.value().isObject()) return R::fail("factory.io", c.reasonMap + " is not a JSON object");
            for (const auto& [k, v] : j.value().asObject()) reasonMap[k] = v.asString();
        }
        auto statusSha = fileSha256(c.status);
        Json in = JsonObject{{"profile", c.profile}, {"status_sha256", statusSha.ok() ? statusSha.value() : ""}};
        in["overrides_sha256"] = c.overrides.empty() ? Json() : Json(fileSha256(c.overrides).value());
        inputs.push(in);
        std::map<std::string, std::int64_t> t{{"songs", 0}, {"agree", 0}, {"differ", 0}, {"override", 0}, {"import", 0},
                                              {"missing", 0}, {"midi_equal", 0}, {"midi_differ", 0}, {"midi_not_built", 0},
                                              {"midi_conductor_only", 0}, {"held_by_today", 0}};
        auto status_rows = status.value();
        std::stable_sort(status_rows.begin(), status_rows.end(), [](const auto& a, const auto& b) { return a.at("number") < b.at("number"); });
        for (const auto& s : status_rows) {
            const std::string number = s.at("number");
            ++t["songs"];
            Json row = JsonObject{{"profile", c.profile}, {"number", number}};
            const std::string recorded = s.at("state");
            std::set<std::string> recordedRules;
            for (const auto& r : splitReasons(s.at("reasons"))) {
                std::string mapped;
                for (const auto& [prefix, code] : reasonMap)
                    if (r.rfind(prefix, 0) == 0) mapped = code;
                recordedRules.insert(mapped.empty() ? "unmapped" : mapped);
            }
            row["recorded"] = JsonObject{{"state", recorded}, {"rules", reasonMap.empty() ? Json() : strings(recordedRules)}};
            Json notes = Json::array();
            const auto ov = overrides.find(number);
            Json override = ov == overrides.end() ? Json()
                                                  : Json(JsonObject{{"rule", ov->second.at("rule")}, {"author", ov->second.at("author")},
                                                                    {"reason_sha256", sha256Hex(ov->second.at("reason"))}});
            row["override"] = override;
            // The song's folder: the status `folder` column, else the catalogue entry starting with the number.
            fs::path folder;
            if (auto f = s.find("folder"); f != s.end() && !f->second.empty()) folder = pathFromUtf8(f->second);
            if (folder.empty() || !fs::is_directory(folder, ec)) {
                folder.clear();
                for (const auto& e : fs::directory_iterator(pathFromUtf8(c.catalogue), ec))
                    if (e.is_directory() && pathToUtf8(e.path().filename()).rfind(number, 0) == 0) folder = e.path();
            }
            std::string outcome;
            if (ov != overrides.end() && ov->second.at("rule") == "import") {
                outcome = "import";
                row["rejudged"] = Json();
            } else {
                const std::string chartPath = folder.empty() ? "" : newest(folder, ".txt", true);
                if (chartPath.empty()) {
                    outcome = "missing";
                    notes.push(folder.empty() ? "no song folder" : "no chart source in the song folder");
                    row["rejudged"] = Json();
                } else {
                    const std::string songDir = pathToUtf8(scratch / c.profile / number);
                    auto r = rejudge(chartPath, c.profile, songDir, o.rules, c.prints, number, o.binarySha256);
                    if (!r.ok()) {
                        outcome = "differ";
                        notes.push("post-step refused: " + r.error().code);
                        row["rejudged"] = JsonObject{{"state", "refused"}, {"rules", Json::array()}};
                    } else {
                        const std::string state = r.value()["state"].asString();
                        row["rejudged"] = JsonObject{{"state", state}, {"rules", r.value()["rules"]}};
                        row["midi_built"] = r.value()["midi_built"];
                        // MG-3666 amendment 001 (owner decision 219): a delivered song that today's judge holds stays
                        // delivered; the catalogue marks it. The label never changes the recorded state or the outcome.
                        if (recorded == "delivered" && state == "held") {
                            row["catalogue_label"] = "held by today's " + o.rules;
                            ++t["held_by_today"];
                        }
                        const bool same = (recorded == "delivered" && state == "ready") || (recorded == "held" && state == "held");
                        outcome = ov != overrides.end() ? "override" : same ? "agree" : "differ";
                        if (same && !reasonMap.empty()) {
                            std::set<std::string> got;
                            for (const auto& x : r.value()["rules"].asArray()) got.insert(x.asString());
                            if (recorded == "held" && got != recordedRules) notes.push("reasons_differ");
                        }
                        const std::string mid = newest(folder, ".mid", false);
                        if (!mid.empty() && !r.value()["midi_built"].asBool()) {
                            // Today's checker refused the chart, so no MIDI was built to compare: not a note difference.
                            row["midi_equal"] = Json();
                            ++t["midi_not_built"];
                            notes.push("midi_not_built");
                        } else if (!mid.empty() && r.value()["midi_sha256"].isString()) {
                            bool eq = fileSha256(mid).value() == r.value()["midi_sha256"].asString();
                            if (!eq) {
                                // The harness wrote its credit line into the conductor; the re-judge writes none. Equal
                                // apart from conductor text counts as equal, with a note.
                                auto a = readText(pathFromUtf8(mid));
                                auto b = readText(pathFromUtf8(r.value()["midi_path"].asString()));
                                const std::string na = a.ok() ? withoutConductorText(a.value()) : "";
                                const std::string nb = b.ok() ? withoutConductorText(b.value()) : "";
                                if (!na.empty() && na == nb) {
                                    eq = true;
                                    notes.push("midi_credit_text_only");
                                }
                                // Not equal: say whether only the conductor differs (tempo, key, markers, as an older
                                // build wrote them) or the note tracks do.
                                if (!eq && !na.empty() && !nb.empty() && afterConductor(a.value()) == afterConductor(b.value())) {
                                    notes.push("midi_conductor_only");
                                    ++t["midi_conductor_only"];
                                }
                            }
                            row["midi_equal"] = eq;
                            ++t[eq ? "midi_equal" : "midi_differ"];
                            if (!eq) notes.push("midi_mismatch");
                        } else {
                            row["midi_equal"] = Json();
                        }
                    }
                }
            }
            if (!row.contains("midi_equal")) row["midi_equal"] = Json();
            if (!row.contains("midi_built")) row["midi_built"] = Json();
            if (!row.contains("catalogue_label")) row["catalogue_label"] = Json();
            row["catalogue_state"] = recorded;  // decision 219: the delivered status is kept as recorded
            ++t[outcome];
            if (outcome == "differ" || outcome == "missing") clean = false;
            row["outcome"] = outcome;
            row["notes"] = notes;
            rows.push(row);
        }
        Json tj = Json::object();
        for (const auto& [k, v] : t) tj[k] = v;
        totals[c.profile] = tj;
    }

    Json fake;
    if (!o.fakeRun.empty()) {
        auto counts = runCounts(o.fakeRun);
        if (!counts.ok()) return counts.error();
        auto e = readText(pathFromUtf8(o.expected));
        if (!e.ok()) return e.error();
        auto ej = Json::parse(e.value());
        if (!ej.ok() || ej.value()["schema"].asString() != "mg.factory.parity.expected/1")
            return R::fail("factory.parity_run", o.expected + " is not an mg.factory.parity.expected/1 record");
        Json diffs = Json::array();
        const Json& want = ej.value()["counts"];
        const Json& got = counts.value();
        for (const auto& [k, v] : want.asObject()) {
            if (v.isObject()) {
                for (const auto& [k2, v2] : v.asObject())
                    if (got[k][k2].asInt(0) != v2.asInt())
                        diffs.push(JsonObject{{"field", k + "." + k2}, {"expected", v2}, {"actual", got[k][k2].asInt(0)}});
            } else if (got[k].asInt(-1) != v.asInt()) {
                diffs.push(JsonObject{{"field", k}, {"expected", v}, {"actual", got[k]}});
            }
        }
        if (got["real_records"].asInt() != 0) diffs.push(JsonObject{{"field", "real_records"}, {"expected", 0}, {"actual", got["real_records"]}});
        if (!diffs.asArray().empty()) clean = false;
        fake = JsonObject{{"counts", got}, {"differences", diffs}, {"expected_sha256", sha256Hex(e.value())}};
    }

    Json body = Json::object();
    body["schema"] = kParitySchema;
    body["rules"] = o.rules;
    Json build = thisBuild().toJson();
    build["binary_sha256"] = o.binarySha256.empty() ? Json() : Json(o.binarySha256);
    body["build"] = build;
    body["inputs"] = inputs;
    body["rows"] = rows;
    body["totals"] = totals;
    body["fake_run"] = fake;
    body["backend"] = o.fakeRun.empty() ? "none" : "mock";
    body["real_calls"] = fake.isNull() ? 0 : fake["counts"]["real_records"].asInt();
    body["clean"] = clean;
    body["sha256"] = sha256Hex(body.dump());
    if (auto w = writeTextAtomic(pathToUtf8(outFile), body.dump() + "\n", false); !w.ok()) return R::fail("factory.io", w.error().message);
    return ParityResult{body, clean};
}

}  // namespace mg::orch::factory
