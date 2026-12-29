// MG-4717 (FR-011, SC-005, US4) Qt-free check core.mg4717_shared_name_cut: with track names shared, a sent track name that
// is cut (MG-3551, 64 bytes with its " #<id>" ending) is cut only after the person's own policy (personal terms, listed
// secrets) has been applied to the whole name, so no fragment of a protected word is sent; a reply naming the sent form
// leads back to the track; names that are not cut, and cut names in which the policy replaces nothing, send today's bytes;
// a safe form equal to another track's name gets the next " #<n>" ending. Requests go through SongScopedProvider and
// PrivacyFilteredProvider to a recording provider. J4717: fragments are counted with words split at every byte that is not a
// letter or a digit ('_' included) and by a substring search of each sent or safe form; every plant keeps 3+ letters of the
// protected word under today's cut, so it fails with the fix removed. FR-012: a personal term joined with '_' is replaced.
// Every planted name is invented for this test. No network, no Qt.
#include "mg_test_main.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/ai/privacy.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/ai/sent_names.h"
#include "midigenesis/core/json.h"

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

// Records every request as the provider receives it (after the privacy layer) and answers with a set reply.
class RecordingProvider : public ModelProvider {
public:
    std::vector<StructuredRequest> got;
    std::string reply = "{}";
    std::string name() const override { return "recording"; }
    bool isMock() const override { return true; }
    ProviderCapabilities capabilities() const override { return localCompatibleCapabilities(false); }
    StructuredResponse send(const StructuredRequest& r) override {
        got.push_back(r);
        StructuredResponse resp{true, reply};
        ToolCall call;
        call.id = "c1";
        call.name = "song.read";
        call.input = Json::parse(reply).value();
        resp.toolCalls = {call};
        return resp;
    }
};

// The wire text of a request: system, each turn's text, tool-call inputs (keys included), tool results, tool descriptions.
std::string wire(const StructuredRequest& r) {
    std::string bytes = r.system + "\n";
    for (const auto& t : r.turns) {
        bytes += t.role + ": " + t.text + "\n";
        for (const auto& c : t.toolCalls) bytes += c.input.dump() + "\n";
        for (const auto& x : t.toolResults) bytes += x.content + "\n";
    }
    for (const auto& d : r.tools) bytes += d.description + "\n";
    return bytes;
}

bool wordByte(char c) { return std::isalnum(static_cast<unsigned char>(c)) != 0; }
std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}
// Whole words (bounded by bytes that are not letters or digits, so '_' splits words), case-insensitive, that are a prefix of
// 3 or more characters of `term`, raw or JSON-escaped.
std::vector<std::string> fragments(const std::string& bytes, const std::string& term) {
    std::vector<std::string> found;
    const std::string hay = lower(bytes);
    for (std::size_t k = 3; k <= term.size(); ++k) {
        std::string prefix = lower(term.substr(0, k));
        std::string escaped = Json(prefix).dump();
        escaped = escaped.substr(1, escaped.size() - 2);
        for (const std::string& form : {prefix, escaped})
            for (std::size_t at = hay.find(form); at != std::string::npos; at = hay.find(form, at + 1)) {
                const bool startOk = at == 0 || !wordByte(hay[at - 1]) || !wordByte(form.front());
                const bool endOk = at + form.size() >= hay.size() || !wordByte(hay[at + form.size()]) || !wordByte(form.back());
                if (startOk && endOk) found.push_back(form);
            }
    }
    return found;
}

// Check (2): any prefix of 3 or more characters of `term` anywhere in a name-derived field (a sent or safe form).
bool carriesPrefix(const std::string& field, const std::string& term) {
    const std::string hay = lower(field);
    for (std::size_t k = 3; k <= term.size(); ++k)
        if (hay.find(lower(term.substr(0, k))) != std::string::npos) return true;
    return false;
}

Track track(const std::string& name, StableId id, TrackRole role) {
    Track t;
    t.name = name;
    t.id = id;
    t.role = role;
    return t;
}
Composition songOf(std::vector<Track> tracks) {
    Composition c;
    c.tracks = std::move(tracks);
    c.sections.resize(1);
    c.sections[0].bars = 4;
    return c;
}

