// MG-671 (R6-012) core.r6_recurrence_ceiling: Qt-free check of the exact-recurrence measure and the plan ceiling
// (midigenesis/evolution/campaign_guards.h) on planted lines (onsets on a sixteenth-note grid; a humanized copy still
// counts, a copy with a different onset rhythm does not): a line of one repeated note recurs fully (1.0), a scale
// does not recur (0.0), a motif followed by its exact copy gives 2 of 5 windows, a transposed copy does not count,
// fewer than 4 notes is unknown and never over a ceiling; the verdict flags a value above the ceiling (not one equal to
// it) with evolve.guard.recurrence_over_ceiling first; theme parsing accepts 0..1 and refuses the rest with
// campaign.bad_theme; campaign and staged configurations without the new fields print no `guard`/`theme` key (so their
// hashes are unchanged) and round-trip them when set.
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/evolution/campaign.h"
#include "midigenesis/evolution/campaign_guards.h"
#include "midigenesis/evolution/staged_campaign.h"

#define CHECK(x)                                                                         \
    do {                                                                                 \
        if (!(x)) {                                                                      \
            std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); \
            return 1;                                                                    \
        }                                                                                \
    } while (0)

namespace {
using namespace mg;
using namespace mg::evo;

std::vector<Note> line(const std::vector<int>& pitches, Tick step = 240) {
    std::vector<Note> out;
    Tick at = 0;
    for (int p : pitches) {
        Note n;
        n.start = at;
        n.duration = step;
        n.pitch = p;
        out.push_back(n);
        at += step;
    }
    return out;
}

Composition songOf(const std::vector<Note>& notes) {
    Composition c;
    Track t;
    t.name = "lead";
    t.role = TrackRole::Lead;
    t.notes = notes;
    c.tracks.push_back(t);
    return c;
}

bool near(double a, double b) { return std::fabs(a - b) < 1e-9; }

int measures() {
    auto same = exactRecurrenceOfLine(line({60, 60, 60, 60, 60, 60, 60, 60}));
    CHECK(same.known && same.windows == 5 && same.recurring == 5 && near(same.value, 1.0));
    auto scale = exactRecurrenceOfLine(line({60, 62, 64, 65, 67, 69, 71, 72}));
    CHECK(scale.known && scale.recurring == 0 && near(scale.value, 0.0));
    auto twice = exactRecurrenceOfLine(line({60, 64, 67, 72, 60, 64, 67, 72}));
    CHECK(twice.known && twice.windows == 5 && twice.recurring == 2 && near(twice.value, 0.4));
    auto transposed = exactRecurrenceOfLine(line({60, 64, 67, 72, 62, 66, 69, 74}));
    CHECK(transposed.known && transposed.recurring == 0);
    // Same pitches, different onset rhythm in the copy: not exact.
    auto rhythm = line({60, 64, 67, 72, 60, 64, 67, 72});
    for (std::size_t i = 5; i < rhythm.size(); ++i) rhythm[i].start = rhythm[4].start + static_cast<Tick>(i - 4) * 360;
    CHECK(exactRecurrenceOfLine(rhythm).recurring == 0);
    // Humanized copy (onsets moved by up to 15 ticks, gate changed): still the same notated motif.
    auto human = line({60, 64, 67, 72, 60, 64, 67, 72});
    const Tick jitter[] = {0, 12, -9, 15, -14, 7, 11, -6};
    for (std::size_t i = 0; i < human.size(); ++i) {
        human[i].start += jitter[i] + 15;
        human[i].duration = static_cast<Tick>(human[i].duration * (i % 2 ? 0.7 : 1.1));
    }
    CHECK(exactRecurrenceOfLine(human).recurring == 2);
    auto shortLine = exactRecurrenceOfLine(line({60, 62, 64}));
    CHECK(!shortLine.known && shortLine.windows == 0);
    // Whole-song form uses the melody line of the Lead track.
    auto song = exactRecurrence(songOf(line({60, 64, 67, 72, 60, 64, 67, 72})));
    CHECK(song.known && near(song.value, 0.4));
    return 0;
}

int verdicts() {
    const Composition rep = songOf(line({60, 64, 67, 72, 60, 64, 67, 72, 60, 64, 67, 72}));
    const auto metrics = analysis::computeMetrics(rep);
    const double value = exactRecurrence(rep).value;
    CHECK(value > 0.5);
    auto over = campaignGuardVerdict(rep, metrics, 0.5);
    CHECK(over.flagged && over.overCeiling && !over.codes.empty() && over.codes.front() == kRecurrenceCeilingCode);
    auto at = campaignGuardVerdict(rep, metrics, value);
    CHECK(!at.overCeiling);
    auto none = campaignGuardVerdict(rep, metrics, std::nullopt);
    CHECK(!none.overCeiling);
    for (const auto& code : none.codes) CHECK(code != kRecurrenceCeilingCode);
    const Composition tiny = songOf(line({60, 62, 64}));
    auto unknown = campaignGuardVerdict(tiny, analysis::computeMetrics(tiny), 0.0);
    CHECK(!unknown.recurrence.known && !unknown.overCeiling);
    return 0;
}

int themes() {
    Json ok = Json::object();
    ok["recurrenceCeiling"] = 0.6;
    auto p = parseThemeCeiling(ok, "campaign");
    CHECK(p.ok() && p.value() && near(*p.value(), 0.6));
    CHECK(parseThemeCeiling(Json(), "campaign").ok() && !parseThemeCeiling(Json(), "campaign").value());
    CHECK(parseThemeCeiling(Json::object(), "campaign").ok() && !parseThemeCeiling(Json::object(), "campaign").value());
    for (Json bad : {Json(-0.1), Json(1.5), Json("x")}) {
        Json t = Json::object();
        t["recurrenceCeiling"] = bad;
        auto r = parseThemeCeiling(t, "job 'a'");
        CHECK(!r.ok() && r.error().code == "campaign.bad_theme");
    }
    auto notObject = parseThemeCeiling(Json("high"), "campaign");
    CHECK(!notObject.ok() && notObject.error().code == "campaign.bad_theme");
    CHECK(near(themeJson(0.25)["recurrenceCeiling"].asDouble(), 0.25));
    return 0;
}

int configs() {
    CampaignConfig cfg;
    CampaignJob job;
    job.id = "a";
    job.request.preset = "synthwave";
    cfg.jobs.push_back(job);
    const Json plain = campaignToJson(cfg);
    CHECK(!plain.contains("guard") && !plain.contains("theme") && !plain["jobs"].asArray()[0].contains("theme"));
    CampaignConfig set = cfg;
    set.guard = false;
    set.recurrenceCeiling = 0.7;
    set.jobs[0].recurrenceCeiling = 0.55;
    const Json j = campaignToJson(set);
    CHECK(j.contains("guard") && !j["guard"].asBool(true) && j.contains("theme") && j["jobs"].asArray()[0].contains("theme"));
    auto back = campaignFromJson(j);
    CHECK(back.ok() && !back.value().guard && back.value().recurrenceCeiling && near(*back.value().recurrenceCeiling, 0.7));
    CHECK(back.value().jobs[0].recurrenceCeiling && near(*back.value().jobs[0].recurrenceCeiling, 0.55));
    CHECK(campaignConfigSha256(back.value()) == campaignConfigSha256(set));
    CHECK(campaignConfigSha256(set) != campaignConfigSha256(cfg));
    Json bad = j;
    bad["theme"]["recurrenceCeiling"] = 2.0;
    auto refused = campaignFromJson(bad);
    CHECK(!refused.ok() && refused.error().code == "campaign.bad_theme");

    StagedCampaignConfig st;
    StagedJob sj;
    sj.id = "s";
    sj.request.preset = "synthwave";
    st.jobs.push_back(sj);
    const Json sp = stagedCampaignToJson(st);
    CHECK(!sp.contains("guard") && !sp.contains("theme") && !sp["jobs"].asArray()[0].contains("theme"));
    st.guard = false;
    st.recurrenceCeiling = 0.8;
    st.jobs[0].recurrenceCeiling = 0.6;
    auto sb = stagedCampaignFromJson(stagedCampaignToJson(st));
    CHECK(sb.ok() && !sb.value().guard && sb.value().recurrenceCeiling && sb.value().jobs[0].recurrenceCeiling);
    CHECK(stagedCampaignSha256(sb.value()) == stagedCampaignSha256(st));
    Json sbad = stagedCampaignToJson(st);
    sbad["jobs"].mutArray()[0]["theme"]["recurrenceCeiling"] = "x";
    auto srefused = stagedCampaignFromJson(sbad);
    CHECK(!srefused.ok() && srefused.error().code == "campaign.config_invalid");
    return 0;
}

}  // namespace

MG_TEST_MAIN(r6_recurrence_ceiling_check) {
    if (int rc = measures()) return rc;
    if (int rc = verdicts()) return rc;
    if (int rc = themes()) return rc;
    if (int rc = configs()) return rc;
    std::printf("r6_recurrence_ceiling_check: OK\n");
    return 0;
}
