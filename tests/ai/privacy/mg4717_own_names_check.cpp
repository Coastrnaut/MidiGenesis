// MG-4717 (FR-012, ruling 505) Qt-free check core.mg4717_own_names: the program puts the computer's user name among the personal
// words. A person whose user name is "Max" (or "Grace", "Lane") still gets the program's own field, tool and schema names sent
// unchanged ("max_velocity"), while the same word is replaced in names ("Song_for_Max") and in running text. The tools are the real
// ones of the roles, on a song in memory; the requests go through PrivacyFilteredProvider to a recording provider. No network, no Qt.
#include "mg_test_main.h"

#include <cctype>
#include <cstdio>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/ai/privacy.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/ai/toolloop.h"
#include "midigenesis/core/json.h"
#include "midigenesis/mcp/role_tools.h"
#include "midigenesis/orchestration/full_song_workflow.h"
#include "midigenesis/orchestration/role_tools.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/service.h"

namespace {
using namespace mg;
using namespace mg::ai;

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

class RecordingProvider : public ModelProvider {
public:
    std::vector<StructuredRequest> got;
    std::string reply = "{}";
    std::string name() const override { return "recording"; }
    bool isMock() const override { return true; }
    ProviderCapabilities capabilities() const override { return localCompatibleCapabilities(false); }
    StructuredResponse send(const StructuredRequest& r) override {
        got.push_back(r);
        return StructuredResponse{true, reply};
    }
};

// Every object key of a JSON value, at any depth.
void keysOf(const Json& v, std::multiset<std::string>& out) {
    if (v.isArray())
        for (const auto& x : v.asArray()) keysOf(x, out);
    if (v.isObject())
        for (const auto& [k, x] : v.asObject()) {
            out.insert(k);
            keysOf(x, out);
        }
}
// The program's words in a text that isn't JSON: every word with a '_' in it, and every JSON key.
std::multiset<std::string> ownWordsOf(const std::string& text) {
    std::multiset<std::string> out;
    const auto part = [&](std::size_t i) { return i < text.size() && (std::isalnum(static_cast<unsigned char>(text[i])) || text[i] == '_'); };
    for (std::size_t i = 0; i < text.size(); ++i) {
        std::size_t end = i;
        while (part(end)) ++end;
        if (end == i) continue;
        const std::string word = text.substr(i, end - i);
        if (word.find('_') != std::string::npos || text.compare(end, 2, "\":") == 0) out.insert(word);
        i = end;
    }
    return out;
}
bool has(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }

// The request after the privacy layer; `tracks`: the song's tracks, with their names shared.
StructuredRequest sentOf(const StructuredRequest& r, const std::string& person, const std::vector<TrackAlias>& tracks = {}, const std::string& reply = "{}",
                         std::string* answer = nullptr) {
    RecordingProvider rec;
    rec.reply = reply;
    PrivacyPolicy policy;
    policy.shareTrackNames = true;
    policy.personalTerms = {person};
    PrivacyFilteredProvider filtered(rec, policy);
    StructuredRequest in = r;
    in.songTracks = tracks;
    const auto back = filtered.send(in);
    if (answer) *answer = back.text;
    check(rec.got.size() == 1, "one request sent");
    return rec.got.empty() ? StructuredRequest{} : rec.got.front();
}

// The tools of every role and what they answer about the song.
void rolesOwnNames(ws::WorkspaceService& song) {
    const auto registry = mcp::inAppRegistry();
    std::size_t objects = 0, touched = 0, damaged = 0, grammars = 0;
    for (const auto& set : orch::roleToolSets()) {
        mcp::RoleToolRun run;
        auto tools = mcp::buildRoleClientTools(registry, set.role, song, run);
        check(tools.ok(), "the tools of " + set.role);
        if (!tools.ok() || tools.value().empty()) continue;
        StructuredRequest r;
        r.model = "mock-model";
        r.system = "You help with a song.";
        ChatTurn asked{"assistant", "", {}, {}}, told{"user", "", {}, {}};
        for (const auto& t : tools.value()) {
            r.tools.push_back(t.definition);
            const std::string id = "c" + std::to_string(r.tools.size());
            asked.toolCalls.push_back({id, t.definition.name, Json::object()});
            const std::string answer = t.handler(Json::object()).content;
            told.toolResults.push_back({id, answer.size() < 100000 ? answer : std::string("a long answer, left out here"), false});
        }
        r.turns = {{"user", "Look at the song.", {}, {}}, asked, told};
        const auto plain = sentOf(r, "");
        check(plain.turns.size() == 3, set.role + ": the request without a personal word keeps its form");
        if (plain.turns.size() != 3) continue;
        // MG-5320 FR-004, SC-003: the grammar's own patterns and examples hold doubled backslashes; they are no network path, so the
        // answer of mgl_grammar arrives byte for byte.
        for (std::size_t i = 0; i < r.tools.size(); ++i) {
            if (r.tools[i].name != "mgl_grammar") continue;
            ++grammars;
            check(plain.turns[2].toolResults[i].content == told.toolResults[i].content, set.role + ": the grammar arrives unchanged");
        }
        for (const std::string person : {"Max", "Mark", "Grace", "Lane"}) {
            const auto sent = sentOf(r, person);
            const std::string at = set.role + ", user name " + person + ": ";
            if (sent.tools.size() != r.tools.size() || sent.turns.size() != 3) {
                check(false, at + "the request keeps its form");
                continue;
            }
            for (std::size_t i = 0; i < r.tools.size(); ++i) {
                const auto& was = r.tools[i];
                check(sent.tools[i].name == was.name && sent.tools[i].inputSchema.dump() == was.inputSchema.dump() && sent.tools[i].description == was.description,
                      at + "the tool " + was.name + " is described as before: " + sent.tools[i].description);
                const std::string plainAnswer = plain.turns[2].toolResults[i].content, sentAnswer = sent.turns[2].toolResults[i].content;
                const auto before = Json::parse(plainAnswer), after = Json::parse(sentAnswer);
                if (!before.ok()) {
                    damaged += Json::parse(told.toolResults[i].content).ok() ? 1 : 0;
                    check(ownWordsOf(plainAnswer) == ownWordsOf(sentAnswer), at + "the answer of " + was.name + " has the same words of the program");
                    continue;
                }
                check(after.ok(), at + "the answer of " + was.name + " is still JSON");
                if (!after.ok()) continue;
                std::multiset<std::string> want, have;
                keysOf(before.value(), want);
                keysOf(after.value(), have);
                check(want == have, at + "the answer of " + was.name + " has the same field names");
                ++objects;
                for (const auto& k : want) touched += k.rfind("max", 0) == 0 || k.rfind("mark", 0) == 0 || k.rfind("grace", 0) == 0 || k.rfind("lane", 0) == 0 ? 1 : 0;
            }
        }
    }
    std::printf("mg4717_own_names: %zu JSON answers compared, %zu field names begin with a user name; %zu grammars compared, %zu answers damaged by the path rule\n",
                objects, touched, grammars, damaged);
    check(grammars > 0, "a role may ask for the grammar");
    check(damaged == 0, "no answer is damaged (MG-5320)");
    check(objects > 0, "some tools answered with JSON");
}
}  // namespace