// A request that names every track's sent form in every place a request can carry text: the system text, the turn text
// (JSON with the name as a value), an earlier tool-call input, a tool result with the name as a JSON key and in plain text.
StructuredRequest requestNaming(const Composition& song) {
    const SentTrackNames names(song);
    StructuredRequest r;
    r.model = "mock-model";
    std::string all;
    Json turn = Json::object();
    Json list = Json::array();
    Json keyed = Json::object();
    for (std::size_t i = 0; i < song.tracks.size(); ++i) {
        all += (i ? ", " : "") + names.at(i);
        list.push(Json(names.at(i)));
        keyed[names.at(i)] = Json(static_cast<std::int64_t>(i));
    }
    r.system = "The tracks are " + all + ".";
    turn["tracks"] = list;
    Json input = Json::object();
    input["tracks"] = list;
    ToolCall call;
    call.id = "c0";
    call.name = "song.read";
    call.input = input;
    ToolResult result;
    result.toolUseId = "c0";
    result.content = keyed.dump() + " and in text: " + all;
    r.turns = {{"user", turn.dump(), {}, {}}, {"assistant", "", {call}, {}}, {"user", "go on", {}, {result}}};
    return r;
}

struct Sent {
    StructuredRequest request;
    StructuredResponse response;
};
Sent sendShared(const Composition& song, const PrivacyPolicy& policy, const std::string& reply = "{}") {
    RecordingProvider rec;
    rec.reply = reply;
    PrivacyFilteredProvider filtered(rec, policy);
    SongScopedProvider scoped(filtered, song, [] { return PrivateMarks{}; });
    Sent s;
    s.response = scoped.send(requestNaming(song));
    check(rec.got.size() == 1, "one request sent");
    if (!rec.got.empty()) s.request = rec.got.front();
    return s;
}
// Today's bytes: the person's policy over the whole request, with no song tracks (sharing on gives no aliases).
std::string todaysWire(const Composition& song, const PrivacyPolicy& policy) { return wire(sanitizeRequest(requestNaming(song), policy)); }
}  // namespace

