// Qt-free check of MG-1276: one MGL plan realised by concurrent per-track role jobs and by one whole-song job, both
// scored and merge-checked (spec specs/1276-mg-1276-concurrent-role-realisation-from-one-mgl-plan). Cases: ac1 (both
// arms report three track scores and a merge check; a planted Lead/Pads parallel-fifths answer is found by the
// concurrent arm's merge check and absent without it; two runs give equal digests), ac2 (dry plan sends nothing; a
// non-mock provider is refused with 0 sends, dry and run; an invalid plan is refused; a quarantined answer scores 0
// notes and the arm still reports its merge check). Mock providers only; no network. Argument: the plan fixture.
#include "mg_test_main.h"
#include <atomic>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/orchestration/concurrent_realisation.h"
#include "midigenesis/orchestration/parallel_roles.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { if (res_.ok()) std::fprintf(stderr, "unexpected success\n"); else if (res_.error().code != (c)) std::fprintf(stderr, "code %s: %s\n", res_.error().code.c_str(), res_.error().message.c_str()); return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg;
using namespace mg::orch;
constexpr Tick kBar = 1920;  // PPQ 480, 4/4

std::vector<std::string> requestedTracks(const ai::StructuredRequest& req) {
    std::vector<std::string> out;
    if (req.turns.empty()) return out;
    const std::string& t = req.turns.front().text;
    auto p = t.find("tracks=");
    if (p == std::string::npos) return out;
    p += 7;
    const auto e = t.find(' ', p);
    std::stringstream ss(t.substr(p, e == std::string::npos ? std::string::npos : e - p));
    std::string name;
    while (std::getline(ss, name, ',')) out.push_back(name);
    return out;
}

// Answers each request with notes for the tracks it names. clash: Lead and Pads move in parallel fifths.
// Bass and Lead never move in parallel fifths, so the calm and clash answers differ only in the Pads part.
// Drums get a kick per bar. garbage: the Bass request is answered with text that is not JSON.
// wrongTrack: the Bass request is answered with a Lead note (outside the job's scope).
class RealiseMock final : public ai::ModelProvider {
public:
    RealiseMock(bool clash, bool mock = true, bool wrongTrack = false, bool garbage = false)
        : clash_(clash), mock_(mock), wrong_(wrongTrack), garbage_(garbage) {}
    std::string name() const override { return "realise-mock"; }
    bool isMock() const override { return mock_; }
    ai::ProviderCapabilities capabilities() const override { return ai::offlineCapabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        sends.fetch_add(1);
        NotePatch p;
        for (const auto& t : requestedTracks(req)) {
            for (int b = 0; b < 8; ++b) {
                const Tick at = b * kBar;
                if (t == "Bass") {
                    if (wrong_) { p.add.push_back(NoteAdd{"Lead", 79, at, 960, 80}); continue; }
                    const int roots[] = {36, 33, 41, 43, 36, 33, 41, 43};
                    p.add.push_back(NoteAdd{"Bass", roots[b], at, kBar, 90});
                } else if (t == "Drums") {
                    p.add.push_back(NoteAdd{"Drums", 36, at, 480, 100});
                } else if (t == "Lead") {
                    const int lead[] = {72, 72, 72, 71, 72, 72, 72, 71};
                    p.add.push_back(NoteAdd{"Lead", lead[b], at, kBar, 90});
                } else if (t == "Pads") {
                    // clash: a fifth below the lead, moving with it; otherwise one held note (no parallel motion).
                    const int lead[] = {72, 72, 72, 71, 72, 72, 72, 71};
                    const int pad = clash_ ? lead[b] - 7 : 64;
                    p.add.push_back(NoteAdd{"Pads", pad, at, kBar, 70});
                }
            }
        }
        ai::StructuredResponse r;
        r.ok = true;
        r.text = roleResultDocument("realised", {}, p).dump();
        if (garbage_ && requestedTracks(req).front() == "Bass") r.text = "here are your notes";
        r.providerName = name();
        return r;
    }
    std::atomic<int> sends{0};

private:
    bool clash_, mock_, wrong_, garbage_;
};

std::string gPlan;

bool hasKind(const ArmReport& a, const std::string& kind) {
    for (const auto& k : a.mergeCheck.keys)
        if (k.rfind("semantic:" + kind + ":", 0) == 0) return true;
    return false;
}

