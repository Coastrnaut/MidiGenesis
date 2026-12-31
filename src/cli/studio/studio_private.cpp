// MG-4341: `studio private list|add|remove|settle` (studio family mg.studio.cli/1): the private marks of a song on the command line.
// The marks are the ones of the window's panel "Private parts" and are changed through the same step of the song service, which records
// who did it. A session of an assistant may add a mark but neither remove nor settle one, nor open a copy to AI. Contract:
// specs/4303-mg-4303-private-marks/contracts/private-marks.md. Qt-free, offline.
#include <iostream>
#include <optional>
#include <string>
#include <vector>

#include "studio_core.h"

#include "midigenesis/ai/private_gate.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/section_place.h"
#include "midigenesis/workspace/cli_driver.h"
#include "midigenesis/workspace/consent_store.h"
#include "midigenesis/workspace/private_present.h"

namespace mg::studio {

namespace {

std::string str(const Json& params, const char* key) { return params[key].isString() ? params[key].asString() : std::string(); }
Error usage(const std::string& text) { return Error{"studio.usage.private", text}; }

std::string stateName(PrivateState s) {
    switch (s) {
        case PrivateState::None: return "none";
        case PrivateState::Some: return "parts";
        case PrivateState::Whole: return "whole_song";
        case PrivateState::Unsettled: return "unsettled";
        case PrivateState::Unreadable: break;
    }
    return "unreadable";
}

// The song a mark belongs to for the person: the newest version of the chosen branch, else of any branch that holds the mark.
Result<Json> marksJson(Invocation& inv) {
    auto head = inv.service.snapshot(inv.branch());
    if (!head.ok()) return Result<Json>(head.error());
    const Composition& c = head->envelope.score;
    const PrivateMarks present = inv.service.presentPrivateMarks().marks;
    Json out = Json::object();
    out["state"] = stateName(present.state);
    Json list = Json::array();
    for (const auto& m : present.marks) {
        Json j = Json::object();
        j["id"] = m.id;
        j["kind"] = privateMarkKindName(m.kind);
        Json tracks = Json::array();
        for (auto id : m.tracks) tracks.push(Json(static_cast<std::uint64_t>(id)));
        j["tracks"] = tracks;
        j["start"] = Json(static_cast<std::int64_t>(m.start));
        j["end"] = Json(static_cast<std::int64_t>(m.end));
        j["by"] = m.by;
        j["at"] = m.at;
        j["text"] = describePrivateMark(m, c);
        list.push(j);
    }
    out["marks"] = list;
    out["ai"] = ai::privateSendLine(present);
    return out;
}

Result<Json> cmdList(Invocation& inv) { return marksJson(inv); }

// What the person types at a real terminal; nullopt without one. An assistant's session never counts as a person.
std::optional<std::string> askPerson(const Invocation& inv, const std::string& question) {
    if (inv.host && inv.host->askPerson) return inv.host->askPerson(question);
    if (ws::detectedCliDriver() != ws::CliDriver::Person) return std::nullopt;
    std::cerr << question << std::flush;
    std::string line;
    if (!std::getline(std::cin, line)) return std::nullopt;
    return line;
}

// FR-003: only the person takes protection away. A dry run changes a copy that nobody keeps, so it asks nothing.
Result<ws::CliDriver> confirmedByPerson(const Invocation& inv, const std::string& what) {
    using R = Result<ws::CliDriver>;
    if (ws::detectedCliDriver() == ws::CliDriver::AgentSession) return R::fail("private.not_a_person", ws::kOnlyThePerson);
    if (inv.dryRun) return ws::CliDriver::Person;
    const auto typed = askPerson(inv, what + "\nType yes to do it: ");
    if (!typed) return R::fail("private.not_a_person", ws::kOnlyThePerson);
    std::string word = *typed;
    while (!word.empty() && (word.back() == '\r' || word.back() == ' ')) word.pop_back();
    if (word != "yes") return R::fail("private.confirm_required", "nothing was changed: the answer was not yes");
    return ws::CliDriver::Person;
}

Result<Json> change(Invocation& inv, const ws::PrivateMarksChange& step, const std::string& notice, ws::CliDriver driver = ws::detectedCliDriver()) {
    auto done = inv.service.changePrivateMarks(step, ws::Actor::cli(inv.allowLockOverride, driver));
    if (!done.ok()) return Result<Json>(done.error());
    auto out = marksJson(inv);
    if (!out.ok()) return out;
    Json j = std::move(out).take();
    if (!done->mark.empty()) j["mark"] = done->mark;
    if (!notice.empty()) j["notice"] = notice;
    return j;
}

Result<std::vector<StableId>> trackIds(const std::string& text) {
    std::vector<StableId> out;
    for (std::size_t at = 0; at <= text.size();) {
        const auto comma = std::min(text.find(',', at), text.size());
        const std::string one = text.substr(at, comma - at);
        if (one.empty() || one.size() > 18 || one.find_first_not_of("0123456789") != std::string::npos) return usage("--tracks must be track ids: ID,ID,...");
        out.push_back(static_cast<StableId>(std::stoull(one)));
        at = comma + 1;
    }
    return out;
}

Result<int> barNumber(const Json& params, const char* key, const char* option) {
    const std::string s = str(params, key);
    if (s.empty() || s.size() > 6 || s.find_first_not_of("0123456789") != std::string::npos) return usage(std::string(option) + " must be a whole number from 0");
    return std::stoi(s);
}

Result<Json> cmdAdd(Invocation& inv) {
    auto head = inv.service.snapshot(inv.branch());
    if (!head.ok()) return Result<Json>(head.error());
    const Composition& c = head->envelope.score;
    const std::string kind = str(inv.params, "kind"), tracks = str(inv.params, "tracks"), section = str(inv.params, "section");
    const bool bars = !str(inv.params, "start_bar").empty() || !str(inv.params, "end_bar").empty();
    PrivateMarkPlace place;
    // An option that the kind doesn't use is refused: a person who names more than is marked would rely on it.
    if (kind == "song") {
        if (!tracks.empty() || !section.empty() || bars) return Result<Json>(usage("--kind song marks the whole song and takes no further option"));
    } else if (kind == "track") {
        if (tracks.empty() || !section.empty() || bars) return Result<Json>(usage("--kind track needs --tracks ID,ID,... and nothing else"));
        place.kind = PrivateMarkKind::Track;
    } else if (kind == "section") {
        if (section.empty() || !tracks.empty() || bars) return Result<Json>(usage("--kind section needs --section LABEL and nothing else"));
        place.kind = PrivateMarkKind::Section;
        const auto at = findSection(c.sections, section);
        if (!at.ok()) return Result<Json>::fail("private.bad_mark", at.error().message);
        place.section = at.value();
    } else {
        if (!section.empty()) return Result<Json>(usage("--kind bars needs --start-bar A --end-bar B, and takes --tracks ID,ID,..."));
        place.kind = PrivateMarkKind::Bars;
        const auto a = barNumber(inv.params, "start_bar", "--start-bar"), b = barNumber(inv.params, "end_bar", "--end-bar");
        if (!a.ok()) return Result<Json>(a.error());
        if (!b.ok()) return Result<Json>(b.error());
        place.startBar = a.value();
        place.endBar = b.value();
    }
    if (!tracks.empty()) {
        auto ids = trackIds(tracks);
        if (!ids.ok()) return Result<Json>(ids.error());
        place.tracks = std::move(ids).take();
    }
    auto mark = privateMarkFor(c, place);
    if (!mark.ok()) return Result<Json>(mark.error());
    ws::PrivateMarksChange step;
    step.branch = inv.branch();
    step.add = std::move(mark).take();
    ws::EarlierSends sends = ws::earlierSends(inv.service.store(), inv.projectDir, pathToUtf8(ws::studioDataFolder()));
    sends.otherStudios = true;  // MG-5354: where a studio with --profile keeps its records isn't known here
    return change(inv, step, ws::privateMarkNotice(sends));
}

Result<Json> cmdRemove(Invocation& inv) {
    const std::string id = str(inv.params, "mark");
    auto head = inv.service.snapshot(inv.branch());
    if (!head.ok()) return Result<Json>(head.error());
    std::string what = "Remove the private mark " + id + "?";
    bool known = false;
    for (const auto& m : inv.service.presentPrivateMarks().marks.marks) {
        if (m.id != id) continue;
        known = true;
        what = privateRemovalText(m, head->envelope.score);
    }
    if (!inv.params["confirm_visible_to_ai"].asBool(false) && known)
        return Result<Json>::fail("private.confirm_required", what + " Nothing was changed; the person removes it under Edit > Private parts, or with "
                                                                     "--confirm-visible-to-ai and a typed yes at a terminal");
    const auto driver = confirmedByPerson(inv, what);
    if (!driver.ok()) return Result<Json>(driver.error());
    ws::PrivateMarksChange step;
    step.remove = {id};
    return change(inv, step, "", driver.value());
}

Result<Json> cmdSettle(Invocation& inv) {
    ws::PrivateMarksChange step;
    const bool opens = inv.params["open_to_ai"].asBool(false);
    const bool damaged = inv.service.presentPrivateMarks().marks.damagedHistory;
    const auto driver = confirmedByPerson(inv, opens && damaged ? "This opens the song to AI features and connected assistants, although a history record is damaged. That record and the private marks stay."
                                               : opens ? "This opens the restored copy to AI features and connected assistants; its own private marks stay."
                                                     : "This makes the whole song private under one new mark.");
    if (!driver.ok()) return Result<Json>(driver.error());
    if (opens) {
        step.openCopy = true;
        return change(inv, step, "", driver.value());  // "ai" says whether an AI gets it now: marks of its own stay
    }
    step.settle = true;
    auto out = change(inv, step, "The whole song is private now, under one mark.", driver.value());
    if (const auto now = inv.service.presentPrivateMarks().marks; out.ok() && now.state == PrivateState::Unreadable) {  // never "settled" while it stays closed
        Json j = std::move(out).take();
        j["notice"] = std::string(now.damagedHistory ? "The whole song has a private mark now. It is still closed to AI as well, because a history record is damaged."
                                                     : "The whole song has a private mark now. It is still closed to AI as well, because some private marks can't be read.");
        return j;
    }
    if (out.ok() && out.value()["marks"].asArray().size() > 1) {  // a closed copy keeps its own marks
        Json j = std::move(out).take();
        j["notice"] = std::string("The whole song is private now. The marks it had stay.");
        return j;
    }
    return out;
}

Json schemaOf(const std::string& text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

bool alwaysWrites(const Json&) { return true; }

const char* kBranch = R"js("branch": {"type": "string", "minLength": 1, "maxLength": 256, "description": "branch name or id, default main"})js";
const char* kOutput = R"js({"type": "object", "required": ["state", "marks", "ai"], "properties": {
    "state": {"type": "string", "description": "none, parts, whole_song, unsettled or unreadable"},
    "marks": {"type": "array", "items": {"type": "object", "required": ["id", "kind", "tracks", "start", "end", "by", "at", "text"], "properties": {
        "id": {"type": "string"}, "kind": {"type": "string"}, "tracks": {"type": "array", "items": {"type": "integer"}},
        "start": {"type": "integer"}, "end": {"type": "integer"}, "by": {"type": "string"}, "at": {"type": "string"}, "text": {"type": "string"}}}},
    "ai": {"type": "string", "description": "whether an AI feature gets this song"},
    "mark": {"type": "string", "description": "number of the new mark"}, "notice": {"type": "string"}}})js";

