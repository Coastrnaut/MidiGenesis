// daw-support (MG-1091, CTest daw.support / daw.support_selftest; Round 8 F22-4, programme F27).
//
//   mg_repo_check daw-support --generate --summaries DIR [--export-version N]
//   mg_repo_check daw-support --check --summaries DIR --guide FILE --pack-list FILE [--pack-text FILE] [--export-version N]
//
// Contract: specs/1091-mg-1091-daw-qualification-support-claims/contracts/daw-support.md.
// Summaries: DIR/*.json, schema mg.daw.summary/1 (host, host_version, method scripted|manual, export_version 1..3, date,
// inputs [{name, sha256}], findings, edit_roundtrip agree|differ|not-run, unreadable [..], raw_bundle_sha256 or null), and
// DIR/SHA256SUMS ("<sha256>  <file>" per summary). The table has one row per host and export version (the newest summary
// wins) and a "not run" row for every host without a summary at the current export version (--export-version, default
// 3 = kSmfExportVersion). A row is passed only with 0 findings and, for a scripted run at the current version, an edit
// roundtrip that agrees.
// --check findings: table-drift (the guide's region between <!-- mg:daw-table begin --> and <!-- mg:daw-table end -->
// differs from --generate), unsupported-claim <file>:<line> (outside the region, a line naming a host together with
// supported/supports/works/qualified/compatible/tested, whole words, case ignored, while that host's current-version row
// is not passed, unless the line says "not run", "pending" or "failed"), stale-version (the compiled-in list or the pack
// text names another export version than the current one), summary-hash (a summary differs from SHA256SUMS or is not
// listed), pack-list-drift (the compiled-in host list, the line marked mg:daw-qualified in --pack-list, differs from the
// table's passed hosts at the current version). Exit 0 none, 1 findings, 2 unreadable input.
#include <algorithm>
#include <cctype>
#include <iostream>
#include <map>
#include <set>
#include <sstream>

#include "midigenesis/core/project.h"
#include "repo_check.h"

