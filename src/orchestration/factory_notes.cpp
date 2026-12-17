// MG-3663: per-song listening notes from the MG-3659 record. See include/midigenesis/orchestration/factory_notes.h.
#include "midigenesis/orchestration/factory_notes.h"

#include <cctype>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/orchestration/factory_record.h"

namespace mg::factory {
namespace fs = std::filesystem;
namespace {

using R = Result<std::string>;

// Fixed for mg.factory.notes/1 (spec Clarifications); a change is a new notes version.
const char* const kQuality[] = {"sounds good", "sounds great", "great",   "excellent", "amazing",   "beautiful", "catchy",
                                "masterpiece", "perfect",      "best",    "brilliant", "stunning", "awesome",   "fantastic"};

bool wordChar(char c) { return std::isalnum(static_cast<unsigned char>(c)) != 0 || c == '\''; }

std::string lower(std::string_view s) {
    std::string out(s);
    for (auto& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return out;
}

std::string readFile(const fs::path& p, bool& ok) {
    std::ifstream in(p, std::ios::binary);
    ok = static_cast<bool>(in);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

// "2026-12-17 16:05 EST" from a recorded UTC time.
std::string shownTime(const std::string& utc) {
    const auto est = estOf(utc);
    return est.size() < 16 ? std::string("(unknown time)") : est.substr(0, 10) + " " + est.substr(11, 5) + " EST";
}

std::string textOf(const Json& v) {
    if (v.isString()) return v.asString();
    if (v.isInt()) return std::to_string(v.asInt());
    if (v.isNull()) return {};
    return v.dump();
}

std::vector<std::string> strings(const Json& list) {
    std::vector<std::string> out;
    if (list.isArray())
        for (const auto& v : list.asArray())
            if (auto t = textOf(v); !t.empty()) out.push_back(t);
    return out;
}

std::string factsLine(const Json& f) {
    if (!f.isObject() || f.size() == 0) return "Facts: none recorded yet.";
    std::vector<std::string> parts;
    if (f["bars"].isInt()) parts.push_back(std::to_string(f["bars"].asInt()) + " bars");
    if (f["seconds"].isNumber()) {
        const auto sec = static_cast<long long>(f["seconds"].asDouble() + 0.5);
        const auto rest = sec % 60;
        parts.push_back("length " + std::to_string(sec / 60) + ":" + (rest < 10 ? "0" : "") + std::to_string(rest));
    }
    if (f["bpm"].isNumber()) parts.push_back("tempo " + (f["bpm"].isInt() ? std::to_string(f["bpm"].asInt()) : f["bpm"].dump()) + " bpm");
    if (f["metre"].isString()) parts.push_back("metre " + f["metre"].asString());
    if (f["feel"].isString()) parts.push_back("feel " + f["feel"].asString());
    if (f["lanes_used"].isInt())
        parts.push_back("lanes used " + std::to_string(f["lanes_used"].asInt()) +
                        (f["lanes_total"].isInt() ? " of " + std::to_string(f["lanes_total"].asInt()) : std::string()));
    if (parts.empty()) return "Facts: none recorded yet.";
    std::string line = "Facts (measured; guards, not quality): ";
    for (std::size_t i = 0; i < parts.size(); ++i) line += (i ? ", " : "") + parts[i];
    return line + ".";
}

void list(std::string& out, const char* title, const std::vector<std::string>& items) {
    if (items.empty()) return;
    out += title;
    out += "\n";
    for (const auto& i : items) out += "  - " + i + "\n";
}

}  // namespace

std::string qualityPhrase(std::string_view text) {
    const auto t = lower(text);
    for (const char* q : kQuality) {
        const std::string_view phrase(q);
        for (std::size_t at = t.find(phrase); at != std::string::npos; at = t.find(phrase, at + 1)) {
            const bool left = at == 0 || !wordChar(t[at - 1]);
            const bool right = at + phrase.size() >= t.size() || !wordChar(t[at + phrase.size()]);
            if (left && right) return std::string(phrase);
        }
    }
    return {};
}

Result<std::string> renderNotes(const std::string& dir) {
    const auto check = checkRecord(dir);
    if (!check.problems.empty())
        return R::fail("factory.notes_record", "the record has " + std::to_string(check.problems.size()) + " problems; first: " +
                                                   check.problems.front().code + ": " + check.problems.front().detail);
    if (check.state != "delivered" && check.state != "held")
        return R::fail("factory.notes_state", "notes are written for delivered or held songs; this song is " + check.state);
    bool ok = false;
    const auto headerText = readFile(fs::path(dir) / kRecordFile, ok);
    auto parsed = Json::parse(headerText);
    if (!ok || !parsed) return R::fail("factory.notes_record", "record.json is unreadable");
    const Json h = parsed.value();
    std::vector<Json> events;
    {
        std::ifstream in(fs::path(dir) / kEventsFile, std::ios::binary);
        for (std::string line; std::getline(in, line);)
            if (auto e = Json::parse(line)) events.push_back(e.value());
    }
    Json scores, state;
    std::vector<std::string> listened, overrides;
    for (const auto& e : events) {
        const auto kind = e["kind"].asString();
        if (kind == "step" && e["data"]["name"].asString() == "scores") scores = e["data"];
        else if (kind == "state") state = e["data"];
        else if (kind == "listen") {
            std::string l = shownTime(e["time"]["utc"].asString()) + " " + e["author"]["name"].asString() + ": " + e["data"]["text"].asString();
            if (e["data"]["where"].isString()) l += " (at " + e["data"]["where"].asString() + ")";
            listened.push_back(l);
        } else if (kind == "override")
            overrides.push_back(e["data"]["rule"].asString() + ": " + e["reason"].asString() + " (" + e["author"]["name"].asString() + ", " +
                                shownTime(e["time"]["utc"].asString()) + ")");
    }
    // Tool-written text only (a person's listening is their own judgement).
    std::vector<std::pair<std::string, std::string>> toolText;
    for (const char* k : {"remarks", "likeness", "readback"})
        for (const auto& s : strings(scores[k])) toolText.push_back({k, s});
    for (const auto& lf : scores["listen_for"].isArray() ? scores["listen_for"].asArray() : JsonArray{})
        toolText.push_back({"listen_for", textOf(lf["what"]) + " " + textOf(lf["where"])});
    for (const auto& [k, v] : scores["facts"].isObject() ? scores["facts"].asObject() : JsonObject{})
        toolText.push_back({"facts." + k, textOf(v)});
    for (const auto& [field, text] : toolText)
        if (auto q = qualityPhrase(text); !q.empty())
            return R::fail("factory.notes_quality", "tool-written " + field + " holds the quality phrase \"" + q + "\"");

    std::string out;
    if (check.state == "held") {
        const auto reasons = strings(state["reasons"]);
        std::string joined;
        for (std::size_t i = 0; i < reasons.size(); ++i) joined += (i ? "; " : "") + reasons[i];
        out += "HELD BACK: " + (joined.empty() ? std::string("(no reason recorded)") : joined) + "\n";
    }
    const auto title = h["brief"]["title"].isString() && !h["brief"]["title"].asString().empty() ? h["brief"]["title"].asString() : "(untitled)";
    out += "Song " + std::to_string(h["cell"].asInt()) + " of run " + h["run_id"].asString() + ": " + title + "\n";
    const Json& a = h["arm"];
    const auto effort = a["effort"].asString().empty() ? std::string("default") : a["effort"].asString();
    const auto created = h["created"]["utc"].asString();
    out += "Made by: " + a["label"].asString() + " (" + a["route"].asString() + ", model " + a["model"].asString() + ", effort " + effort +
           ") on " + (created.empty() ? std::string("(unknown date)") : shownTime(created).substr(0, 10)) + "\n";
    out += "Purpose: " + h["purpose"].asString() + (h["mock"].asBool() ? ", mock" : "") + "\n";
    if (listened.empty()) out += "Listening: not listened to yet.\n";
    else list(out, "Listening notes:", listened);
    out += factsLine(scores["facts"]) + "\n";
    std::vector<std::string> places;
    for (const auto& lf : scores["listen_for"].isArray() ? scores["listen_for"].asArray() : JsonArray{})
        if (lf["what"].isString()) places.push_back(lf["what"].asString() + (lf["where"].isString() ? ": " + lf["where"].asString() : ""));
    list(out, "Listen for:", places);
    const Json& v = h["prompt"]["variant"];
    if (v.isObject() && v["id"].isString() && v["id"].asString() != "none")
        out += "Twist: " + v["id"].asString() + (v["rule"].isString() ? " (rule " + v["rule"].asString() + ")" : "") + "\n";
    else out += "Twist: none\n";
    list(out, "Check remarks:", strings(scores["remarks"]));
    list(out, "Likeness remarks:", strings(scores["likeness"]));
    list(out, "Read-back of the brief:", strings(scores["readback"]));
    list(out, "Overrides:", overrides);
    out += "Record head: " + check.head + "\n";
    return out;
}

Result<std::string> writeNotes(const std::string& dir) {
    auto text = renderNotes(dir);
    if (!text) return text;
    const auto& t = text.value();
    if (auto st = midi::writeFileAtomic((fs::path(dir) / kNotesFile).string(), std::vector<std::uint8_t>(t.begin(), t.end())); !st)
        return R::fail("io.write", st.error().message);
    return sha256Hex(t);
}

Status checkNotes(const std::string& dir) {
    auto text = renderNotes(dir);
    if (!text) return Status::fail(text.error().code, text.error().message);
    std::error_code ec;
    if (!fs::exists(fs::path(dir) / kNotesFile, ec)) return Status::fail("factory.notes_missing", "notes.txt is missing; write it with factory notes write");
    bool ok = false;
    const auto disk = readFile(fs::path(dir) / kNotesFile, ok);
    if (!ok || disk != text.value())
        return Status::fail("factory.notes_stale", "notes.txt differs from the notes the record gives; never edit it by hand");
    return okStatus();
}

}  // namespace mg::factory