void add(Registry& r, std::string name, std::string summary, bool writes, Handler h, const std::string& params, std::vector<CatalogExample> examples) {
    CommandRow row{std::move(name), std::move(summary), writes ? std::function<bool(const Json&)>(alwaysWrites) : nullptr, false, {0, 1, 2, 3, 4, 5, 7}, std::move(h)};
    row.catalog.params = schemaOf(params);
    row.catalog.output = schemaOf(kOutput);
    row.catalog.sideEffect = writes ? "write" : "read";
    row.catalog.baseRevision = "none";
    row.catalog.examples = std::move(examples);
    if (row.name == "private remove") {
        row.flags = {"confirm-visible-to-ai"};
        row.valueOptions = {"mark"};
    }
    if (row.name == "private settle") row.flags = {"open-to-ai"};
    r.add(std::move(row));
}

}  // namespace

void addPrivateCommands(Registry& r) {
    const auto params = [](const char* required, const std::string& more) {
        return std::string("{\"type\": \"object\", \"additionalProperties\": false, ") + required + "\"properties\": {" + kBranch + more + "}}";
    };
    add(r, "private list", "the private marks of a song (track, bars, section or whole song) and whether AI features get it", false, cmdList, params("", ""),
        {{{"studio", "private", "list", "--input", "{song}", "--json"}, 0, "a song without marks: state none"}});
    add(r, "private add",
        "mark a part private: --kind song, --kind track --tracks IDS, --kind section --section LABEL, or --kind bars --start-bar A --end-bar B "
        "[--tracks IDS] (bars from 0, end not included); no AI feature gets a song with a mark",
        true, cmdAdd,
        params("\"required\": [\"kind\"], ", R"js(, "kind": {"type": "string", "enum": ["song", "track", "section", "bars"]},
            "tracks": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "track ids ID,ID,... (kind track; kind bars, default all)"},
            "section": {"type": "string", "minLength": 1, "maxLength": 256, "description": "section label (kind section)"},
            "start_bar": {"type": "string", "minLength": 1, "maxLength": 32, "description": "first bar, from 0 (kind bars)"},
            "end_bar": {"type": "string", "minLength": 1, "maxLength": 32, "description": "bar after the last one (kind bars)"})js"),
        {{{"studio", "private", "add", "--kind", "song", "--input", "{song}", "--dry-run", "--json"}, 0, "mark the whole song private (dry run on a copy)"}});
    add(r, "private remove",
        "remove a private mark (--mark ID, see studio private list); --confirm-visible-to-ai says that AI features may get the part again; "
        "asks for a typed yes at a terminal, refused without one",
        true, cmdRemove,
        params("\"required\": [\"mark\"], ", R"js(, "mark": {"type": "string", "minLength": 1, "maxLength": 32, "description": "number of the mark, pmN"},
            "confirm_visible_to_ai": {"type": "boolean", "description": "AI features may get the part again"})js"),
        {{{"studio", "private", "remove", "--mark", "pm1", "--confirm-visible-to-ai", "--input", "{song}", "--dry-run", "--json"}, 7,
          "a song without this mark refuses (private.no_mark) and writes nothing"}});
    add(r, "private settle", "settle marks that can't be read or lost their place: they become one mark on the whole song; --open-to-ai instead opens a restored copy "
        "that is closed to AI, and marks of its own stay; asks for a typed yes at a terminal, refused without one",
        true, cmdSettle,
        params("", R"js(, "open_to_ai": {"type": "boolean", "description": "open a restored copy that is closed to AI"})js"),
        {{{"studio", "private", "settle", "--input", "{song}", "--dry-run", "--json"}, 7, "a song without marks has nothing to settle (private.no_mark)"}});
}

}  // namespace mg::studio