int caseAc1() {
    RealiseMock m(true);
    auto r = runConcurrentRealisation(gPlan, m);
    if (!r.ok()) std::fprintf(stderr, "%s: %s\n", r.error().code.c_str(), r.error().message.c_str());
    CHECK(r.ok());
    for (const ArmReport* a : {&r->concurrent, &r->single}) {
        CHECK(a->tracks.size() == 3 && a->mergeCheck.ran);
        CHECK(a->tracks[0].track == "Bass" && a->tracks[1].track == "Pads" && a->tracks[2].track == "Lead");
        for (const auto& t : a->tracks) {
            if (t.notes != 8 || t.outcome != "merged") std::fprintf(stderr, "%s %s: %zu notes, %s\n", a->arm.c_str(), t.track.c_str(), t.notes, t.outcome.c_str());
            CHECK(t.notes == 8 && t.outcome == "merged" && t.chordToneTime.has_value());
        }
    }
    CHECK(r->concurrent.plannedCalls == 3 && r->concurrent.calls == 3);
    CHECK(r->single.plannedCalls == 1 && r->single.calls == 1);
    CHECK(hasKind(r->concurrent, "parallel_fifths"));
    // Planted contrast: without the clash the merge check finds no parallel fifths.
    RealiseMock calm(false);
    auto c = runConcurrentRealisation(gPlan, calm);
    CHECK(c.ok() && !hasKind(c->concurrent, "parallel_fifths"));
    // Determinism.
    RealiseMock again(true);
    auto r2 = runConcurrentRealisation(gPlan, again, RealisationOptions{false, 2});
    CHECK(r2.ok() && r2->digest() == r->digest());
    const auto j = realisationReportJson(r.value()).dump();
    CHECK(j.find("\"arm\":\"concurrent\"") != std::string::npos && j.find("\"merge_check\"") != std::string::npos);
    std::printf("ac1: both arms scored (3 tracks) and merge-checked; planted Lead/Pads fifths found (%zu findings), absent without; digest stable\n",
                r->concurrent.mergeCheck.findings);
    return 0;
}

int caseAc2() {
    RealiseMock m(false);
    auto dry = runConcurrentRealisation(gPlan, m, RealisationOptions{true, 4});
    CHECK(dry.ok() && dry->dryPlan && dry->concurrent.plannedCalls == 3 && dry->single.plannedCalls == 1);
    CHECK(dry->concurrent.calls == 0 && dry->single.calls == 0 && m.sends.load() == 0);
    RealiseMock real(false, /*mock=*/false);
    CHECK(CODE(runConcurrentRealisation(gPlan, real, RealisationOptions{true, 4}), "orch.realise.not_offline"));
    CHECK(CODE(runConcurrentRealisation(gPlan, real), "orch.realise.not_offline"));
    CHECK(real.sends.load() == 0);
    CHECK(CODE(runConcurrentRealisation("MGL 1\nTRACK {", m), "orch.realise.plan"));
    CHECK(CODE(runConcurrentRealisation("MGL 1\nCOMPOSITION \"Empty\"\nPPQ 480\nTEMPO 96\nKEY C_MAJOR\nMETER 4/4\nSECTION A 2 BARS\nHARMONY { C | G }\n", m),
               "orch.realise.no_tracks"));
    CHECK(m.sends.load() == 0);
    RealiseMock wrong(false, true, /*wrongTrack=*/true);
    auto q = runConcurrentRealisation(gPlan, wrong);
    CHECK(q.ok() && q->concurrent.tracks[0].track == "Bass");
    CHECK(q->concurrent.tracks[0].notes == 0 && q->concurrent.tracks[0].outcome == "quarantined");
    CHECK(q->concurrent.mergeCheck.ran);
    // A reply that is not a role result is quarantined too, in both arms.
    RealiseMock text(false, true, false, /*garbage=*/true);
    auto g = runConcurrentRealisation(gPlan, text);
    CHECK(g.ok() && g->concurrent.tracks[0].outcome == "quarantined" && g->concurrent.tracks[0].notes == 0);
    CHECK(g->concurrent.tracks[2].outcome == "merged" && g->concurrent.mergeCheck.ran);
    CHECK(g->single.tracks[0].outcome == "quarantined" && g->single.mergeCheck.ran);
    // Percussion is realised but has no chord-tone share.
    RealiseMock drums(false);
    auto d = runConcurrentRealisation(gPlan + "TRACK Drums { ROLE drums; CHANNEL 10; PROGRAM 0 }\n", drums);
    if (!d.ok()) std::fprintf(stderr, "%s: %s\n", d.error().code.c_str(), d.error().message.c_str());
    CHECK(d.ok() && d->concurrent.tracks.size() == 4 && d->concurrent.calls == 4);
    CHECK(d->concurrent.tracks[3].notes == 8 && d->concurrent.tracks[3].role == "rhythm_specialist");
    CHECK(!d->concurrent.tracks[3].chordToneTime.has_value());
    std::printf("ac2: dry plan sends nothing; non-mock refused with 0 sends; bad and track-less plans refused; quarantined Bass scores 0 notes; drums have no chord share\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(concurrent_realisation_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: concurrent_realisation_check <plan.mgl>\n");
        return 1;
    }
    std::ifstream in(argv[1], std::ios::binary);
    std::stringstream ss;
    ss << in.rdbuf();
    gPlan = ss.str();
    if (gPlan.empty()) {
        std::fprintf(stderr, "cannot read %s\n", argv[1]);
        return 1;
    }
    if (caseAc1() != 0) return 1;
    if (caseAc2() != 0) return 1;
    std::printf("concurrent_realisation_check: OK\n");
    return 0;
}
