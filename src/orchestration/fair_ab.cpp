// MG-1384 fair A/B pair. See fair_ab.h.
#include "midigenesis/orchestration/fair_ab.h"

#include <algorithm>

#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/contextual_actions.h"

namespace mg::orch {

namespace {

constexpr const char* kPlainWords = "plain generation";

// The model label of side B's job names the setting, so the stored record says how the candidate was made.
std::string settingLabel(FairSetting s) { return "native, " + std::string(fairSettingWords(s)); }

void readMethod(const VariantJobSpec& spec, CandidateOrigin& out) {
    out.made = SideMethod::Other;
    out.method = spec.providerBacked() ? "model " + spec.model : spec.model;
    if (spec.providerBacked()) return;
    if (spec.model == kNativeVariantEngine) {
        out.made = SideMethod::Plain;
        out.method = kPlainWords;
    }
    for (FairSetting s : {FairSetting::FitsTracks, FairSetting::FitsTracksMotif})
        if (spec.model == settingLabel(s)) {
            out.made = s == FairSetting::FitsTracks ? SideMethod::FitsTracks : SideMethod::FitsTracksMotif;
            out.method = std::string(fairSettingWords(s));
        }
}

std::string barsWords(const CandidateOrigin& o) {
    if (o.wholeSong) return "whole song";
    if (o.fromBar == o.toBar) return "bar " + std::to_string(o.fromBar);
    return "bars " + std::to_string(o.fromBar) + "-" + std::to_string(o.toBar);
}

Result<SessionView> sessionOf(ws::WorkspaceService& song, SessionService& sessions, const ws::TaskId& task, bool& found) {
    found = false;
    std::optional<ws::SessionId> id;
    {
        auto reader = song.store().read();
        if (!reader.ok()) return reader.error();
        auto row = reader.value()->task(task);
        if (!row.ok()) return row.error();
        if (row.value()) id = row.value()->session;
    }
    if (!id) return SessionView{};
    found = true;
    return sessions.load(*id);
}

// Every job record that names the candidate, oldest first; one entry with recorded = false when there is none.
Result<std::vector<CandidateOrigin>> originsOf(ws::WorkspaceService& song, SessionService& sessions, std::string_view recordHash) {
    auto c = loadCandidate(song, recordHash);
    if (!c.ok()) return c.error();
    CandidateOrigin none;
    none.baseRevision = c.value().record.baseRevision.str();
    std::vector<CandidateOrigin> all;
    const ws::TaskId task = c.value().record.task;
    bool found = false;
    auto session = sessionOf(song, sessions, task, found);
    if (!session.ok()) return session.error();
    if (!found) return std::vector<CandidateOrigin>{none};  // stored without a session: no job can have made it
    VariantJobService jobs(song, sessions);
    auto listed = jobs.list(task);
    if (!listed.ok()) return listed.error();
    for (const auto& job : listed.value())
        for (const auto& row : job.rows) {
            if (!row.result || row.result->outcome != VariantOutcome::Stored || row.result->candidate != recordHash) continue;
            CandidateOrigin out = none;
            out.recorded = true;
            out.seed = row.result->seed;
            out.tracks = job.spec.tracks;
            readMethod(job.spec, out);
            const auto* t = session.value().task(task);
            out.wholeSong = !t || t->region.song;
            if (!out.wholeSong) {
                out.fromBar = t->region.fromBar;
                out.toBar = t->region.toBar;
            }
            all.push_back(std::move(out));
        }
    if (all.empty()) all.push_back(none);
    return all;
}

bool sameMusic(const CandidateRecord& a, const CandidateRecord& b) { return a.resultHash == b.resultHash || a.candidateHash == b.candidateHash; }

}  // namespace

std::string_view fairSettingName(FairSetting s) { return s == FairSetting::FitsTracksMotif ? "fits-tracks-motif" : "fits-tracks"; }

std::string_view fairSettingWords(FairSetting s) {
    return s == FairSetting::FitsTracksMotif ? "fits the other tracks and repeats the song's motif" : "fits the other tracks";
}

std::string CandidateOrigin::text(std::string_view side) const {
    std::string t(side);
    if (!recorded) return t + ": no seed recorded";
    t += ": seed " + std::to_string(seed) + (tracks.size() == 1 ? ", track " : ", tracks ");
    for (std::size_t i = 0; i < tracks.size(); ++i) t += (i ? " and " : "") + tracks[i];
    return t + ", " + barsWords(*this) + ", " + method;
}

std::string FairVerdict::text() const {
    if (fair) return "Fair pair: same seed, track, bars and starting version, and one setting differs.";
    std::string t = "Not a fair pair: ";
    for (std::size_t i = 0; i < differences.size(); ++i) t += (i ? ", " : "") + differences[i];
    return t + ".";
}

FairVerdict judgeFairness(const CandidateOrigin& a, const CandidateOrigin& b) {
    FairVerdict v;
    if (!a.recorded) v.differences.push_back("no seed is recorded for A");
    if (!b.recorded) v.differences.push_back("no seed is recorded for B");
    if (a.recorded && b.recorded) {
        if (a.seed != b.seed) v.differences.push_back("the seeds differ");
        if (a.tracks != b.tracks) v.differences.push_back("the tracks differ");
        if (a.wholeSong != b.wholeSong || (!a.wholeSong && (a.fromBar != b.fromBar || a.toBar != b.toBar))) v.differences.push_back("the bars differ");
        if (a.baseRevision != b.baseRevision) v.differences.push_back("the starting versions differ");
        if (a.made == SideMethod::Other) v.differences.push_back("A was made in another way (" + a.method + ")");
        if (b.made == SideMethod::Other) v.differences.push_back("B was made in another way (" + b.method + ")");
        if (a.made != SideMethod::Other && b.made != SideMethod::Other) {
            if (a.made == b.made) v.differences.push_back("both sides were made the same way");
            else if (a.made != SideMethod::FitsTracks && b.made != SideMethod::FitsTracks)
                v.differences.push_back("two settings differ (fitting the other tracks and repeating the motif)");
        }
    }
    v.fair = v.differences.empty();
    return v;
}

Result<CandidateOrigin> candidateOrigin(ws::WorkspaceService& song, SessionService& sessions, std::string_view recordHash) {
    auto all = originsOf(song, sessions, recordHash);
    if (!all.ok()) return all.error();
    return all.value().front();
}

Result<std::pair<CandidateOrigin, CandidateOrigin>> pairOrigins(ws::WorkspaceService& song, SessionService& sessions, std::string_view recordA,
                                                                std::string_view recordB) {
    auto as = originsOf(song, sessions, recordA), bs = originsOf(song, sessions, recordB);
    if (!as.ok()) return as.error();
    if (!bs.ok()) return bs.error();
    for (const auto& a : as.value())
        for (const auto& b : bs.value())
            if (judgeFairness(a, b).fair) return std::pair{a, b};
    return std::pair{as.value().front(), bs.value().front()};
}

Result<FairPair> makeFairPair(ws::WorkspaceService& song, SessionService& sessions, std::string_view branch, const FairPairRequest& request,
                              const TaskActor& actor, ws::IdGenerator& ids, VariantJobService::Clock clock) {
    auto head = song.snapshot(branch);
    if (!head.ok()) return head.error();
    const Composition& score = head.value().envelope.score;
    const auto track = std::find_if(score.tracks.begin(), score.tracks.end(), [&](const Track& t) { return t.id == request.track; });
    if (track == score.tracks.end()) return Error{"fair_ab.track", "choose a track of the song"};
    if (std::count_if(score.tracks.begin(), score.tracks.end(), [&](const Track& t) { return t.name == track->name; }) > 1)
        return Error{"fair_ab.track_name", "more than one track is called '" + track->name + "'; give this track a name of its own first"};
    const bool whole = request.fromBar == 0 && request.toBar == 0;
    const int lastBar = std::max(1, score.totalBars());
    if (!whole && (request.fromBar < 1 || request.toBar < request.fromBar || request.toBar > lastBar))
        return Error{"fair_ab.bars", "choose bars from 1 to " + std::to_string(lastBar) + ", the first not after the last"};

    // The plain offline regeneration. It also sets up the task, so every side starts from the same version, track and bars.
    ContextActionRequest plain;
    plain.action = ContextActionKind::Regenerate;
    plain.target = whole ? ContextTargetKind::Track : ContextTargetKind::Section;
    plain.context.surface = ContextSurface::Timeline;
    plain.context.tracks = {request.track};
    plain.context.activeTrack = request.track;
    plain.context.fromBar = request.fromBar;
    plain.context.toBar = request.toBar;
    plain.seed = request.seed;
    ContextActionService actions(song, sessions, ids, clock);
    auto preview = actions.preview(branch, plain, false);
    if (!preview.ok()) return preview.error();
    auto made = actions.create(branch, plain, preview.value().digest, actor);
    if (!made.ok()) {
        if (made.error().code != "ctx.no_change") return made.error();
        return Error{"fair_ab.side_a", "the plain version could not be made: " + made.error().message};
    }
    if (made.value().candidates.empty())
        return Error{"fair_ab.side_a", "the plain version could not be made (" + made.value().code + ")"};
    FairPair pair;
    pair.task = made.value().task;
    const std::string plainHash = made.value().candidates.front();

    // The sides with a setting: jobs on the same task with the same seed.
    VariantJobService jobs(song, sessions, ids, clock);
    auto withSetting = [&](FairSetting setting) -> Result<std::string> {
        VariantJobSpec spec;
        spec.task = pair.task;
        spec.count = 1;
        spec.baseSeed = request.seed;
        spec.tracks = {track->name};
        spec.model = settingLabel(setting);
        auto job = jobs.request(spec, actor);
        if (!job.ok()) return job.error();
        NativeVariantOptions options;
        options.contextAware = true;
        options.motif = setting == FairSetting::FitsTracksMotif;
        auto ran = jobs.run(job.value().id, nativeVariantGenerator(options), actor);
        if (!ran.ok()) return ran.error();
        const auto& row = ran.value().rows.front();
        if (!row.result || row.result->outcome != VariantOutcome::Stored)
            return Error{row.result ? row.result->code : std::string("not run"), "it was not stored (" + (row.result ? row.result->code : std::string("not run")) + ")"};
        return row.result->candidate;
    };
    std::string kept = "; side A is kept as an ordinary candidate";
    pair.a = plainHash;
    if (request.setting == FairSetting::FitsTracksMotif) {
        pair.plain = plainHash;
        kept = "; the candidates made so far are kept as ordinary ones";
        auto a = withSetting(FairSetting::FitsTracks);
        if (!a.ok()) return Error{"fair_ab.side_a", "the version without the motif could not be made: " + a.error().message + kept};
        pair.a = a.value();
    }
    auto sideB = withSetting(request.setting);
    if (!sideB.ok()) return Error{"fair_ab.side_b", "the version with the setting could not be made: " + sideB.error().message + kept};
    pair.b = sideB.value();

    // The claim is read back from the records.
    auto read = pairOrigins(song, sessions, pair.a, pair.b);
    if (!read.ok()) return read.error();
    const auto& [a, b] = read.value();
    if (const auto verdict = judgeFairness(a, b); !verdict.fair) return Error{"fair_ab.side_b", verdict.text() + kept};
    pair.seed = a.seed;
    auto ca = loadCandidate(song, pair.a), cb = loadCandidate(song, pair.b);
    if (!ca.ok()) return ca.error();
    if (!cb.ok()) return cb.error();
    pair.sameNotes = sameMusic(ca.value().record, cb.value().record);
    return pair;
}

}  // namespace mg::orch
