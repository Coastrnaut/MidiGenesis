// MG-1235 Qt-free check: the album shared-bible arm passes the bible to each song. Contract:
// specs/1235-mg-1235-album-shared-bible-arm-passes-the-bible-to-each-song/contracts/album-bible-arm.md.
//   AC-1 planted 2-song brief, same seed: arm B (shared bible) and arm C (no bible) song hashes differ for both songs;
//        a bible holding the songs' own keys and tempos changes nothing (negative control).
//   AC-2 the recording mock provider saw one request per song; every arm-B request and record names the bible id (not
//        only the first); no arm-C one does.
// The two plans are written for this test (no copied music). Prints "album_bible_arm_check: OK".
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/ai/audit.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/composer/album_bible_arm.h"

using namespace mg;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

const char* kSongOne = R"(MGL 1
COMPOSITION "Planted one"
PPQ 96
TEMPO 150
KEY E_MINOR
METER 4/4
SECTION A 2 BARS
HARMONY { Em | B }
THEME T { MOTIF E5 G5 B5 R; RHYTHM 1/4 1/4 1/4 1/4 }
TRACK MEL { ROLE lead; THEME T }
TRACK BASS { ENGINE bass_octave; ROLE bass }
)";

const char* kSongTwo = R"(MGL 1
COMPOSITION "Planted two"
PPQ 96
TEMPO 64
KEY F#_MAJOR
METER 3/4
SECTION A 2 BARS
HARMONY { F# | C# }
THEME T { MOTIF F#4 A#4 C#5; RHYTHM 1/4 1/4 1/4 }
TRACK MEL { ROLE lead; THEME T }
TRACK BASS { ENGINE bass_octave; ROLE bass }
)";

// Answers every request with an empty text (so the brief's plan is used) and records each request.
class RecordingMock final : public ai::ModelProvider {
public:
    std::string name() const override { return "recording-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::localCompatibleCapabilities(false); }
    void cancel() override {}
    void resetCancel() override {}
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        requests.push_back(req);
        ai::StructuredResponse r;
        if (failAt > 0 && static_cast<int>(requests.size()) == failAt) {
            r.ok = false;
            r.failure.code = "provider.malformed";
            r.failure.message = "planted failure";
            return r;
        }
        r.ok = true;
        r.text = answer;
        r.stopReason = ai::StopReason::EndTurn;
        r.stopReasonRaw = "end_turn";
        return r;
    }
    std::vector<ai::StructuredRequest> requests;
    int failAt = 0;
    std::string answer;
};

album::Bible plantedBible() {
    album::Bible b;
    b.keys = {"C major", "A minor"};
    b.tempoBand = {90, 120};
    b.harmonicSignature = "I-vi-IV-V";
    return b;
}

album::BibleArmOptions brief(std::optional<album::Bible> bible) {
    album::BibleArmOptions o;
    o.songs = {{"one", kSongOne}, {"two", kSongTwo}};
    o.bible = std::move(bible);
    o.seed = 7;
    return o;
}
}  // namespace

