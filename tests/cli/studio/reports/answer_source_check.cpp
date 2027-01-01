// MG-4968: a motif answer whose source bars were rewritten is not accepted, is listed as stale and is named by a promotion. Through the studio
// commands: refused, elsewhere, older, promoted. [planted: only the answer's own bars are compared]
#include "mg_test_main.h"

#include "reports_common.h"

using namespace reports;
using namespace mg;

namespace {

const std::string kChanged = "the answer was made from bar 1 of \"Lead\", and bar 1 has changed since";

// The Lead plays C4 F4 B4 in bar 1; the Bass plays in all 12 bars. The answer stands in bar 9, five semitones up.
struct Answered {
    static Composition song12() {
        Composition c;
        c.title = "Answered";
        addTrack(c, "Lead", TrackRole::Lead);
        addTrack(c, "Bass", TrackRole::Bass);
        const int pitches[] = {60, 65, 71};
        for (int i = 0; i < 3; ++i) {
            Note n;
            n.id = c.allocateId();
            n.start = static_cast<Tick>(i) * 480;
            n.duration = 480;
            n.pitch = pitches[i];
            c.tracks[0].notes.push_back(n);
        }
        play(c, 1, 1, 12, 2, 36);
        return c;
    }
    Song song{song12()};
    std::string madeOn, id, hash;

    Answered() { answer(); }
    std::string head() { return song.head().revision.id.str(); }
    void answer() {
        madeOn = head();
        const Answer a = song.studio({"motif", "answer", "--track", std::to_string(song.notes().tracks[0].id), "--start-bar", "0", "--end-bar", "1", "--at-bar", "8",
                                      "--semitones", "5", "--base-revision", madeOn});
        EXPECT(a.code == 0, "the answer waits: " + a.text());
        id = a.result()["proposal"]["id"].asString();
        hash = a.result()["proposal"]["candidate_hash"].asString();
    }
    void rewriteSource() {
        song.edit("bar 1 is D4 D4 D4", [](Composition& c) {
            for (Note& n : c.tracks[0].notes)
                if (n.start < 1920) n.pitch = 62;
        });
    }
    Json listed() {
        const Answer a = song.studio({"proposals", "check"});
        for (const Json& p : a.result()["proposals"].asArray())
            if (p["proposal"].asString() == id) return p;
        EXPECT(false, "the answer is listed: " + a.text());
        return {};
    }
    // Both ways: on the version the person reviewed, with the merge option, or on the newest one without it.
    Answer accept(bool merge) {
        return merge ? song.studio({"proposals", "accept", id, "--base", madeOn, "--merge-stale"}) : song.studio({"proposals", "accept", id, "--base", head()});
    }
    std::vector<int> inBar9() {
        std::vector<int> out;
        const Composition now = song.notes();  // kept: a loop over a part of the returned song would read it after it is gone
        for (const Note& n : now.tracks[0].notes)
            if (n.start >= 8 * 1920) out.push_back(n.pitch);
        return out;
    }
};

const std::vector<int> kAnswer{65, 70, 76}, kNewAnswer{67, 67, 67};

void refused() {
    Answered a;
    a.rewriteSource();
    const Json row = a.listed();
    EXPECT(row["state"].asString() == "stale" && row["code"].asString() == "ws.proposal.context_stale" && row["detail"].asString() == kChanged, "the list says it: " + row.dump());
    const std::string before = a.head();
    for (const bool merge : {true, false}) {
        const Answer r = a.accept(merge);
        EXPECT(r.code == 7 && r.error() == "ws.proposal.context_stale", std::string(merge ? "with" : "without") + " the merge option it is refused: " + r.text());
        EXPECT(r.env["error"]["message"].asString().find(kChanged + "; make the answer again; nothing was changed") != std::string::npos, "with the reason: " + r.text());
        EXPECT(a.head() == before && a.inBar9().empty(), "the song is unchanged");
    }
    a.answer();  // made again from the new bar 1
    const Answer again = a.accept(false);
    EXPECT(again.code == 0 && a.inBar9() == kNewAnswer, "the new answer is accepted: " + again.text());
}

void elsewhere() {
    {
        Answered a;
        a.song.edit("a bass note", [](Composition& c) { c.tracks[1].notes[0].pitch += 2; });
        a.song.edit("the lead in bar 5", [](Composition& c) { play(c, 0, 5, 5, 1, 72); });
        EXPECT(a.listed()["state"].asString() == "fits", "other bars and parts do not count: " + a.listed().dump());
        const Answer r = a.accept(true);
        EXPECT(r.code == 0 && r.result()["applied"].asBool() && a.inBar9() == kAnswer, "it is accepted: " + r.text());
    }
    {
        Answered a;
        a.rewriteSource();
        a.song.edit("and back", [](Composition& c) {
            for (std::size_t i = 0; i < 3; ++i) c.tracks[0].notes[i].pitch = std::vector<int>{60, 65, 71}[i];
        });
        const Answer r = a.accept(true);
        EXPECT(r.code == 0 && a.inBar9() == kAnswer, "changed and changed back is no change: " + r.text());
    }
}

// The text that names the source bars is the one that earlier programs stored.
void older() {
    Answered a;
    const auto stored = a.song.service().revisionMetadata(a.id);
    EXPECT(stored.ok() && stored->scope == "answer of bars 1-1 at bar 9 (real +5)", "the stored text: " + (stored.ok() ? stored->scope : std::string("none")));
}

void promoted() {
    for (const bool changed : {true, false}) {
        Answered a;
        if (changed) a.rewriteSource();
        else a.song.edit("a bass note", [](Composition& c) { c.tracks[1].notes[0].pitch += 2; });
        const Answer r = a.song.studio({"branch", "promote", "--promote", "--branch", "main", "--candidate", a.id, "--hash", a.hash, "--base-revision", a.head()});
        EXPECT(r.code == 0 && a.inBar9() == kAnswer, "a promotion stays the person's decision: " + r.text());
        const bool named = r.result()["changed_since_draft"].asString().find("The answer was made from bar 1 of \"Lead\", and bar 1 has changed since.") != std::string::npos;
        EXPECT(named == changed, "it names the bars only when they changed: " + r.text());
    }
}

}  // namespace

MG_TEST_MAIN_ARGS(answer_source_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    try {
        if (mode == "refused") refused();
        else if (mode == "elsewhere") elsewhere();
        else if (mode == "older") older();
        else if (mode == "promoted") promoted();
        else {
            std::printf("usage: answer_source_check refused|elsewhere|older|promoted\n");
            return 2;
        }
    } catch (const std::exception& e) {
        std::printf("FAIL exception: %s\n", e.what());
        return 1;
    }
    return finish("answer_source_check", mode);
}
