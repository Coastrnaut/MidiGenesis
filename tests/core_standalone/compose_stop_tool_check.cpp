// The tool song.compose_draft stopped part-way (MG-3028 FR-006, MG-3020 FR-007) and the host's read-ahead for a cancel.
//   input   the messages of a client: other messages keep their order while a cancel is looked for, a half line waits for its
//           rest, another request's cancel and a cancel with another kind of id change nothing, a message that is too long is
//           still named in its turn, the end of the input ends the reading once
//   cancel  the client cancels between two parts: the answer names the draft and every missing part, no part is asked for after
//           the cancel, the finished notes are in the draft and main is unchanged; planted answers that hide the cancel are refused
//   whole   nobody cancels: every part is accepted and the answer has no field of a stop
//   limit   time_limit_seconds stops the compose
// Offline, in memory.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <deque>
#include <optional>
#include <set>
#include <string>

#include "midigenesis/mcp/line_input.h"
#include "midigenesis/mcp/protocol.h"
#include "midigenesis/mcp/server.h"
#include "midigenesis/mcp/song_workspace.h"
#include "midigenesis/workspace/service.h"

namespace {
using namespace mg;
int failures = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    ++failures;
    std::printf("FAIL %s\n", what.c_str());
}

// A client that has written `pieces` so far, one piece per read.
struct Pipe {
    std::deque<std::string> pieces;
    int blocked = 0;  // reads that found nothing: a real pipe would wait
    mcp::LineInput input() {
        return mcp::LineInput(
            [this](char* to, std::size_t room) -> long {
                if (pieces.empty()) {
                    ++blocked;
                    return 0;
                }
                const std::size_t n = std::min(room, pieces.front().size());
                std::memcpy(to, pieces.front().data(), n);
                pieces.front().erase(0, n);
                if (pieces.front().empty()) pieces.pop_front();
                return static_cast<long>(n);
            },
            [this] { return !pieces.empty(); });
    }
};
std::string cancelOf(const std::string& id) {
    return R"({"jsonrpc":"2.0","method":"notifications/cancelled","params":{"requestId":)" + id + "}}";
}

void inputMode() {
    Pipe p;
    p.pieces = {"first\nsec"};
    auto in = p.input();
    check(in.next()->text == "first", "the first message");
    check(!in.cancelAsked(Json(7)) && p.blocked == 0, "nothing has arrived: no cancel, and no waiting");
    p.pieces = {"ond\n" + cancelOf("8") + "\n", cancelOf("\"7\"") + "\nthird\n"};
    check(!in.cancelAsked(Json(7)), "a cancel of request 8 and of a request named \"7\" is none of request 7");
    const std::string mine = cancelOf("7");
    p.pieces = {mine.substr(0, 30)};
    check(!in.cancelAsked(Json(7)), "half a message is no message");
    p.pieces = {mine.substr(30) + "\r\n", "fourth"};
    check(in.cancelAsked(Json(7)) && in.cancelAsked(Json(7)), "the cancel of request 7 is seen, and still is when asked again");
    check(in.cancelAsked(Json("7")), "and the one of the request named \"7\"");
    std::string order;
    while (auto line = in.next()) order += line->text + "|";
    check(order == "second|" + cancelOf("8") + "|" + cancelOf("\"7\"") + "|third|" + mine + "\r|fourth|", "every message comes once, in its order: " + order);
    check(!in.next() && p.blocked == 1, "the end is read once");

    // A message about a cancel that is none: the words in a text, a request, no JSON.
    p = {};
    p.pieces = {R"({"jsonrpc":"2.0","id":1,"method":"tools/call","params":{"requestId":7,"text":"notifications/cancelled"}})" "\nnotifications/cancelled 7\n"};
    auto words = p.input();
    check(!words.cancelAsked(Json(7)), "only the notification cancels");

    p = {};
    p.pieces = {std::string(mcp::kMaxMessageBytes + 2, 'x'), "xx\nafter\n"};
    auto big = p.input();
    check(!big.cancelAsked(Json(7)), "a message that is too long is no cancel");
    const auto tooLong = big.next();
    check(tooLong && tooLong->tooLong && tooLong->text.empty(), "it is named in its turn");
    const auto after = big.next();
    check(after && !after->tooLong && after->text == "after", "and the next message is whole");

    // A client that writes on and on does not fill the memory: reading ahead ends, nothing is lost.
    p = {};
    for (int i = 0; i < 6000; ++i) p.pieces.push_back(std::string(1023, 'a') + "\n");
    auto flood = p.input();
    for (int i = 0; i < 100; ++i) check(!flood.cancelAsked(Json(7)), "no cancel");
    check(!p.pieces.empty(), "reading ahead has an end");
    int lines = 0;
    while (flood.next()) ++lines;
    check(lines == 6000, "and all messages are there: " + std::to_string(lines));
}