namespace mg::repo_check {
namespace {

const std::vector<std::string> kHosts = {"REAPER", "Ableton Live", "FL Studio", "Cubase", "Logic Pro"};
// Words that name a host in prose (whole words, case ignored) and the host they name.
const std::vector<std::pair<std::string, std::string>> kHostWords = {
    {"reaper", "REAPER"}, {"ableton", "Ableton Live"}, {"live", "Ableton Live"}, {"fl studio", "FL Studio"},
    {"cubase", "Cubase"}, {"logic", "Logic Pro"}};
const std::vector<std::string> kClaimWords = {"supported", "supports", "works", "qualified", "compatible", "tested"};
constexpr const char* kBegin = "<!-- mg:daw-table begin -->";
constexpr const char* kEnd = "<!-- mg:daw-table end -->";

struct Summary {
    std::string file, host, hostVersion, method, date, edit;
    int exportVersion = 0;
    long long findings = -1;
};

struct Row {
    std::string host, state, method = "-", hostVersion = "-", date = "-";
    int exportVersion = 0;
};

std::string lower(std::string s) {
    for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

// Whole-word search (letters and digits are word characters).
bool hasWord(const std::string& textLower, const std::string& word) {
    for (auto p = textLower.find(word); p != std::string::npos; p = textLower.find(word, p + 1)) {
        const bool before = p == 0 || !std::isalnum(static_cast<unsigned char>(textLower[p - 1]));
        const auto e = p + word.size();
        const bool after = e >= textLower.size() || !std::isalnum(static_cast<unsigned char>(textLower[e]));
        if (before && after) return true;
    }
    return false;
}

struct Loaded {
    std::vector<Summary> summaries;
    std::vector<std::string> findings;
    bool ok = true;
};

Loaded loadSummaries(const fs::path& dir) {
    Loaded l;
    std::map<std::string, std::string> sums;
    if (auto t = readText(dir / "SHA256SUMS")) {
        std::istringstream in(*t);
        for (std::string line; std::getline(in, line);) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            const auto sp = line.find("  ");
            if (sp != std::string::npos) sums[line.substr(sp + 2)] = line.substr(0, sp);
        }
    }
    std::error_code ec;
    std::vector<fs::path> files;
    for (const auto& e : fs::directory_iterator(dir, ec))
        if (e.is_regular_file() && e.path().extension() == ".json") files.push_back(e.path());
    if (ec) {
        l.ok = false;
        return l;
    }
    std::sort(files.begin(), files.end());
    for (const auto& f : files) {
        const std::string name = utf8(f.filename());
        const auto text = readText(f);
        std::string err;
        const auto j = readJson(f, &err);
        if (!text || !j || (*j)["schema"].asString() != "mg.daw.summary/1") {
            l.ok = false;
            std::cout << "daw_support: unreadable summary " << name << "\n";
            continue;
        }
        auto it = sums.find(name);
        if (it == sums.end() || it->second != sha256Hex(*text)) l.findings.push_back("summary-hash " + name);
        Summary s;
        s.file = name;
        s.host = (*j)["host"].asString();
        s.hostVersion = (*j)["host_version"].asString();
        s.method = (*j)["method"].asString();
        s.date = (*j)["date"].asString();
        s.edit = (*j)["edit_roundtrip"].asString();
        s.exportVersion = static_cast<int>((*j)["export_version"].asInt());
        s.findings = (*j)["findings"].asInt(-1);
        l.summaries.push_back(s);
    }
    return l;
}

std::vector<Row> table(const std::vector<Summary>& summaries, int current) {
    std::map<std::pair<std::string, int>, const Summary*> newest;
    for (const auto& s : summaries) {
        auto& slot = newest[{s.host, s.exportVersion}];
        if (!slot || s.date > slot->date || (s.date == slot->date && s.file > slot->file)) slot = &s;
    }
    std::vector<Row> rows;
    for (const auto& h : kHosts) {
        bool hasCurrent = false;
        for (const auto& [key, s] : newest) {
            if (key.first != h) continue;
            Row r;
            r.host = h;
            r.exportVersion = key.second;
            const bool editOk = !(s->method == "scripted" && key.second == current) || s->edit == "agree";
            r.state = s->findings == 0 && editOk ? "passed" : "failed";
            r.method = s->method;
            r.hostVersion = s->hostVersion;
            r.date = s->date;
            rows.push_back(r);
            hasCurrent = hasCurrent || key.second == current;
        }
        if (!hasCurrent) {
            Row r;
            r.host = h;
            r.exportVersion = current;
            r.state = "not run";
            rows.push_back(r);
        }
    }
    return rows;
}

std::string render(const std::vector<Row>& rows) {
    std::ostringstream o;
    o << "| Host | SMF export version | State | Method | Host version | Date |\n|---|---|---|---|---|---|\n";
    for (const auto& r : rows)
        o << "| " << r.host << " | " << r.exportVersion << " | " << r.state << " | " << r.method << " | " << r.hostVersion << " | " << r.date << " |\n";
    return o.str();
}

std::set<std::string> passedAt(const std::vector<Row>& rows, int v) {
    std::set<std::string> out;
    for (const auto& r : rows)
        if (r.exportVersion == v && r.state == "passed") out.insert(r.host);
    return out;
}

void claims(const std::string& text, const std::string& label, const std::set<std::string>& passed, bool skipRegion,
            std::vector<std::string>& findings) {
    std::istringstream in(text);
    bool inRegion = false;
    int n = 0;
    for (std::string line; std::getline(in, line);) {
        ++n;
        if (skipRegion && line.find(kBegin) != std::string::npos) inRegion = true;
        if (skipRegion && line.find(kEnd) != std::string::npos) {
            inRegion = false;
            continue;
        }
        if (inRegion) continue;
        const std::string l = lower(line);
        if (hasWord(l, "not run") || hasWord(l, "pending") || hasWord(l, "failed")) continue;
        bool claim = false;
        for (const auto& w : kClaimWords) claim = claim || hasWord(l, w);
        if (!claim) continue;
        for (const auto& [word, host] : kHostWords)
            if (hasWord(l, word) && !passed.count(host)) {
                findings.push_back("unsupported-claim " + label + ":" + std::to_string(n));
                break;
            }
    }
}

// The compiled-in list: the line holding "mg:daw-qualified", as `{N, {"Host", ...}}`.
bool packList(const std::string& text, int& version, std::set<std::string>& hosts) {
    std::istringstream in(text);
    for (std::string line; std::getline(in, line);) {
        if (line.find("mg:daw-qualified") == std::string::npos || line.find('{') == std::string::npos) continue;
        const auto b = line.find('{');
        try {
            version = std::stoi(line.substr(b + 1));
        } catch (...) {
            return false;
        }
        for (auto q = line.find('"', b); q != std::string::npos;) {
            const auto e = line.find('"', q + 1);
            if (e == std::string::npos) break;
            hosts.insert(line.substr(q + 1, e - q - 1));
            q = line.find('"', e + 1);
        }
        return true;
    }
    return false;
}

int supportMain(const Context& ctx) {
    bool generate = false, check = false;
    std::optional<fs::path> summaries, guide, list, packText;
    int current = 3;
    for (std::size_t i = 0; i < ctx.args.size(); ++i) {
        const std::string& a = ctx.args[i];
        auto next = [&]() -> std::optional<std::string> { return i + 1 < ctx.args.size() ? std::optional(ctx.args[++i]) : std::nullopt; };
        if (a == "--generate") generate = true;
        else if (a == "--check") check = true;
        else if (a == "--summaries") { if (auto v = next()) summaries = pathFromUtf8(*v); }
        else if (a == "--guide") { if (auto v = next()) guide = pathFromUtf8(*v); }
        else if (a == "--pack-list") { if (auto v = next()) list = pathFromUtf8(*v); }
        else if (a == "--pack-text") { if (auto v = next()) packText = pathFromUtf8(*v); }
        else if (a == "--export-version") { if (auto v = next()) current = std::atoi(v->c_str()); }
        else {
            std::cout << "daw_support: unknown argument " << a << "\n";
            return kExitError;
        }
    }
    if (generate == check || !summaries || (check && (!guide || !list))) {
        std::cout << "usage: mg_repo_check daw-support --generate --summaries DIR | --check --summaries DIR --guide FILE --pack-list FILE "
                     "[--pack-text FILE] [--export-version N]\n";
        return kExitError;
    }
    auto loaded = loadSummaries(*summaries);
    if (!loaded.ok) return kExitError;
    const auto rows = table(loaded.summaries, current);
    const std::string generated = render(rows);
    if (generate) {
        std::cout << generated;
        return kExitOk;
    }
    std::vector<std::string> findings = loaded.findings;
    const auto g = readText(*guide);
    const auto pl = readText(*list);
    if (!g || !pl) {
        std::cout << "daw_support: guide or pack list unreadable\n";
        return kExitError;
    }
    const auto b = g->find(kBegin), e = g->find(kEnd);
    if (b == std::string::npos || e == std::string::npos || e < b) {
        findings.push_back("table-drift (no mg:daw-table region in " + utf8(guide->filename()) + ")");
    } else {
        std::string region = g->substr(b + std::string(kBegin).size(), e - b - std::string(kBegin).size());
        region.erase(std::remove(region.begin(), region.end(), '\r'), region.end());
        while (!region.empty() && region.front() == '\n') region.erase(region.begin());
        if (region != generated) findings.push_back("table-drift " + utf8(guide->filename()));
    }
    const auto passed = passedAt(rows, current);
    claims(*g, utf8(guide->filename()), passed, true, findings);
    int listVersion = 0;
    std::set<std::string> listHosts;
    if (!packList(*pl, listVersion, listHosts)) {
        std::cout << "daw_support: no mg:daw-qualified line in " << utf8(list->filename()) << "\n";
        return kExitError;
    }
    if (listVersion != current) findings.push_back("stale-version compiled-in list names export version " + std::to_string(listVersion));
    if (listHosts != passed) findings.push_back("pack-list-drift");
    if (packText) {
        const auto pt = readText(*packText);
        if (!pt) return kExitError;
        claims(*pt, utf8(packText->filename()), passed, false, findings);
        if (pt->find("SMF export version " + std::to_string(current)) == std::string::npos)
            findings.push_back("stale-version " + utf8(packText->filename()));
    }
    std::cout << "daw_support: " << loaded.summaries.size() << " summaries, " << rows.size() << " rows, passed at version " << current << ": "
              << passed.size() << "\n";
    for (const auto& f : findings) std::cout << "FINDING " << f << "\n";
    if (!findings.empty()) return kExitDefects;
    std::cout << "daw_support: OK\n";
    return kExitOk;
}

void supportSelfTest(Cases& c, const Context& base) {
    auto summary = [](const std::string& host, int v, long long findings, const std::string& edit, const std::string& date = "2026-12-01") {
        return R"({"schema": "mg.daw.summary/1", "host": ")" + host + R"(", "host_version": "7.86", "method": "scripted", "export_version": )" +
               std::to_string(v) + R"(, "date": ")" + date + R"(", "inputs": [], "findings": )" + std::to_string(findings) +
               R"(, "edit_roundtrip": ")" + edit + R"(", "unreadable": [], "raw_bundle_sha256": null})" + "\n";
    };
    struct Setup {
        std::vector<std::pair<std::string, std::string>> files;
        std::string guideExtra, list = "const DawQualified kQualified{3, {}};  // mg:daw-qualified\n";
        std::string pack = "Qualified DAW hosts for SMF export version 3: none (REAPER: not run at this version).\n";
        bool badSum = false;
    };
    auto run = [&](const Setup& s, std::vector<std::string>* out = nullptr) {
        TempTree t("daw_support");
        std::string sums;
        for (const auto& [n, body] : s.files) {
            t.write("ev/" + n, body);
            sums += (s.badSum ? std::string(64, '0') : sha256Hex(body)) + "  " + n + "\n";
        }
        t.write("ev/SHA256SUMS", sums);
        Context gen = base;
        gen.args = {"--generate", "--summaries", utf8(t.root() / "ev")};
        const auto o = runCaptured(supportMain, gen);
        std::string tableText;
        for (const auto& l : o.lines) tableText += l + "\n";
        t.write("guide.md", std::string("# DAW\n\n") + kBegin + "\n" + tableText + kEnd + "\n\n" + s.guideExtra);
        t.write("list.cpp", s.list);
        t.write("pack.md", s.pack);
        Context ctx = base;
        ctx.args = {"--check", "--summaries", utf8(t.root() / "ev"), "--guide", utf8(t.root() / "guide.md"), "--pack-list",
                    utf8(t.root() / "list.cpp"), "--pack-text", utf8(t.root() / "pack.md")};
        if (out) *out = o.lines;
        return runCaptured(supportMain, ctx);
    };
    const std::vector<std::pair<std::string, std::string>> history = {{"reaper-20261201-v2.json", summary("REAPER", 2, 0, "not-run")}};
    {
        Setup s;
        s.files = history;
        s.guideExtra = "REAPER import was observed with export version 2; version 3 is not run.\nThe export works in every sequencer.\n";
        std::vector<std::string> lines;
        const auto o = run(s, &lines);
        c.expect("ok", o.exit == 0 && o.contains("daw_support: OK"), "history only: no claim, table equal");
        bool rows = false;
        for (const auto& l : lines) rows = rows || l == "| REAPER | 2 | passed | scripted | 7.86 | 2026-12-01 |";
        bool notRun = false;
        for (const auto& l : lines) notRun = notRun || l == "| REAPER | 3 | not run | - | - | - |";
        c.expect("rows", rows && notRun, "version 2 passed row and version 3 not-run row");
    }
    {
        Setup s;
        s.files = history;
        s.guideExtra = "REAPER is supported.\n";
        c.expect("unsupported-claim", run(s).contains("FINDING unsupported-claim guide.md:"), "claim without a passed current row");
        s.guideExtra = "Live is fully tested here.\n";
        c.expect("claim-live", run(s).contains("FINDING unsupported-claim guide.md:"), "Ableton Live claim");
        s.guideExtra = "REAPER support is pending; Cubase is not run.\n";
        c.expect("claim-pending", run(s).exit == 0, "pending and not run lines are no claim");
    }
    {
        Setup s;
        s.files = {{"reaper-20261216-v3.json", summary("REAPER", 3, 0, "agree")}};
        s.list = "const DawQualified kQualified{3, {\"REAPER\"}};  // mg:daw-qualified\n";
        s.guideExtra = "REAPER is tested with export version 3.\n";
        s.pack = "Qualified DAW hosts for SMF export version 3: REAPER.\n";
        c.expect("passed", run(s).exit == 0, "passed current row allows the claim and the compiled-in host");
        s.files = {{"reaper-20261216-v3.json", summary("REAPER", 3, 0, "differ")}};
        const auto o = run(s);
        c.expect("failed-edit", o.contains("FINDING pack-list-drift") && o.contains("FINDING unsupported-claim"), "failed edit roundtrip is not passed");
        s.files = {{"reaper-20261216-v3.json", summary("REAPER", 3, 2, "agree")}};
        c.expect("findings", run(s).contains("FINDING pack-list-drift"), "findings make the row failed");
    }
    {
        Setup s;
        s.files = history;
        s.list = "const DawQualified kQualified{2, {}};  // mg:daw-qualified\n";
        c.expect("stale-version", run(s).contains("FINDING stale-version compiled-in list"), "old export version in the list");
        s.list = "const DawQualified kQualified{3, {\"REAPER\"}};  // mg:daw-qualified\n";
        c.expect("pack-list-drift", run(s).contains("FINDING pack-list-drift"), "compiled-in host without a passed row");
    }
    {
        Setup s;
        s.files = history;
        s.badSum = true;
        c.expect("summary-hash", run(s).contains("FINDING summary-hash reaper-20261201-v2.json"), "summary differs from SHA256SUMS");
    }
    {  // table drift: a guide whose region was edited by hand
        TempTree t("daw_support_drift");
        t.write("ev/a.json", history[0].second);
        t.write("ev/SHA256SUMS", sha256Hex(history[0].second) + "  a.json\n");
        t.write("guide.md", std::string(kBegin) + "\n| REAPER | 3 | passed | scripted | 7.86 | 2026-12-01 |\n" + kEnd + "\n");
        t.write("list.cpp", "x{3, {}}; // mg:daw-qualified\n");
        Context ctx = base;
        ctx.args = {"--check", "--summaries", utf8(t.root() / "ev"), "--guide", utf8(t.root() / "guide.md"), "--pack-list", utf8(t.root() / "list.cpp")};
        c.expect("table-drift", runCaptured(supportMain, ctx).contains("FINDING table-drift guide.md"), "hand-edited table");
    }
}

}  // namespace

MG_REPO_CHECK(daw_support, "daw-support",
              "the DAW support table is generated from tracked summaries; no unsupported host claim in the guide or pack text (MG-1091)",
              supportMain, supportSelfTest);

}  // namespace mg::repo_check