MG_TEST_MAIN(mg4717_shared_name_cut_check) {
    const std::string term = "Rosalind";
    const std::string secret = "listed-mg4717-secret-value";
    PrivacyPolicy policy;
    policy.shareTrackNames = true;
    policy.personalTerms = {term};
    policy.secrets = {secret};

    // (a) 70-byte names with the term across the cut. The cut of a sent name is at 64 bytes less its " #<id>" ending (61 for
    // " #7"), so a term at byte 56 keeps "Rosal" under today's cut and one at byte 58 keeps "Ros". (b) a listed secret across
    // the cut (it starts at byte 56, the cut keeps 5 of its bytes).
    const std::string termName = std::string(55, 'a') + " " + term + " " + std::string(5, 'z');
    const std::string termAt58 = std::string(57, 'm') + " " + term + " qqq";
    const std::string secretName = std::string(55, 'b') + " " + secret + " cc";
    check(termName.size() == 70 && termName.find(term) == 56, "planted term name: 70 bytes, term at byte 56");
    check(termAt58.size() == 70 && termAt58.find(term) == 58, "planted term name: 70 bytes, term at byte 58");
    check(secretName.find(secret) == 56 && secretName.find(secret) + secret.size() > 61, "planted secret crosses the cut at 61 bytes");
    const Composition song = songOf({track(termName, 7, TrackRole::Lead), track(secretName, 8, TrackRole::Bass), track(termAt58, 9, TrackRole::Pad),
                                     track("Piano", 10, TrackRole::Piano)});
    const SentTrackNames names(song);
    // the default sent forms do carry the fragments (what this feature closes): each plant keeps 3+ letters under today's cut
    check(!fragments(names.at(0), term).empty(), "the default sent form of (a) at byte 56 carries a fragment of the term: " + names.at(0));
    check(!fragments(names.at(2), term).empty(), "the default sent form of (a) at byte 58 carries a fragment of the term: " + names.at(2));
    check(!fragments(names.at(1), secret).empty(), "the default sent form of (b) carries a fragment of the secret: " + names.at(1));

    // ... and today's request bytes (the person's policy over the whole request, no safe forms) still carry them: the listed
    // secret is replaced only whole (secretscan::replaceListed), the term only as a whole word, so each plant is red without
    // the fix (J4717c R3)
    {
        const std::string today = todaysWire(song, policy);
        check(!fragments(today, term).empty(), "today's bytes carry a fragment of the term");
        check(!fragments(today, secret).empty(), "(b) today's bytes carry a fragment of the listed secret");
    }

    const Sent sent = sendShared(song, policy);
    const std::string bytes = wire(sent.request);
    for (const auto& f : fragments(bytes, term)) check(false, "(a) fragment of the personal term sent: " + f);
    for (const auto& f : fragments(bytes, secret)) check(false, "(b) fragment of the listed secret sent: " + f);
    check(bytes.find("Piano") != std::string::npos, "a plain shared name is still sent");
    check(Json::parse(sent.request.turns.front().text).ok() && Json::parse(sent.request.turns[2].toolResults.front().content.substr(
                                                                         0, sent.request.turns[2].toolResults.front().content.find(" and in text"))).ok(),
          "the JSON stays valid");
    // the safe forms keep the " #<id>" ending and the 64-byte limit
    const Json told = Json::parse(sent.request.turns.front().text).value();
    std::vector<std::string> safe;
    for (const auto& v : told["tracks"].asArray()) safe.push_back(v.asString());
    check(safe.size() == 4, "four tracks named");
    if (safe.size() == 4) {
        check(safe[0] != names.at(0) && safe[0].size() <= kMaxSentTrackNameBytes && safe[0].substr(safe[0].size() - 3) == " #7", "(a) safe form, ending kept: " + safe[0]);
        check(safe[1] != names.at(1) && safe[1].size() <= kMaxSentTrackNameBytes && safe[1].substr(safe[1].size() - 3) == " #8", "(b) safe form, ending kept: " + safe[1]);
        check(safe[3] == "Piano", "a plain name is unchanged");
        for (std::size_t i : {std::size_t(0), std::size_t(2)}) check(!carriesPrefix(safe[i], term), "(a) safe form carries no prefix of the term: " + safe[i]);
        check(!carriesPrefix(safe[1], secret), "(b) safe form carries no prefix of the secret: " + safe[1]);
        // a reply naming a safe form leads back to the track (1 of 1 for each)
        for (std::size_t i : {std::size_t(0), std::size_t(1)}) {
            Json reply = Json::object();
            reply["track"] = safe[i];
            const Sent back = sendShared(song, policy, reply.dump());
            const auto text = Json::parse(back.response.text);
            const std::string named = text.ok() ? text.value()["track"].asString() : std::string();
            const std::string called = back.response.toolCalls.empty() ? std::string() : back.response.toolCalls.front().input["track"].asString();
            check(names.tracksNamed(named) == std::vector<std::size_t>{i} && names.songName(named) == song.tracks[i].name,
                  "the reply's text leads back to track " + std::to_string(i) + ": " + named);
            check(names.tracksNamed(called) == std::vector<std::size_t>{i}, "the reply's tool input leads back to track " + std::to_string(i) + ": " + called);
        }
    }

    // (c) names of at most 64 bytes, and (d) a cut name in which the policy replaces nothing: today's bytes
    {
        const Composition plain = songOf({track("Song for " + term, 1, TrackRole::Lead), track("Bass", 2, TrackRole::Bass)});
        check(wire(sendShared(plain, policy).request) == todaysWire(plain, policy), "(c) names of at most 64 bytes: today's bytes");
        const Composition longPlain = songOf({track("Grand " + std::string(64, 'c'), 3, TrackRole::Lead), track("Bass", 4, TrackRole::Bass)});
        check(wire(sendShared(longPlain, policy).request) == todaysWire(longPlain, policy), "(d) a cut name without a listed term or secret: today's bytes");
        PrivacyPolicy none;
        none.shareTrackNames = true;
        check(wire(sendShared(song, none).request) == todaysWire(song, none), "(d) no personal terms or secrets: today's bytes");
    }

    // (e) a safe form equal to another track's name gets the next " #<n>" ending, never the default form
    {
        const std::string clash = std::string(55, 'a') + " [pers #7";  // the safe form of termName with " #7"
        check(clash.size() == kMaxSentTrackNameBytes, "the clash name is a plain 64-byte name");
        const Composition both = songOf({track(termName, 7, TrackRole::Lead), track(clash, 11, TrackRole::Bass)});
        const SentTrackNames bothNames(both);
        check(bothNames.at(1) == clash, "the clash name is sent as it is");
        const Sent s = sendShared(both, policy);
        const Json t = Json::parse(s.request.turns.front().text).value();
        const std::string first = t["tracks"].asArray().size() == 2 ? t["tracks"].asArray()[0].asString() : std::string();
        const std::string second = t["tracks"].asArray().size() == 2 ? t["tracks"].asArray()[1].asString() : std::string();
        check(second == clash, "the other track's name is unchanged");
        check(first != clash && first != bothNames.at(0) && first.size() >= 6 && first.substr(first.size() - 6) == " #7 #2" &&
                  first.size() <= kMaxSentTrackNameBytes,
              "(e) the colliding safe form gets the next ending: " + first);
        for (const auto& f : fragments(wire(s.request), term)) check(false, "(e) fragment of the personal term sent: " + f);
        Json reply = Json::object();
        reply["track"] = first;
        const Sent back = sendShared(both, policy, reply.dump());
        const std::string named = Json::parse(back.response.text).value()["track"].asString();
        check(bothNames.tracksNamed(named) == std::vector<std::size_t>{0}, "(e) the reply leads back to the first track: " + named);
    }

    // (f) a name with a control character, 62 bytes after cleaning (oneLine turns it into a blank, the length is kept), id 7:
    // longer than 61, so MG-3551 numbers and cuts it; the term at byte 54 keeps "Rosalin" under today's cut.
    {
        const std::string control = std::string(20, 'd') + '\x07' + std::string(32, 'd') + " " + term;
        check(control.size() == 62 && control.find(term) == 54, "planted control-character name: 62 bytes, term at byte 54");
        const Composition one = songOf({track(control, 7, TrackRole::Lead), track("Bass", 2, TrackRole::Bass)});
        const SentTrackNames oneNames(one);
        check(oneNames.at(0).size() == kMaxSentTrackNameBytes && !fragments(oneNames.at(0), term).empty(),
              "(f) today's sent form is cut and carries a fragment: " + oneNames.at(0));
        const Sent s = sendShared(one, policy);
        for (const auto& f : fragments(wire(s.request), term)) check(false, "(f) fragment of the personal term sent: " + f);
        const Json t = Json::parse(s.request.turns.front().text).value();
        const std::string first = t["tracks"].asArray().empty() ? std::string() : t["tracks"].asArray()[0].asString();
        check(!carriesPrefix(first, term) && first.size() >= 3 && first.substr(first.size() - 3) == " #7", "(f) safe form: " + first);
    }

    // (g) the consent preview (sanitizeRequest with the request's song tracks, as src/qt/payload.cpp:59 calls it) shows the
    // bytes that are sent
    {
        StructuredRequest preview = requestNaming(song);
        preview.songTracks = songTrackAliases(song);
        check(wire(sanitizeRequest(preview, policy)) == bytes, "(g) the preview bytes equal the sent bytes");
    }

    // (h) FR-012: names shared, the personal term "Greta" joined with '_' in a track name is replaced
    {
        PrivacyPolicy greta;
        greta.shareTrackNames = true;
        greta.personalTerms = {"Greta"};
        const Composition joined = songOf({track("Song_for_Greta", 1, TrackRole::Lead), track("Bass", 2, TrackRole::Bass)});
        const std::string sentBytes = wire(sendShared(joined, greta).request);
        for (const auto& f : fragments(sentBytes, "Greta")) check(false, "(h) the personal term joined with '_' is sent: " + f);
        check(sentBytes.find("Song_for_") != std::string::npos, "(h) the rest of the name is still sent");
    }

    if (failures) {
        std::printf("mg4717_shared_name_cut_check: %d failures\n", failures);
        return 1;
    }
    std::printf("mg4717_shared_name_cut_check: OK\n");
    return 0;
}