MG_TEST_MAIN(mg4717_own_names_check) {
    ws::MemoryWorkspaceStore store;
    auto made = ws::WorkspaceService::create(store, "own names");
    auto song = orch::offlineReference();
    check(made.ok() && song.ok(), "a song in memory");
    if (made.ok() && song.ok()) {
        auto& service = made.value();
        const ws::ChangeRequest change{"main", service.snapshot("main").value().token.str(), ws::envelopeFromScore(song.value()).value(),
                                       ws::ChangeKind::ManualEdit, "song", "song", {}};
        check(service.commit(change, ws::Actor::user()).ok(), "the song is stored");
        rolesOwnNames(service);
    }

    // The program's names in every place of a request, beside the person's words.
    {
        StructuredRequest r;
        r.model = "mock-model";
        r.system = R"(Answer as {"max_velocity": 1, "max": 2, "notes": []}. The field max_velocity is needed; melody.max_leap is a metric.)";
        Json turn = Json::object();
        turn["max_leap"] = 7;
        turn["max"] = 3;
        turn["title"] = "Song_for_Max";
        turn["words"] = "For Max, by max.";
        ToolCall call{"c1", "score_notes", Json::parse(R"({"max_notes": 4, "note": "for Max"})").value()};
        ToolResult result{"c1", R"({"max_velocity":90,"inner":"{\"max_step\":2,\"max\":1}","tracks":[{"name":"Song_for_Max","max":1}]})", false};
        r.turns = {{"user", turn.dump(), {}, {}}, {"assistant", "", {call}, {}}, {"user", "", {}, {result}}};
        ToolDefinition tool;
        tool.name = "max_tool";
        tool.description = "Gives at most max notes; max_velocity is the loudest.";
        tool.inputSchema = Json::parse(R"({"type":"object","properties":{"max_notes":{"type":"integer"}}})").value();
        r.tools = {tool};
        const auto sent = sentOf(r, "Max");
        check(sent.system == r.system, "field names in the instructions: " + sent.system);
        const std::string text = sent.turns.front().text;
        check(has(text, "\"max_leap\":7") && has(text, "\"max\":3"), "field names in a message: " + text);
        check(has(text, "Song_for_[personal]") && has(text, "For [personal], by [personal]."), "the person's word is replaced in a name and in a sentence: " + text);
        check(sent.turns[1].toolCalls.front().input.dump() == Json::parse(R"({"max_notes": 4, "note": "for [personal]"})").value().dump(), "a tool call of the model");
        const std::string answer = sent.turns[2].toolResults.front().content;
        check(answer == R"({"max_velocity":90,"inner":"{\"max_step\":2,\"max\":1}","tracks":[{"name":"Song_for_[personal]","max":1}]})", "a tool answer: " + answer);
        check(sent.tools.front().description == tool.description && sent.tools.front().name == tool.name, "a tool's description: " + sent.tools.front().description);
    }
    // MG-5320 FR-004: only the grammar's own texts, whole, are left alone; the person's text of the same look, a part of the grammar's
    // pattern and a real network path are replaced.
    {
        const PrivacyPolicy policy;
        const std::string whole = R"({"examples":["\"tab\\there\""]})";
        check(redactText(whole, policy) == whole, "the grammar's example: " + redactText(whole, policy));
        const std::string words = redactText(R"({"words":"tab\\there\""})", policy);
        check(words == R"({"words":"tab[path]\""})", "the person's words: " + words);
        const std::string part = redactText(R"({"pattern":"([^\"\\\\\\r\\n]"})", policy);
        check(has(part, "[path]"), "a part of the pattern: " + part);
        const std::string file = redactText(R"({"file":"\\\\server\\share\\song.mid"})", policy);
        check(file == R"({"file":"[path]"})", "a network path in JSON: " + file);
    }
    // A private value in a tool's description is still taken out; only personal words stay.
    {
        PrivacyPolicy policy;
        policy.personalTerms = {"Max"};
        policy.secrets = {"listed-mg4717-secret"};
        StructuredRequest r;
        ToolDefinition tool;
        tool.name = "t";
        tool.description = "max_velocity, listed-mg4717-secret";
        r.tools = {tool};
        check(sanitizeRequest(r, policy).tools.front().description == "max_velocity, [secret]", "a listed secret in a tool's description");
    }
    // What is no name of the program: words with a capital letter, words between underscores, the person's own names.
    for (const std::string words : {"Song_for_Max", "MAX_song", "_max_", "max", "\"Max\": hello"}) {
        PrivacyPolicy policy;
        policy.personalTerms = {"max"};
        check(has(redactText(words, policy), "[personal]"), "replaced: " + words);
    }
    // MGL's own words stay where MGL or its grammar is sent, also for a user called like a part of one; the person's words do not.
    {
        StructuredRequest r;
        r.model = "mock-model";
        r.system = "Write MGL. MAX_LEAP 12 is the largest step of the top line.";
        Json turn = Json::object();
        turn["mgl"] = "MGL 1\nTITLE \"Song for Max\"\nTRACK Lead { ROLE lead; MAX_LEAP 12; KEY_CHANGE KEEP }\n";
        turn["title"] = "Max";
        turn["lyric"] = "Max, SONG_FOR_MAX and Max_LEAP, MY_MAX_LEAP";
        turn["file"] = "MAX_demo.mid";
        ToolResult result{"c1", R"({"code":"mgl.compile.max_leap","hint":"allow a larger MAX_LEAP","name":"Max"})", false};
        r.turns = {{"user", turn.dump(), {}, {}}, {"assistant", "", {ToolCall{"c1", "mgl_validate", Json::object()}}, {}}, {"user", "", {}, {result}}};
        const auto sent = sentOf(r, "Max");
        check(sent.system == r.system, "MGL's word in the instructions: " + sent.system);
        const auto said = Json::parse(sent.turns.front().text);
        check(said.ok(), "the message is still JSON");
        if (said.ok()) {
            const Json& s = said.value();
            check(s["mgl"].asString() == "MGL 1\nTITLE \"Song for [personal]\"\nTRACK Lead { ROLE lead; MAX_LEAP 12; KEY_CHANGE KEEP }\n",
                  "MGL's word in a plan, the name in its title: " + s["mgl"].asString());
            check(s["title"].asString() == "[personal]", "a title: " + s["title"].asString());
            check(s["lyric"].asString() == "[personal], SONG_FOR_[personal] and [personal]_LEAP, MY_[personal]_LEAP", "a lyric: " + s["lyric"].asString());
            check(s["file"].asString() == "[personal]_demo.mid", "a file name: " + s["file"].asString());
        }
        check(sent.turns[2].toolResults.front().content == R"({"code":"mgl.compile.max_leap","hint":"allow a larger MAX_LEAP","name":"[personal]"})",
              "MGL's word in a tool answer: " + sent.turns[2].toolResults.front().content);
    }
    {
        PrivacyPolicy policy;
        policy.personalTerms = {"Dorian"};
        check(redactText("MGL 1\nKEY F#_DORIAN\nMODULATE D_DORIAN AT BAR 5\nKEY Bb_DORIAN; by Dorian", policy) ==
                  "MGL 1\nKEY F#_DORIAN\nMODULATE D_DORIAN AT BAR 5\nKEY Bb_DORIAN; by [personal]", "a key stays where MGL takes one");
        check(redactText("MGL 1, song D_DORIAN, F#_DORIAN, MY_KEY D_DORIAN, KEY X#_DORIAN, KEY Dorian", policy) ==
                  "MGL 1, song D_[personal], F#_[personal], MY_KEY D_[personal], KEY X#_[personal], KEY [personal]", "a key elsewhere is the person's word");
        check(redactText("MGL 1\nSCALE DORIAN\nTITLE DORIAN, KEY DORIAN, SCALE D_DORIAN", policy) ==
                  "MGL 1\nSCALE DORIAN\nTITLE [personal], KEY [personal], SCALE D_[personal]", "the name of a scale stays after SCALE only");
        const std::string keyLine = Json("MGL 1\nKEY D_DORIAN\n").dump();
        check(redactText(keyLine, policy) == keyLine, "a key at the start of a line, inside JSON: " + redactText(keyLine, policy));
        policy.personalTerms = {"Minor"};
        check(redactText("MGL 1\nSCALE HARMONIC_MINOR\nTHEME HARMONIC_MINOR", policy) == "MGL 1\nSCALE HARMONIC_MINOR\nTHEME HARMONIC_[personal]",
              "a scale's name with a '_'");
        policy.personalTerms = {"Max"};
        check(redactText("The song MAX_LEAP", policy) == "The song [personal]_LEAP", "a text without MGL is the person's");
        check(nameForProvider("MAX_LEAP", policy) == "[personal]_LEAP", "a name is the person's, also when it is written like a word of MGL");
        policy.personalTerms = {"Change"};
        const std::string lines = Json("MGL 1\nTRACK Lead {\nKEY_CHANGE KEEP; ROLE lead }\n").dump();
        check(redactText(lines, policy) == lines, "MGL's word at the start of a line, inside JSON: " + redactText(lines, policy));
        policy.personalTerms = {"max_leap"};
        check(redactText("MGL 1, by MAX_LEAP", policy) == "MGL 1, by [personal]", "a user name that is a word of MGL by itself");
    }
    // A shared track called like a word of MGL is a name too.
    {
        Composition c;
        c.tracks.resize(1);
        c.tracks[0].name = "MAX_LEAP";
        c.tracks[0].id = 1;
        StructuredRequest r;
        r.model = "mock-model";
        r.turns = {{"user", "MGL 1, track MAX_LEAP", {}, {}}};
        const auto sent = sentOf(r, "Max", songTrackAliases(c));
        check(sent.turns.front().text == "MGL 1, track [personal]_LEAP", "a track called like a word of MGL: " + sent.turns.front().text);
    }
    // A user name that is itself joined with '_' is the person's word, although it looks like a name of the program.
    {
        PrivacyPolicy policy;
        policy.personalTerms = {"max_power"};
        check(redactText("made by max_power, max_velocity 90", policy) == "made by [personal], max_velocity 90", "a user name with an underscore");
    }
    // A shared track name in small letters looks like a name of the program, but the request knows it as the person's.
    {
        Composition c;
        c.tracks.resize(2);
        c.tracks[0].name = "song_for_max";
        c.tracks[0].id = 1;
        c.tracks[1].name = "Bass";
        c.tracks[1].id = 2;
        c.tracks[1].role = TrackRole::Bass;
        StructuredRequest r;
        r.model = "mock-model";
        r.turns = {{"user", R"({"track":"song_for_max","max_velocity":90,"other":"Bass"})", {}, {}}};
        std::string back;
        const auto sent = sentOf(r, "Max", songTrackAliases(c), R"({"track":"song_for_[personal]"})", &back);
        check(sent.turns.front().text == R"({"track":"song_for_[personal]","max_velocity":90,"other":"Bass"})", "a track name in small letters: " + sent.turns.front().text);
        check(back == R"({"track":"song_for_max"})", "the answer leads back to the track: " + back);
        PrivacyPolicy policy;
        policy.personalTerms = {"max"};
        check(nameForProvider("song_for_max", policy) == "song_for_[personal]", "a name is always checked as a name");
    }
    // A shared track that is called exactly like the user: some contexts use the track's name as a JSON key, and there "max" would pass
    // for a field name of the program.
    for (const std::string track : {"max", "Max", "MAX"}) {
        Composition c;
        c.tracks.resize(2);
        c.tracks[0].name = track;
        c.tracks[0].id = 1;
        c.tracks[1].name = "Bass";
        c.tracks[1].id = 2;
        c.tracks[1].role = TrackRole::Bass;
        const std::string bars = "{\"max_velocity\":90,\"tracks\":{\"Bass\":{\"n\":2},\"" + track + "\":{\"n\":4}}}";
        const std::string safe = R"({"max_velocity":90,"tracks":{"Bass":{"n":2},"[personal]":{"n":4}}})";
        StructuredRequest r;
        r.model = "mock-model";
        r.system = "The bars: " + bars;
        r.turns = {{"user", bars, {}, {}}, {"assistant", "", {ToolCall{"c1", "score_notes", Json::object()}}, {}}, {"user", "", {}, {ToolResult{"c1", bars, false}}}};
        std::string back;
        const auto sent = sentOf(r, "Max", songTrackAliases(c), R"({"tracks":{"[personal]":{"n":4}},"track":"[personal]"})", &back);
        check(sent.system == "The bars: " + safe && sent.turns.front().text == safe && sent.turns[2].toolResults.front().content == safe,
              "a track called " + track + " as a key: " + sent.system + " | " + sent.turns.front().text + " | " + sent.turns[2].toolResults.front().content);
        if (track == "max") check(back == R"({"tracks":{"max":{"n":4}},"track":"max"})", "the answer leads back to the track: " + back);
    }

    if (failures) {
        std::printf("mg4717_own_names_check: %d failures\n", failures);
        return 1;
    }
    std::printf("mg4717_own_names_check: OK\n");
    return 0;
}