MG_TEST_MAIN(album_bible_arm_check) {
    const album::Bible bible = plantedBible();
    const std::string id = album::albumBibleId(bible);
    check(id.rfind("bible-", 0) == 0 && id.size() == 22 && id == album::albumBibleId(plantedBible()), "bible id stable, bible- + 16 hex");

    RecordingMock mockB, mockC;
    auto b = album::realiseBibleArm(brief(bible), mockB);
    auto c = album::realiseBibleArm(brief(std::nullopt), mockC);
    check(b.ok() && c.ok(), "both arms realise");
    if (b.ok() && c.ok()) {
        const auto& B = b.value();
        const auto& C = c.value();
        // ---- AC-1 ----
        check(B.songs.size() == 2 && C.songs.size() == 2, "two songs per arm");
        for (std::size_t i = 0; i < 2 && i < B.songs.size() && i < C.songs.size(); ++i)
            check(B.songs[i].songSha256 != C.songs[i].songSha256, "AC-1 song " + std::to_string(i + 1) + " differs between B and C");
        if (B.songs.size() == 2) {
            check(B.songs[0].key == "C major" && B.songs[0].tempos == std::vector<double>{120.0}, "song one -> C major, 120 BPM");
            check(B.songs[1].key == "C major" && B.songs[1].tempos == std::vector<double>{90.0}, "song two -> C major, 90 BPM");
            check(B.songs[0].applied == std::vector<std::string>{"key", "tempo"}, "applied key and tempo");
        }
        if (C.songs.size() == 2) {
            check(C.songs[0].key == "E minor" && C.songs[1].key == "F# major" && C.songs[0].applied.empty(), "arm C keeps the songs");
        }
        // ---- AC-2 ----
        check(mockB.requests.size() == 2 && mockC.requests.size() == 2, "AC-2 one request per song");
        for (std::size_t i = 0; i < mockB.requests.size(); ++i) {
            check(mockB.requests[i].system.find("Album bible " + id) != std::string::npos, "AC-2 B request " + std::to_string(i + 1) + " carries the bible id");
            if (i < B.songs.size()) {
                check(B.songs[i].bibleId == id, "AC-2 B record " + std::to_string(i + 1) + " names the bible id");
                check(B.songs[i].requestHash == ai::requestHash(mockB.requests[i]), "record digest = digest of the request sent");
            }
        }
        for (std::size_t i = 0; i < mockC.requests.size(); ++i)
            check(mockC.requests[i].system.find("Album bible") == std::string::npos && (i >= C.songs.size() || !C.songs[i].bibleId),
                  "AC-2 C request " + std::to_string(i + 1) + " has no bible");
        const Json jb = B.toJson();
        check(jb["schema"].asString() == "mg.album_bible_arm/1" && jb["arm"].asString() == "shared_bible" && jb["bible_id"].asString() == id,
              "B result JSON");
        check(C.toJson()["arm"].asString() == "no_bible" && C.toJson()["bible_id"].isNull(), "C result JSON");
    }

    // ---- negative control: a bible holding the songs' own keys and tempos changes nothing ----
    {
        album::Bible wide;
        wide.keys = {"E minor", "F# major"};
        wide.tempoBand = {60, 160};
        RecordingMock m1, m2;
        auto w = album::realiseBibleArm(brief(wide), m1);
        auto n = album::realiseBibleArm(brief(std::nullopt), m2);
        check(w.ok() && n.ok(), "control arms realise");
        if (w.ok() && n.ok())
            for (std::size_t i = 0; i < 2; ++i)
                check(w.value().songs[i].songSha256 == n.value().songs[i].songSha256 && w.value().songs[i].applied.empty(),
                      "control song " + std::to_string(i + 1) + " equal");
    }

    // ---- the provider's answer is the plan when given ----
    {
        RecordingMock m;
        m.answer = kSongTwo;
        album::BibleArmOptions o = brief(std::nullopt);
        auto r = album::realiseBibleArm(o, m);
        check(r.ok() && r.value().songs[0].key == "F# major", "the provider's answer is used as the plan");
    }

    // ---- error flows ----
    {
        RecordingMock m;
        album::BibleArmOptions empty;
        auto e = album::realiseBibleArm(empty, m);
        check(!e.ok() && e.error().code == "album.bible_arm.songs" && m.requests.empty(), "empty song list refused");
        RecordingMock f;
        f.failAt = 2;
        auto pf = album::realiseBibleArm(brief(bible), f);
        check(!pf.ok() && pf.error().code == "album.bible_arm.provider" && pf.error().message.find("track two") != std::string::npos,
              "provider failure names the track");
        RecordingMock bad;
        bad.answer = "MGL 1\nKEY NOT_A_KEY\n";
        auto pm = album::realiseBibleArm(brief(bible), bad);
        check(!pm.ok() && pm.error().code == "album.bible_arm.mgl" && pm.error().message.find("track one") != std::string::npos,
              "MGL error names the track");
    }

    if (failures) {
        std::printf("album_bible_arm_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("album_bible_arm_check: OK\n");
    return 0;
}