struct Host {
    ws::MemoryWorkspaceStore store;
    ws::WorkspaceService svc = ws::WorkspaceService::create(store, "song").take();
    int asked = 0, cancelAt = 0;  // the cancel is there from this question on; 0: never
    std::set<std::string> ids;
    std::optional<mcp::McpServer> server;
    Host() {
        mcp::ToolRegistry r;
        mcp::registerSongWorkspaceTools(r);
        mcp::ServerOptions o;
        o.songWorkspace = &svc;
        (void)o.permissions.grantFromLaunch("candidate.write");
        o.cancelAsked = [this](const Json& id) {
            ids.insert(id.dump());
            ++asked;
            return cancelAt > 0 && asked >= cancelAt;
        };
        server.emplace(std::move(r), std::move(o));
    }
    Json compose(Json args) {
        Json params(JsonObject{{"name", Json("song.compose_draft")},
                               {"arguments", std::move(args)},
                               {"_meta", Json(JsonObject{{mcp::kMetaProtocolVersion, Json(mcp::kModernRevision)}, {mcp::kMetaClientCapabilities, Json::object()}})}});
        return *server->handle(Json(JsonObject{{"jsonrpc", Json("2.0")}, {"id", Json("song-7")}, {"method", Json("tools/call")}, {"params", std::move(params)}}));
    }
};
Json song(const char* form) {
    return Json(JsonObject{{"preset", Json("progressive_trance")}, {"form", Json(form)}, {"seed", Json(11)}, {"critique_rounds", Json(1)}});
}
std::size_t inState(const Json& answer, const std::string& state, const std::string& reason = {}) {
    std::size_t n = 0;
    for (const auto& w : answer["windows"].asArray())
        if (!w["nothing_planned"].asBool()) n += w["attempt_state"].asString() == state && w["not_sent_reason"].asString() == reason;
    return n;
}
// MG-3020: a window whose track rests in those bars has nothing to write; it is counted apart from the parts.
std::size_t resting(const Json& answer) {
    std::size_t n = 0;
    for (const auto& w : answer["windows"].asArray()) n += w["nothing_planned"].asBool();
    return n;
}
std::size_t count(const std::string& text, const std::string& part) {
    std::size_t n = 0;
    for (auto at = text.find(part); at != std::string::npos; at = text.find(part, at + 1)) ++n;
    return n;
}

