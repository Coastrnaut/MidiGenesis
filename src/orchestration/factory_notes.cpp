// MG-3663: per-song listening notes, generated from the record and never hand-edited
// (include/midigenesis/orchestration/factory_post.h).
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <map>
#include <set>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/mgl/chart_check.h"
#include "midigenesis/orchestration/factory_post.h"

namespace mg::orch::factory {

namespace {
namespace fs = std::filesystem;

std::string clock(double sec) {
    const long long s = static_cast<long long>(std::floor(sec + 1e-9));
    char b[32];
    std::snprintf(b, sizeof b, "%lld:%02lld", s / 60, s % 60);
    return b;
}
std::string lowerText(std::string s) {
    for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}
std::string datePart(const Json& e) {
    const std::string t = e["time_utc"].asString();
    return t.size() >= 10 ? t.substr(0, 10) : std::string("date unknown");
}
std::string authorName(const std::string& a) {
    const auto c = a.find(':');
    return c == std::string::npos ? a : a.substr(c + 1);
}
}  // namespace

std::vector<std::string> bannedWordsIn(const std::string& text) {
    std::vector<std::string> out;
    const std::string t = lowerText(text);
    for (const char* w : kBannedNoteWords) {
        const std::string word = w;
        for (std::size_t p = t.find(word); p != std::string::npos; p = t.find(word, p + 1)) {
            const bool a = p == 0 || !std::isalpha(static_cast<unsigned char>(t[p - 1]));
            const bool b = p + word.size() >= t.size() || !std::isalpha(static_cast<unsigned char>(t[p + word.size()]));
            if (a && b) {
                out.push_back(word);
                break;
            }
        }
    }
    return out;
}

Result<std::string> notesText(const std::string& songDir, const std::string& midiName) {
    using R = Result<std::string>;
    auto state = songState(songDir);
    if (!state.ok()) return state.error();
    const Json& st = state.value();
    if (st["state"].asString() == "empty") return R::fail("factory.notes.unbuilt", "the song has no attempt");
    const int attempt = static_cast<int>(st["attempt"].asInt());
    const fs::path adir = pathFromUtf8(songDir) / ("attempt-" + std::to_string(attempt));
    auto postText = readText(pathToUtf8(adir / "post.json"));
    if (!postText.ok()) return R::fail("factory.io", "cannot read post.json of attempt " + std::to_string(attempt));
    auto pj = Json::parse(postText.value());
    if (!pj.ok()) return R::fail("factory.io", "post.json is not JSON");
    const Json& rec = pj.value();
    if (!rec["built"].asBool()) return R::fail("factory.notes.unbuilt", "attempt " + std::to_string(attempt) + " has no built chart");
    auto chartText = readText(pathToUtf8(adir / "chart.mgchart"));
    if (!chartText.ok()) return R::fail("factory.io", "cannot read chart.mgchart");
    const auto dialect = chart::dialectFromName(rec["dialect"].asString());
    if (!dialect) return R::fail("factory.io", "post.json names no dialect");
    chart::ExpandOptions eo;
    eo.credit = "MG Chart";
    auto built = chart::compileChart(chartText.value(), *dialect, eo);
    if (!built.ok()) return R::fail("factory.notes.unbuilt", "the chart does not build: " + built.error().message);
    const auto& doc = built.value().doc;
    const Composition comp = chart::toComposition(built.value().song, doc);
    const auto& info = chart::dialectInfo(*dialect);
    const auto& tm = comp.timeMap;
    auto events = readEvents(songDir);
    if (!events.ok()) return events.error();

    // Lanes by code with their notes.
    std::map<std::string, const Track*> byCode;
    for (const auto& t : comp.tracks)
        for (const auto& l : info.lanes)
            if (l.trackName == t.name) byCode[l.code] = &t;
    auto laneName = [&](const std::string& code) {
        for (const auto& l : info.lanes)
            if (l.code == code) return l.trackName;
        return code;
    };
    // Sections with start bar, ticks and tracks playing.
    struct Sec { std::string name; int bar = 0, bars = 0; Tick a = 0, b = 0; int playing = 0; };
    std::vector<Sec> secs;
    int bar = 0;
    for (const auto& s : doc.sections) {
        Sec x;
        x.name = s.name;
        x.bar = bar;
        x.bars = s.bars;
        x.a = tm.barToTick(bar);
        x.b = tm.barToTick(bar + s.bars);
        for (const auto& [code, t] : byCode)
            if (std::any_of(t->notes.begin(), t->notes.end(), [&](const Note& n) { return n.start >= x.a && n.start < x.b; })) ++x.playing;
        secs.push_back(x);
        bar += s.bars;
    }
    auto at = [&](Tick t) { return clock(tm.tickToSeconds(t)); };

    const Json& judge = rec["judge"];
    const Json& facts = judge["facts"];
    std::vector<std::string> t;
    std::string title = rec["title"].asString();
    std::string kind = rec["kind"].asString(), date = "date unknown";
    for (const auto& e : events.value())
        if (e["kind"].asString() == "post" && e["attempt"].asInt() == attempt) date = datePart(e);
    t.push_back(title);
    t.push_back("Number " + rec["number"].asString() + ". Built by the MidiGenesis song factory, attempt " + std::to_string(attempt) + " (" + kind + "), " + date + ".");
    {
        std::string metres;
        std::set<std::string> seen;
        for (const auto& m : tm.meters()) {
            const std::string x = std::to_string(m.numerator) + "/" + std::to_string(m.denominator);
            if (seen.insert(x).second) metres += (metres.empty() ? "" : " and ") + x;
        }
        char line[256];
        std::snprintf(line, sizeof line, "%lld bars, %s long, %lld bpm, %s%s, %lld of %zu tracks used.", static_cast<long long>(facts["bars"].asInt()),
                      clock(facts["seconds"].asDouble()).c_str(), static_cast<long long>(std::llround(rec["tempo"].asDouble(120))), metres.c_str(),
                      facts.contains("tuning") ? (", " + facts["tuning"].asString()).c_str() : "", static_cast<long long>(facts["lanes"].asInt()), info.lanes.size());
        t.push_back(line);
    }
    bool listened = false;
    for (const auto& e : events.value())
        if (e["kind"].asString() == "listen") {
            listened = true;
            t.push_back("Listened to by " + authorName(e["author"].asString()) + " on " + datePart(e) + " (attempt " + std::to_string(e["attempt"].asInt()) + "): " + e["reason"].asString());
        }
    if (!listened) t.push_back("Nobody has listened to it yet: everything below is read from the notes.");

    // Listen for: places, then holes on purpose.
    t.push_back("");
    t.push_back("Listen for:");
    auto place = [&](const std::string& label, const Sec& s) { t.push_back("- " + label + " at " + at(s.a) + " (bar " + std::to_string(s.bar + 1) + ", " + s.name + ")"); };
    if (secs.size() > 1) {
        const auto bare = std::min_element(secs.begin() + 1, secs.end(), [](const Sec& a, const Sec& b) { return a.playing < b.playing; });
        place("the barest place (" + std::to_string(bare->playing) + " tracks)", *bare);
    }
    for (const auto& s : secs)
        if (lowerText(s.name).find("chorus") != std::string::npos) {
            place("the first chorus", s);
            break;
        }
    if (!secs.empty()) {
        const auto full = std::max_element(secs.begin(), secs.end(), [](const Sec& a, const Sec& b) { return a.playing < b.playing; });
        place("the fullest place (" + std::to_string(full->playing) + " tracks)", *full);
    }
    {
        static const std::vector<std::string> funkLead = {"LEAD", "HORN", "CLAV"}, indLead = {"LEAD", "SYNL", "GTL"};
        const auto& order = rec["dialect"].asString() == "industrial" ? indLead : funkLead;
        for (const auto& code : order) {
            auto it = byCode.find(code);
            if (it == byCode.end() || it->second->notes.empty()) continue;
            const auto top = std::max_element(it->second->notes.begin(), it->second->notes.end(), [](const Note& a, const Note& b) {
                return a.pitch < b.pitch || (a.pitch == b.pitch && a.start > b.start);
            });
            std::string sec;
            int b = 0;
            for (const auto& s : secs)
                if (top->start >= s.a && top->start < s.b) {
                    sec = s.name;
                    b = tm.tickToBar(top->start).bar + 1;
                }
            t.push_back("- the highest " + laneName(code) + " note at " + at(top->start) + " (bar " + std::to_string(b) + (sec.empty() ? "" : ", " + sec) + ")");
            break;
        }
    }
    std::vector<std::string> others;
    for (const auto& g : judge["guards"].asArray()) {
        const std::string v = g["verdict"].asString(), m = g["message"].asString();
        if (v == "pass" || m.empty()) continue;
        if (m.find("on purpose") != std::string::npos) t.push_back("- " + m);
        else others.push_back((v == "hold" ? "held: " : "") + m);
    }
    if (!others.empty()) {
        t.push_back("");
        t.push_back("Remarks of the automatic check:");
        for (const auto& x : others) t.push_back("- " + x);
    }
    t.push_back("");
    t.push_back("Groove read-back (triggers a listen, does not rank the song):");
    for (const auto& r : judge["readback"].asArray())
        t.push_back("- " + r["code"].asString() + ": " + r["message"].asString() + (r["verdict"].asString() == "pass" ? "" : "  <- listen here"));
    t.push_back("");
    t.push_back("Tracks:");
    {
        std::map<std::string, std::vector<std::string>> names;
        for (const auto& l : info.lanes) {
            const std::string role = facts["roles"][l.code].asString();
            if (role.empty()) continue;
            if (role.rfind("deliberate double", 0) == 0) names["deliberate double"].push_back(l.trackName + " (" + role.substr(std::string("deliberate ").size()) + ")");
            else names[role].push_back(l.trackName);
        }
        for (const char* k : {"own part", "split of the drum kit", "deliberate double", "empty"}) {
            auto it = names.find(k);
            if (it == names.end()) continue;
            std::string line = "- " + std::string(k) + ": ";
            for (std::size_t i = 0; i < it->second.size(); ++i) line += (i ? ", " : "") + it->second[i];
            t.push_back(line);
        }
    }
    t.push_back("");
    t.push_back("Sections:");
    for (const auto& s : secs)
        t.push_back("- " + s.name + " at " + at(s.a) + ", " + std::to_string(s.bars) + " bars (" + std::to_string(s.playing) + " tracks)");
    // Likeness: holds of the attempt and the exemptions recorded for it.
    std::vector<std::string> like;
    for (const auto& r : rec["reasons"].asArray())
        if (r["code"].asString().rfind("factory.likeness.", 0) == 0) like.push_back(r["message"].asString());
    for (const auto& e : events.value())
        if (e["kind"].asString() == "override" && e["attempt"].asInt() == attempt && e["rule"].asString().rfind("factory.likeness.", 0) == 0)
            like.push_back("likeness exemption by " + authorName(e["author"].asString()) + ": " + e["reason"].asString());
    if (!like.empty()) {
        t.push_back("");
        t.push_back("Likeness:");
        for (const auto& x : like) t.push_back("- " + x);
    }
    t.push_back("");
    const std::string mid = midiName.empty() ? std::string("The .mid") : "\"" + midiName + "\"";
    t.push_back(mid + " has " + std::to_string(info.lanes.size()) + " named tracks in a fixed order for the " + rec["dialect"].asString() +
                " kit, silent where a chair does not play. It holds no sound choices; an ordinary player plays it as plain piano.");
    t.push_back("source.txt is the exact chart the .mid was built from. post.json is the factory's record of this attempt; delivery.json lists the sha256 of every delivered file.");
    if (rec["inputs"].contains("pin:prompt")) t.push_back("prompt.txt is the request the song came from.");

    std::string text;
    if (st["state"].asString() == "held") {
        std::string why;
        for (const auto& r : st["reasons"].asArray()) why += (why.empty() ? "" : "; ") + r["code"].asString() + " (" + r["message"].asString() + ")";
        text = "HELD BACK: " + why + "\n\n";
    }
    for (const auto& line : t) text += line + "\n";
    if (st["state"].asString() == "held" && rec.contains("check") && rec["check"]["errors"].asInt() > 0) {
        const auto check = chart::checkChart(chartText.value(), *dialect);
        text += "\nLines that could not be read:\n";
        for (const auto& d : check.findings)
            if (d.severity == chart::Severity::Error) text += d.code + ": " + d.text() + "\n";
    }
    return text;
}

}  // namespace mg::orch::factory
