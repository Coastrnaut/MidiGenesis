// MG-3825 `studio album bible` and `studio album opinion` with mock and replay receivers only: the announcement, its approval code, the one
// call, the replies that are not used and the opinions beside the album. No network, no real model, 0 USD. Fault injection: an opinion that
// changes the bible, and a refused reply that changes the album.
#include "mg_test_main.h"

#include <algorithm>

#include "midigenesis/ai/audit.h"
#include "midigenesis/workspace/album_bible_call.h"
#include "reports_common.h"

using namespace reports;
using namespace mg;

namespace {

const char* const kGood =
    R"({"bible":{"motifs":[{"name":"SIGNAL","mgl":"MOTIF C4 E4 G4 F4; RHYTHM 1/4 1/4 1/4 1/4"}],"harmonic_signature":"i-VI-III-VII",)"
    R"("palette":[{"part":"lead","program":81}],"tempo_band":{"min":90,"max":130},"keys":["A minor","C major"]}})";

struct Bench {
    fs::path dir;
    Song song{firstSong()};

    static Composition firstSong() {
        Composition c;
        c.title = "Bench";
        addTrack(c, "Lead", TrackRole::Lead);
        play(c, 0, 1, 2, 4, 60);
        return c;
    }

    explicit Bench(const fs::path& where) : dir(where) {
        album::Album a;
        a.title = "Bench Album";
        a.albumConcept = "One night in a harbour";
        a.bible.keys = {"C major"};
        a.bible.motifs = {{"SIGNAL", "MOTIF C4 E4 G4; RHYTHM 1/4 1/4 1/4"}};
        album::Track t;
        t.id = "secret-id";
        t.title = "Hidden Song Name";
        t.key = "C major";
        t.motif = "SIGNAL";
        a.tracks = {t};
        auto svc = song.service();
        EXPECT(ws::AlbumService(svc).commit(a, "", "first", ws::Actor::user()).ok(), "the album is stored");
        for (const char* scope : {"mock", "replay"}) EXPECT(song.studio({"consent", "record", "--scope", scope, "--i-agree"}).code == 0, "consent is recorded");
        EXPECT(song.studio({"budget", "set", "--session", "studio", "--max-requests", "100"}).code == 0, "a budget is open");
    }

    // A mock script with one reply, or one fault instead of it.
    std::string mock(const std::string& name, const std::string& reply, const std::string& fault = "") {
        Json text = Json::object(), replies = Json::array(), authored = Json::object(), script = Json::object();
        text["text"] = reply;
        replies.push(text);
        authored["format"] = "mg.authored_replies";
        authored["version"] = 1;
        authored["replies"] = replies;
        script["format"] = "mg.mock_script";
        script["version"] = 1;
        script["name"] = name;
        script["replies"] = authored;
        if (!fault.empty()) script["faults"] = Json::parse(R"({"format":"mg.fault_schedule","version":1,"id":"f","faults":[{"call":1,"fault":")" + fault + R"("}]})").value();
        return file(name + ".mock.json", script.dump(), "mock:");
    }
    std::string file(const std::string& name, const std::string& text, const std::string& kind) {
        std::ofstream(dir / name, std::ios::binary) << text;
        return kind + (dir / name).generic_string();
    }

    std::vector<ws::AlbumRevision> revisions() {
        auto svc = song.service();
        return ws::AlbumService(svc).history().value();
    }
    // Every album revision as stored, in one text.
    std::string albumBytes() {
        std::string all;
        for (const ws::AlbumRevision& r : revisions()) all += r.token() + " " + album::canonicalAlbum(r.album) + "\n";
        return all;
    }
    int calls() {
        const Answer r = song.studio({"budget", "show", "--session", "studio"});
        int n = 0;
        for (const auto& [state, count] : r.result()["sessions"].asArray().at(0)["attempts"].asObject()) n += static_cast<int>(count.asInt());
        return n;
    }