// What an answer after a cancel must say; else what is wrong.
std::string cancelAnswerFault(const Json& a) {
    const std::string note = a["note"].asString();
    if (!a["cancelled"].asBool(false)) return "it doesn't say that it was cancelled";
    if (a["complete"].asBool(true) || a["outcome"].asString() != "paused") return "it reads as complete";
    const std::size_t missing = a["missing_parts"].asArray().size();
    if (missing == 0 || inState(a, "never_attempted", "cancel") != missing) return "the parts that were not written aren't all named as never attempted";
    if (count(note, "\nnever attempted: ") != missing) return "the text doesn't have one line for each of them";
    if (note.find("it was cancelled") == std::string::npos) return "the text doesn't say that it was cancelled";
    // The last section that is whole, from the tool's own list of sections, in the record and in the text.
    int last = -1;
    const auto& sections = a["sections"].asArray();
    for (std::size_t i = 0; i < sections.size(); ++i)
        if (sections[i]["paused"].asInt() == 0 && sections[i]["failed"].asInt() == 0) last = static_cast<int>(i);
    if (last < 0) {
        if (!a["cancel_stop"].contains("last_complete_section") || !a["cancel_stop"]["last_complete_section"].isNull()) return "the record names a section that isn't whole";
        if (note.find("\nNo section is complete yet.\n") == std::string::npos) return "the text doesn't say that no section is whole";
    } else {
        const Json& s = sections[static_cast<std::size_t>(last)];
        if (a["cancel_stop"]["last_complete_section"].asInt(-1) != last) return "the record doesn't name the last whole section";
        if (note.find("\nThe last complete section is number " + std::to_string(last + 1) + ", " + s["label"].asString() + " (bars " + std::to_string(s["from_bar"].asInt()) +
                      "-" + std::to_string(s["to_bar"].asInt()) + ").\n") == std::string::npos)
            return "the text doesn't name the last whole section";
    }
    if (a["proposal_branch"].asString().empty() || a["proposal_branch"].asString() == "main") return "it names no draft";
    return {};
}

void cancelMode() {
    Host h;
    h.cancelAt = 6;
    const auto before = h.svc.snapshot("main").take().revision.id;
    const Json r = h.compose(song("A:8,B:8"));
    check(!r.contains("error") && !r["result"]["isError"].asBool(false), "the cancelled call has an answer: " + r.dump().substr(0, 400));
    const Json a = r["result"]["structuredContent"];
    check(cancelAnswerFault(a).empty(), cancelAnswerFault(a) + ": " + a.dump().substr(0, 1200));
    check(h.asked == h.cancelAt, "after the yes the cancel isn't asked for again, so no part was started: " + std::to_string(h.asked));
    check(h.ids == std::set<std::string>{"\"song-7\""}, "the running request's own id is asked for");
    check(inState(a, "accepted") > 0 && inState(a, "attempted") == 0, "the parts before the cancel are accepted, none was tried in vain");
    check(a["critique_stop"].asString() == "skipped_cancel", "no review ran");
    const auto draft = h.svc.snapshot(a["proposal_branch"].asString());
    std::size_t notes = 0;
    if (draft.ok())
        for (const auto& t : draft->envelope.score.tracks) notes += t.notes.size();
    check(draft.ok() && notes > 0 && static_cast<std::int64_t>(notes) == a["notes"].asInt(), "the finished notes are in the draft: " + std::to_string(notes));
    check(h.svc.snapshot("main").take().revision.id == before, "main is unchanged");

    // Only the last part is left: a section is whole, and the answer names it.
    const std::size_t parts = a["windows"].asArray().size();
    {
        Json b;
        for (int at = static_cast<int>(parts); at > 6 && b["missing_parts"].asArray().empty(); --at) {  // a part with nothing to write is never missing
            Host late;
            late.cancelAt = at;
            b = late.compose(song("A:8,B:8"))["result"]["structuredContent"];
        }
        check(cancelAnswerFault(b).empty(), cancelAnswerFault(b) + ": " + b.dump().substr(0, 1200));
        check(b["missing_parts"].asArray().size() == 1 && b["cancel_stop"]["last_complete_section"].isNumber(), "one part is missing and one section is whole");
    }
    // During the review: the song is whole, and the answer says that it was cancelled.
    {
        Host review;
        review.cancelAt = static_cast<int>(parts) + 2;
        const Json b = review.compose(song("A:8,B:8"))["result"]["structuredContent"];
        const std::string text = b["note"].asString();
        check(b["cancelled"].asBool(false) && b["complete"].asBool(false) && !b.contains("cancel_stop"), "a whole song whose review was cancelled: " + b.dump().substr(0, 600));
        check(b["critique_stop"].asString() == "cancelled" && review.asked == review.cancelAt, "the review was cancelled before its round");
        check(text.rfind("the compose was cancelled during the review", 0) == 0 && text.find("revised by the critique rounds") == std::string::npos, "the text begins with it: " + text);
    }

    // Planted answers: each hides the cancel in one way.
    Json complete = a, unsaid = a, attempted = a, hidden = a;
    complete["complete"] = true;
    unsaid["cancelled"] = false;
    JsonArray windows = a["windows"].asArray();
    for (auto& w : windows)
        if (w["attempt_state"].asString() == "never_attempted") {
            w["attempt_state"] = "attempted";
            break;
        }
    attempted["windows"] = Json(std::move(windows));
    std::string note = a["note"].asString();
    if (const auto at = note.find("\nnever attempted: "); at != std::string::npos) note.erase(at, note.find('\n', at + 1) - at);
    hidden["note"] = note;
    Json wrongSection = a, noSection = a;
    wrongSection["cancel_stop"]["last_complete_section"] = 1;
    noSection.mutObject().erase("cancel_stop");
    for (const Json& planted : {complete, unsaid, attempted, hidden, wrongSection, noSection}) check(!cancelAnswerFault(planted).empty(), "a planted answer is refused");
}

void wholeMode() {
    Host h;
    const Json r = h.compose(song("A:8,B:8"));
    const Json a = r["result"]["structuredContent"];
    check(a["complete"].asBool(false) && a["outcome"].asString() == "complete", "the song is complete: " + r.dump().substr(0, 400));
    check(!a.contains("cancelled") && !a.contains("time_stop"), "no field of a stop");
    check(!a["windows"].asArray().empty() && inState(a, "accepted") + resting(a) == a["windows"].asArray().size(), "every part is accepted");
    for (const auto& w : a["windows"].asArray()) check(w["source_response"]["source"].asString() == "offline_engine", "its source is the offline engine");
    check(h.asked > 2, "the cancel is asked for before the parts: " + std::to_string(h.asked));
    check(count(a["note"].asString(), "attempted: ") == 0, "no line about a part that is there");
}

void limitMode() {
    for (const Json& bad : {Json(0), Json(604801), Json("5")}) {
        Host h;
        Json args = song("A:8,B:8");
        args["time_limit_seconds"] = bad;
        const Json r = h.compose(std::move(args));
        check(r.contains("error") || r["result"]["isError"].asBool(false), "a limit of " + bad.dump() + " is refused");
    }
    Json r, a;
    std::string form = "A:32,B:32,C:32,D:32";  // a longer song each time until one second isn't enough
    for (int i = 0; i < 5; ++i, form += "," + form) {  // up to 2048 bars, the longest song
        Host h;
        Json args = song(form.c_str());
        args["time_limit_seconds"] = 1;
        r = h.compose(std::move(args));
        a = r["result"]["structuredContent"];
        if (!a["complete"].asBool(false)) break;
        check(!a.contains("time_stop"), "a whole song has no time stop");
    }
    const std::size_t missing = a["missing_parts"].asArray().size();
    check(a["time_stop"].asBool(false) && missing > 0, "the time limit stopped it: " + r.dump().substr(0, 400));
    check(inState(a, "never_attempted", "time_stop") == missing && inState(a, "attempted") == 0, "every missing part was never attempted, because of the time limit");
    check(count(a["note"].asString(), ": the time limit was reached") == missing, "the text has a line for each");
}
}  // namespace

MG_TEST_MAIN_ARGS(compose_stop_tool_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "input") inputMode();
    else if (mode == "cancel") cancelMode();
    else if (mode == "whole") wholeMode();
    else if (mode == "limit") limitMode();
    else {
        std::printf("usage: compose_stop_tool_check input|cancel|whole|limit\n");
        return 2;
    }
    if (failures == 0) std::printf("compose_stop_tool_check: OK %s\n", mode.c_str());
    return failures == 0 ? 0 : 1;
}