    Answer ask(const std::string& command, const std::string& receiver, const std::string& prompt, const std::string& approval = "", std::vector<std::string> more = {}) {
        std::vector<std::string> args{"album", command, "--provider", receiver, "--prompt", prompt};
        if (!approval.empty()) args.insert(args.end(), {"--approval", approval});
        args.insert(args.end(), more.begin(), more.end());
        return song.studio(args);
    }
    // Announce, then approve exactly that.
    Answer approved(const std::string& command, const std::string& receiver, const std::string& prompt) {
        const Answer first = ask(command, receiver, prompt);
        EXPECT(first.code == 0 && first.result()["outcome"].asString() == "announced", "announced: " + first.text());
        return ask(command, receiver, prompt, first.result()["approval"].asString());
    }
};

void bible(const fs::path& dir) {
    Bench b(dir);
    const std::string good = b.mock("good", kGood), before = b.albumBytes();
    const std::size_t events = b.song.events();

    // The announcement shows all that would be sent, and sends and stores nothing.
    const Answer shown = b.ask("bible", good, "darker, please");
    const std::string text = shown.result()["text"].asString(), code = shown.result()["approval"].asString();
    EXPECT(shown.code == 0 && shown.result()["outcome"].asString() == "announced" && code.size() == 64, "announced: " + shown.text());
    for (const char* part : {"Bench Album", "One night in a harbour", "MOTIF C4 E4 G4", "darker, please"}) EXPECT(text.find(part) != std::string::npos, std::string("the text holds ") + part);
    for (const char* part : {"Hidden Song Name", "secret-id", ".mock.json"}) EXPECT(text.find(part) == std::string::npos, std::string("the text does not hold ") + part);
    EXPECT(shown.result()["receiver"]["is_mock"].asBool() && shown.result()["receiver"]["name"].asString() == "good" && shown.result()["max_tokens"].asInt() == 4096, "receiver and limit");
    EXPECT(b.song.events() == events && b.calls() == 0, "nothing is sent or stored by the announcement");

    // A code fits its own text, receiver, limit and command only.
    const std::string other = b.mock("other", kGood);
    const std::vector<Answer> misfits{b.ask("bible", good, "darker, please", std::string(64, '0')), b.ask("bible", good, "brighter, please", code),
                                      b.ask("bible", other, "darker, please", code), b.ask("bible", good, "darker, please", code, {"--max-tokens", "100"}),
                                      b.ask("opinion", good, "darker, please", code)};
    for (const Answer& r : misfits) EXPECT(r.code == 7 && r.error() == "studio.refused.approval", "another code is refused: " + r.text());
    EXPECT(b.calls() == 0 && b.albumBytes() == before, "nothing was sent");
    EXPECT(b.ask("bible", good, "darker, please", code, {"--dry-run"}).result()["outcome"].asString() == "would_send" && b.calls() == 0, "a trial run sends nothing");

    // The approved call.
    const Answer done = b.ask("bible", good, "darker, please", code);
    EXPECT(done.code == 0 && done.result()["outcome"].asString() == "stored", "stored: " + done.text());
    const auto all = b.revisions();
    EXPECT(b.calls() == 1 && all.size() == 2, "one call, one new revision");
    if (all.size() != 2) return;
    EXPECT(album::albumToJson(all[1].album)["bible"] == Json::parse(kGood).value()["bible"], "the bible of the reply");
    album::Album expected = all[0].album;
    expected.bible = all[1].album.bible;
    EXPECT(all[1].album == expected, "nothing but the bible changed");
    const Json& call = done.result()["call"];
    EXPECT(call["is_mock"].asBool() && !call["live"].asBool() && call["provider_calls"].asInt() == 1 && call["transport_attempts"].asInt() == 0 && !call["resent"].asBool(), "one mock call, no network");
    EXPECT(b.ask("bible", good, "darker, please", code).error() == "studio.refused.approval" && b.calls() == 1, "the code is used up");
    const Answer same = b.approved("bible", good, "darker, please");
    EXPECT(same.code == 0 && same.result()["outcome"].asString() == "unchanged" && b.revisions().size() == 2, "the same bible stores nothing: " + same.text());

    // The same call to a recorded session.
    const auto now = b.revisions().back();
    ai::ProviderCapabilities caps;
    caps.kind = ai::ProviderKind::Mock;
    caps.systemPrompt = true;
    caps.maxOutputTokens = 4096;
    ai::StructuredResponse reply;
    reply.ok = true;
    std::string major = kGood;
    major.replace(major.find("A minor"), 7, "G major");
    reply.text = major;
    reply.stopReasonRaw = "end_turn";
    reply.stopReason = ai::StopReason::EndTurn;
    const auto request = ws::albumCallRequest(ws::AlbumCall::Bible, now.album, "again", "studio-cli", 4096);
    for (const bool cancelled : {true, false}) {
        ai::ScriptedModelProvider inner("recorded", caps, {reply});
        ai::SessionAudit audit;
        audit.sessionId = "mg3825";
        audit.appVersion = "test";
        audit.createdUtc = "2026-12-21T00:00:00.000Z";
        audit.systemPrompt = true;
        audit.maxOutputTokens = 4096;
        ai::RecordingProvider recorder(inner, audit, true, ai::PrivacyPolicy{});
        if (cancelled) inner.cancel();
        (void)recorder.send(request);
        const std::string receiver = b.file(cancelled ? "cancelled.audit.json" : "answered.audit.json", ai::auditToJson(audit).dump(), "replay:");
        const std::string bytes = b.albumBytes();
        const Answer r = b.approved("bible", receiver, "again");
        if (cancelled) EXPECT(r.code == 10 && r.error() == "studio.provider.cancelled" && b.albumBytes() == bytes, "a cancelled call leaves the album: " + r.text());
        else EXPECT(r.code == 0 && r.result()["call"]["provider_class"].asString() == "replay" && b.revisions().size() == 3, "a replayed bible is stored: " + r.text());
    }
}

void badReplies(const fs::path& dir) {
    Bench b(dir);
    const std::string before = b.albumBytes();
    const auto changed = [](const std::string& from, const std::string& to) {
        std::string s = kGood;
        const auto at = s.find(from);
        EXPECT(at != std::string::npos, "the good reply holds " + from);
        return at == std::string::npos ? s : s.replace(at, from.size(), to);
    };
    struct Case {
        std::string name, reply, fault, error;
    };
    const std::string invalid = "studio.provider.invalid_reply";
    const std::vector<Case> cases{
        {"refusal", kGood, "refusal", "studio.provider.refusal"},
        {"timeout", kGood, "timeout", "studio.provider.timeout"},
        {"uncertain", kGood, "uncertain_delivery", "studio.provider.uncertain_delivery"},
        {"text", "Here is your bible.", "", "studio.provider.malformed_reply"},
        {"empty", "{}", "", invalid},
        {"extra", changed("{\"bible\"", "{\"title\":\"New title\",\"bible\""), "", invalid},
        {"field", changed("\"harmonic_signature\"", "\"mood\":\"dark\",\"harmonic_signature\""), "", invalid},
        {"tempo", changed("130", "900"), "", invalid},
        {"keys", changed("\"A minor\",\"C major\"", ""), "", invalid},
        {"motif-name", changed("\"SIGNAL\"", "\"OTHER\""), "", invalid},  // the song slot states SIGNAL
    };
    int calls = 0;
    for (const Case& c : cases) {
        for (const char* command : {"bible", "opinion"}) {
            const Answer r = b.approved(command, b.mock(c.name, c.reply, c.fault), "now");
            const bool opinionOnly = std::string(command) == "opinion" && c.error == invalid;
            EXPECT(r.code == 10 && r.error() == c.error, c.name + " for " + command + (opinionOnly ? " (no opinion)" : "") + ": " + r.text());
            EXPECT(r.result()["call"]["provider_calls"].asInt() == 1 && !r.result()["call"]["resent"].asBool(), "one call, not again: " + c.name);
            EXPECT(b.calls() == ++calls, "one attempt: " + c.name);
            EXPECT(b.albumBytes() == before, "the album stays: " + c.name);
        }
    }
    EXPECT(b.song.studio({"album", "opinion"}).result()["opinions"].asArray().empty(), "no opinion was stored");

    // Before any call: consent, budget, receiver.
    EXPECT(b.ask("bible", "local:some-model", "now").error() == "studio.provider.unavailable_in_cli" && b.ask("bible", "claude", "now").code == 7, "no real model");
    EXPECT(b.song.studio({"album", "bible", "--prompt", "now"}).code == 2 && b.ask("bible", "offline", "now").code == 2, "a receiver is needed");
    const std::string good = b.mock("good", kGood), code = b.ask("bible", good, "now").result()["approval"].asString();
    EXPECT(b.ask("bible", good, "now", code, {"--session", "none"}).code == 9, "no budget, no call");
    EXPECT(b.calls() == calls && b.albumBytes() == before, "nothing was sent");
    Song empty(Bench::firstSong());
    EXPECT(empty.studio({"album", "bible", "--prompt", "now", "--provider", good}).error() == "ws.album.none" && empty.studio({"album", "opinion"}).error() == "ws.album.none", "no album");
}

void opinions(const fs::path& dir) {
    Bench b(dir);
    const std::string before = b.albumBytes();
    // The opinion holds a whole other bible as its text.
    Json reply = Json::object();
    reply["opinion"] = std::string("Take this instead: ") + kGood;
    const std::string second = b.mock("second", reply.dump());
    const Answer first = b.approved("opinion", second, "is it good?");
    EXPECT(first.code == 0 && first.result()["outcome"].asString() == "stored", "an opinion is stored: " + first.text());
    EXPECT(b.albumBytes() == before, "an opinion changes nothing in the album");
    Answer listed = b.song.studio({"album", "opinion"});
    EXPECT(listed.result()["opinions"].asArray().size() == 1, "one opinion: " + listed.text());
    if (listed.result()["opinions"].asArray().size() != 1) return;
    const Json one = listed.result()["opinions"].asArray()[0];
    EXPECT(one["opinion"] == reply["opinion"] && one["provider"].asString() == "second" && one["provider_class"].asString() == "mock" && one["is_mock"].asBool() && one["current"].asBool(), "who said it, about the present bible");
    EXPECT(one["album"].asString() == b.revisions().back().token() && one["bible_sha256"].asString() == ws::bibleSha256(b.revisions().back().album), "which album and bible it is about");

    // The program is opened again after a new bible: the opinion is about an earlier one, and a second opinion follows it.
    EXPECT(b.approved("bible", b.mock("good", kGood), "go").code == 0, "a new bible");
    const std::string later = b.albumBytes();
    Json next = Json::object();
    next["opinion"] = "Better.";
    EXPECT(b.approved("opinion", b.mock("third", next.dump()), "and now?").code == 0, "a second opinion");
    EXPECT(b.albumBytes() == later, "it changes nothing either");
    listed = b.song.studio({"album", "opinion"});
    const auto& list = listed.result()["opinions"].asArray();
    EXPECT(list.size() == 2 && !list[0]["current"].asBool() && list[1]["current"].asBool() && list[1]["opinion"].asString() == "Better.", "oldest first, the first about an earlier bible: " + listed.text());

    // Limits of the text, and a change of the album while the call runs.
    const auto read = [](const std::string& text) {
        Json j = Json::object();
        j["opinion"] = text;
        return ws::opinionFromReply(j.dump()).ok();
    };
    EXPECT(read(std::string(6000, 'a')) && !read(std::string(6001, 'a')) && !read(""), "1 to 6000 bytes");
    auto svc = b.song.service();
    ws::AlbumOpinion late;
    late.opinion = "late";
    late.album = b.revisions().front().token();
    const auto stored = ws::storeAlbumOpinion(svc, late, ws::processIdGenerator());
    EXPECT(!stored.ok() && stored.error().code == "ws.album.stale", "an opinion on an album that changed meanwhile is not stored");
}

}  // namespace

MG_TEST_MAIN_ARGS(album_bible_call_check, int argc, char** argv) {
    if (argc != 3 || std::string(argv[1]) != "calls") {
        std::printf("usage: album_bible_call_check calls DIR\n");
        return 2;
    }
    try {
        const fs::path dir = freshFolder(argv[2]);
        bible(dir);
        badReplies(dir);
        opinions(dir);
    } catch (const std::exception& e) {
        std::printf("FAIL exception: %s\n", e.what());
        return 1;
    }
    return finish("album_bible_call_check", "calls");
}
