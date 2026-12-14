// Qt-free MG-1072 distinctness check (refactor group F20-AC02), linking only mg_core. Planted pairs: metadata-only differences (track
// name, note ids, event order inside one tick, programs and controls) give equal keys; one-event differences (onset,
// pitch, velocity, duration, tempo) give different keys; a scoped key ignores notes outside the scope and keeps tempo and
// meter. Diversity input: the first built-in MG-1068 recipe with at least two roles composed with seeds 1..6; its groups
// are cross-checked by an independent pairwise comparison written here, and an event report (no audio, no rating) is
// written to the work folder given as argv[1] (default: the current directory). A dev variant job with a planted
// duplicate (same events, other note order and ids) marks the later index, counts distinct results, keeps sameAs, and an
// older result record without the new members still loads (key derived for the view only, stored bytes untouched).
// VariantJobService::difference gives counts from the evaluation and the bars of the patch. No provider, no network.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <regex>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/generators/recipes.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/parallel_roles.h"
#include "midigenesis/orchestration/proposal_detail.h"
#include "midigenesis/orchestration/variant_jobs.h"
#include "session_mode_fixture.h"

using namespace mg;
using namespace mg::orch;
using namespace mg::ws;

#define VD_CHECK(x) do { if (!(x)) return std::string("check failed: ") + #x + " (line " + std::to_string(__LINE__) + ")"; } while (0)

namespace {

std::string g_work = ".";

Composition baseSong() {
    Composition c = mgtest::modeSong();
    Track keys;
    keys.id = c.allocateId();
    keys.name = "Keys";
    keys.role = TrackRole::Chords;
    keys.channel = 1;
    for (int b = 0; b < 8; ++b) {
        for (int p : {60, 64, 67}) {  // three notes in one tick per bar
            Note n;
            n.id = c.allocateId();
            n.start = b * mgtest::kModeBar;
            n.duration = mgtest::kModeBar;
            n.pitch = p;
            n.velocity = 80;
            keys.notes.push_back(n);
        }
    }
    c.tracks.push_back(keys);
    return c;
}

Track& track(Composition& c, const std::string& name) {
    for (auto& t : c.tracks)
        if (t.name == name) return t;
    return c.tracks.front();
}

std::string keyMetadata() {
    const Composition a = baseSong();
    const std::string ka = distinctKey(a);
    VD_CHECK(std::regex_match(ka, std::regex("^ev1:[0-9a-f]{64}$")));
    VD_CHECK(ka == distinctKey(baseSong()));
    {  // track name, colour-free metadata, title
        Composition b = a;
        track(b, "Keys").name = "Piano";
        b.title = "Other title";
        VD_CHECK(distinctKey(b) == ka);
    }
    {  // note ids
        Composition b = a;
        for (auto& t : b.tracks)
            for (auto& n : t.notes) n.id += 1000;
        VD_CHECK(distinctKey(b) == ka);
    }
    {  // event order inside one tick
        Composition b = a;
        auto& notes = track(b, "Keys").notes;
        std::reverse(notes.begin(), notes.end());
        VD_CHECK(distinctKey(b) == ka);
    }
    {  // program and controls are aligned by the A/B pair, not part of the key
        Composition b = a;
        track(b, "Keys").program = 5;
        track(b, "Keys").controls.push_back(ControlEvent{0, ControlType::ControlChange, 7, 90});
        VD_CHECK(distinctKey(b) == ka);
    }
    std::printf("variant_distinct_check: R8F20-AC02 metadata-only pairs share a key\n");
    return {};
}

std::string keyOneEvent() {
    const Composition a = baseSong();
    const std::string ka = distinctKey(a);
    auto changed = [&](auto f) {
        Composition b = a;
        f(track(b, "Keys").notes[4]);
        return distinctKey(b);
    };
    VD_CHECK(changed([](Note& n) { n.start += 1; }) != ka);
    VD_CHECK(changed([](Note& n) { n.pitch += 1; }) != ka);
    VD_CHECK(changed([](Note& n) { n.velocity += 1; }) != ka);
    VD_CHECK(changed([](Note& n) { n.duration += 1; }) != ka);
    Composition t = a;
    t.timeMap.setTempo(2 * mgtest::kModeBar, 100.0);
    VD_CHECK(distinctKey(t) != ka);
    Composition ch = a;
    track(ch, "Keys").channel = 2;
    VD_CHECK(distinctKey(ch) != ka);
    std::printf("variant_distinct_check: R8F20-AC02 one-event differences give different keys\n");
    return {};
}

std::string keyScope() {
    const Composition a = baseSong();
    const IngestScope scope = IngestScope::bars("bass", 5, 6, {"Bass"});
    const std::string ka = distinctKey(a, scope);
    {  // outside the bars
        Composition b = a;
        track(b, "Bass").notes[0].pitch += 2;
        VD_CHECK(distinctKey(b, scope) == ka);
        VD_CHECK(distinctKey(b) != distinctKey(a));
    }
    {  // another track
        Composition b = a;
        track(b, "Keys").notes[12].pitch += 2;  // bar 5
        VD_CHECK(distinctKey(b, scope) == ka);
    }
    {  // inside the scope
        Composition b = a;
        track(b, "Bass").notes[4].pitch += 2;  // bar 5
        VD_CHECK(distinctKey(b, scope) != ka);
    }
    {  // tempo and meter stay whole under a scope
        Composition b = a;
        b.timeMap.setMeter(10, 3, 4);
        VD_CHECK(distinctKey(b, scope) != ka);
    }
    const std::string lines = canonicalEventLines(a, scope);
    VD_CHECK(lines.find("n|") != std::string::npos && lines.find("t|0|") != std::string::npos && lines.back() != '\n');
    std::printf("variant_distinct_check: R8F20-AC02 scoped key\n");
    return {};
}

// The independent comparison: sorted note tuples by track order plus the tempo list.
using Tuple = std::tuple<std::size_t, int, Tick, Tick, int, int>;
std::pair<std::vector<Tuple>, std::vector<std::pair<Tick, std::uint32_t>>> events(const Composition& c) {
    std::vector<Tuple> v;
    for (std::size_t i = 0; i < c.tracks.size(); ++i)
        for (const auto& n : c.tracks[i].notes) v.emplace_back(i, c.tracks[i].channel, n.start, n.duration, n.pitch, n.velocity);
    std::sort(v.begin(), v.end());
    std::vector<std::pair<Tick, std::uint32_t>> t;
    for (const auto& x : c.timeMap.tempos()) t.emplace_back(x.tick, x.microsPerQuarter);
    return {v, t};
}

std::string recipeDiversity() {
    const gen::Recipe* recipe = nullptr;
    for (const auto& r : gen::RecipeCatalog::builtin().recipes())
        if (r.roles.size() >= 2) {
            recipe = &r;
            break;
        }
    VD_CHECK(recipe != nullptr);
    std::vector<Composition> songs;
    std::vector<std::string> keys;
    for (std::uint64_t seed = 1; seed <= 6; ++seed) {
        gen::RecipeComposeOptions o;
        o.seed = seed;
        auto r = gen::composeRecipe(*recipe, o);
        VD_CHECK(r.ok());
        songs.push_back(r.value().composition);
        keys.push_back(distinctKey(songs.back(), std::nullopt, TrackKeying::Order));
    }
    // Groups by key versus groups by the independent comparison.
    std::vector<int> groupOf(songs.size(), -1), indepOf(songs.size(), -1);
    std::vector<std::string> groupKeys;
    for (std::size_t i = 0; i < songs.size(); ++i) {
        auto it = std::find(groupKeys.begin(), groupKeys.end(), keys[i]);
        if (it == groupKeys.end()) {
            groupKeys.push_back(keys[i]);
            groupOf[i] = static_cast<int>(groupKeys.size()) - 1;
        } else {
            groupOf[i] = static_cast<int>(it - groupKeys.begin());
        }
    }
    int indepGroups = 0;
    for (std::size_t i = 0; i < songs.size(); ++i) {
        for (std::size_t j = 0; j < i && indepOf[i] < 0; ++j)
            if (events(songs[i]) == events(songs[j])) indepOf[i] = indepOf[j];
        if (indepOf[i] < 0) indepOf[i] = indepGroups++;
    }
    VD_CHECK(indepGroups == static_cast<int>(groupKeys.size()));
    for (std::size_t i = 0; i < songs.size(); ++i)
        for (std::size_t j = 0; j < songs.size(); ++j) VD_CHECK((groupOf[i] == groupOf[j]) == (indepOf[i] == indepOf[j]));
    // Determinism of the input: the same seed composes the same events.
    {
        gen::RecipeComposeOptions o;
        o.seed = 1;
        VD_CHECK(distinctKey(gen::composeRecipe(*recipe, o).value().composition, std::nullopt, TrackKeying::Order) == keys[0]);
    }
    // Event report: per seed key, group, note count and the first canonical line that differs from group 1's first member.
    std::error_code ec;
    std::filesystem::create_directories(g_work, ec);
    const auto path = std::filesystem::path(g_work) / "event-report.txt";
    std::ofstream out(path, std::ios::binary);
    VD_CHECK(out.good());
    out << "MG-1072 R8F20-AC02 event report: recipe " << recipe->id << ", seeds 1..6, key " << kDistinctKeyPrefix
        << " (canonical events, track order). No audio, no rating.\n";
    const std::string firstLines = canonicalEventLines(songs[0], std::nullopt, TrackKeying::Order);
    for (std::size_t i = 0; i < songs.size(); ++i) {
        std::size_t notes = 0;
        for (const auto& t : songs[i].tracks) notes += t.notes.size();
        out << "seed " << (i + 1) << " | " << keys[i] << " | group " << (groupOf[i] + 1) << " | notes " << notes << " | ";
        const bool first = std::find(groupOf.begin(), groupOf.begin() + static_cast<long>(i), groupOf[i]) == groupOf.begin() + static_cast<long>(i);
        if (!first) {
            out << "same as group " << (groupOf[i] + 1) << "\n";
        } else if (groupOf[i] == 0) {
            out << "reference\n";
        } else {
            const std::string lines = canonicalEventLines(songs[i], std::nullopt, TrackKeying::Order);
            std::size_t a = 0, b = 0;
            std::string la, lb;
            while (true) {
                const auto ea = firstLines.find('\n', a), eb = lines.find('\n', b);
                la = firstLines.substr(a, ea == std::string::npos ? std::string::npos : ea - a);
                lb = lines.substr(b, eb == std::string::npos ? std::string::npos : eb - b);
                if (la != lb || ea == std::string::npos || eb == std::string::npos) break;
                a = ea + 1;
                b = eb + 1;
            }
            out << "first difference: " << lb << " (group 1: " << la << ")\n";
        }
    }
    out << "distinct " << groupKeys.size() << " of " << songs.size() << "\n";
    out.close();
    std::printf("variant_distinct_check: R8F20-AC02 recipe %s: %zu distinct of %zu (report %s)\n", recipe->id.c_str(), groupKeys.size(),
                songs.size(), path.string().c_str());
    return {};
}

struct World {
    MemoryWorkspaceStore store;
    IdGenerator ids;
    std::optional<WorkspaceService> song;
    std::optional<SessionService> sessions;
    std::optional<VariantJobService> jobs;
    SessionId sid;
    std::string error;
    World() {
        song.emplace(WorkspaceService::create(store, "distinct", ids).take());
        auto person = DocumentBridge::attach(*song).take();
        if (!person.edit(mgtest::modeSong(), "seed").ok()) error = "seed edit";
        sessions.emplace(store, ids, mgtest::StepClock{});
        auto s = mgtest::createModeSession(*sessions, SessionMode::Guided, "main");
        if (!s.ok()) error = s.error().code;
        else sid = s.value();
        jobs.emplace(*song, *sessions, ids, mgtest::StepClock{});
    }
    TaskId task(const std::string& key) { return mgtest::taskId(*sessions, sid, key); }
};

// Bars 5-12 task: index 0 adds A then B (one tick), index 1 adds B then A (same events, other ids and patch), index 2
// adds A and a note in bar 6.
VariantGenerator planted() {
    return [](const VariantWork& w) -> Result<VariantProduct> {
        const Tick bar5 = 4 * mgtest::kModeBar;
        const NoteAdd a{"Bass", 41, bar5 + 240, 240, 90}, b{"Bass", 45, bar5 + 240, 240, 90}, c{"Bass", 47, bar5 + mgtest::kModeBar + 480, 240, 90};
        NotePatch p;
        if (w.index == 0) p.add = {a, b};
        else if (w.index == 1) p.add = {b, a};
        else p.add = {a, c};
        VariantProduct out;
        out.roleResult = roleResultDocument("planted", {}, p);
        out.requests = 0;
        out.tokens = 0;
        return out;
    };
}

std::string jobDuplicates() {
    World w;
    VD_CHECK(w.error.empty());
    const TaskId t = w.task("bass@s02");
    VariantJobSpec spec;
    spec.task = t;
    spec.count = 3;
    spec.baseSeed = 21;
    spec.tracks = {"Bass"};
    auto job = w.jobs->request(spec, TaskActor::user());
    VD_CHECK(job.ok());
    auto done = w.jobs->run(job->id, planted(), TaskActor::user());
    VD_CHECK(done.ok());
    for (const auto& row : done->rows) VD_CHECK(row.state == VariantRowState::Stored && row.result->distinctKey.has_value());
    const auto& r0 = *done->rows[0].result;
    const auto& r1 = *done->rows[1].result;
    const auto& r2 = *done->rows[2].result;
    VD_CHECK(!r0.distinctAs && r1.distinctAs == 0 && !r2.distinctAs);
    VD_CHECK(*r0.distinctKey == *r1.distinctKey && *r0.distinctKey != *r2.distinctKey);
    // sameAs keeps its record-hash meaning.
    VD_CHECK(r1.sameAs.has_value() == (r1.candidate == r0.candidate));
    VD_CHECK(done->distinctCount() == 2 && done->unknownKeys() == 0);
    auto groups = done->distinctGroups();
    VD_CHECK(groups.size() == 2 && groups[0].members == std::vector<int>({0, 1}) && groups[1].members == std::vector<int>({2}));
    // The key equals the scoped key of the candidate version computed here.
    auto loaded = loadCandidate(*w.song, r2.candidate);
    VD_CHECK(loaded.ok());
    VD_CHECK(*r2.distinctKey == distinctKey(loaded->envelope.score, IngestScope::bars("bass", 5, 12, {}), TrackKeying::StableId) ||
             *r2.distinctKey == distinctKey(loaded->envelope.score, IngestScope::bars("bass", 5, 12, {"Bass"}), TrackKeying::StableId));
    // Difference: index 2 adds two notes in bars 5 and 6.
    auto diff = w.jobs->difference(r2);
    VD_CHECK(diff.ok());
    VD_CHECK(diff->added == loaded->record.evaluation.added && diff->removed == loaded->record.evaluation.removed &&
             diff->modified == loaded->record.evaluation.modified);
    VD_CHECK(diff->added == 2 && diff->fromBar == 5 && diff->toBar == 6);
    VariantResult notStored;
    notStored.outcome = VariantOutcome::Refused;
    auto bad = w.jobs->difference(notStored);
    VD_CHECK(!bad.ok() && bad.error().code == "orch.variant.not_stored");

    // An older record without the new members: a copy of the job and of result 2 with the members removed.
    std::string jobPayload, resultPayload;
    {
        auto evs = w.store.read().take()->eventsFor(t.str()).value();
        for (const auto& e : evs) {
            if (e.kind == kVariantJobEvent && e.id == job->id) jobPayload = e.payload;
            if (e.kind == kVariantResultEvent && e.payload.find("\"index\":2") != std::string::npos) resultPayload = e.payload;
        }
    }
    VD_CHECK(!jobPayload.empty() && !resultPayload.empty());
    VD_CHECK(resultPayload.find("\"distinct\"") != std::string::npos);
    std::string old = std::regex_replace(resultPayload, std::regex(",?\"distinct\":\"ev1:[0-9a-f]{64}\""), "");
    old = std::regex_replace(old, std::regex(",?\"distinctAs\":[0-9]+"), "");
    VD_CHECK(old.find("distinct") == std::string::npos);
    auto oldJob = w.ids.next<IdKind::Event>().take();
    old = std::regex_replace(old, std::regex(job->id.str()), oldJob.str());
    {
        auto tx = w.store.write().take();
        VD_CHECK(tx->appendEvent(EventRecord{oldJob, kVariantJobEvent, t.str(), jobPayload, utcNow()}).ok());
        VD_CHECK(tx->appendEvent(EventRecord{w.ids.next<IdKind::Event>().take(), kVariantResultEvent, t.str(), old, utcNow()}).ok());
        // FR-005: a second older record whose candidate cannot be loaded: its key cannot be derived (unknown).
        std::string lost = std::regex_replace(old, std::regex("\"index\":2"), "\"index\":0");
        lost = std::regex_replace(lost, std::regex(r2.candidate), std::string(64, '0'));
        VD_CHECK(lost != old);
        VD_CHECK(tx->appendEvent(EventRecord{w.ids.next<IdKind::Event>().take(), kVariantResultEvent, t.str(), lost, utcNow()}).ok());
        VD_CHECK(tx->commit().ok());
    }
    auto oldView = w.jobs->load(oldJob);
    VD_CHECK(oldView.ok());
    const auto& oldRow = oldView->rows[2];
    VD_CHECK(oldRow.result && oldRow.result->distinctKey && *oldRow.result->distinctKey == *r2.distinctKey);
    VD_CHECK(oldView->rows[0].state == VariantRowState::Stored && !oldView->rows[0].result->distinctKey);
    VD_CHECK(oldView->distinctCount() == 1 && oldView->unknownKeys() == 1);  // unknown, never distinct
    {  // the stored bytes are untouched by load
        auto evs = w.store.read().take()->eventsFor(t.str()).value();
        bool same = false;
        for (const auto& e : evs)
            if (e.kind == kVariantResultEvent && e.payload == old) same = true;
        VD_CHECK(same);
    }
    // FR-006: the job's stored results join the event report (appended after the recipe seeds).
    {
        std::ofstream out(std::filesystem::path(g_work) / "event-report.txt", std::ios::binary | std::ios::app);
        VD_CHECK(out.good());
        out << "dev variant job " << job->id.str() << " (planted duplicate), key " << kDistinctKeyPrefix << " (stable track ids, task scope)\n";
        const auto jobGroups = done->distinctGroups();
        std::string firstLines;
        for (const auto& row : done->rows) {
            auto cand = loadCandidate(*w.song, row.result->candidate);
            VD_CHECK(cand.ok());
            std::size_t notes = 0;
            for (const auto& tr : cand->envelope.score.tracks) notes += tr.notes.size();
            std::size_t g = 0;
            while (g < jobGroups.size() && jobGroups[g].key != *row.result->distinctKey) ++g;
            VD_CHECK(g < jobGroups.size());
            const std::string lines = canonicalEventLines(cand->envelope.score);
            out << "index " << row.index << " | " << *row.result->distinctKey << " | group " << (g + 1) << " | notes " << notes << " | ";
            if (jobGroups[g].members.front() != row.index) {
                out << "same as group " << (g + 1) << "\n";
            } else if (g == 0) {
                firstLines = lines;
                out << "reference\n";
            } else {
                std::size_t a = 0, b = 0;
                std::string la, lb;
                while (true) {
                    const auto ea = firstLines.find('\n', a), eb = lines.find('\n', b);
                    la = firstLines.substr(a, ea == std::string::npos ? std::string::npos : ea - a);
                    lb = lines.substr(b, eb == std::string::npos ? std::string::npos : eb - b);
                    if (la != lb || ea == std::string::npos || eb == std::string::npos) break;
                    a = ea + 1;
                    b = eb + 1;
                }
                out << "first difference: " << lb << " (group 1: " << la << ")\n";
            }
        }
        out << "distinct " << jobGroups.size() << " of " << done->stored() << " stored\n";
    }
    std::printf("variant_distinct_check: R8F20-AC02 job duplicates marked (2 distinct of 3 stored), difference bars 5-6\n");
    return {};
}

}  // namespace

MG_TEST_MAIN_ARGS(variant_distinct_check, int argc, char** argv) {
    if (argc > 1) g_work = argv[1];
    struct Case {
        const char* name;
        std::string (*run)();
    };
    static const Case cases[] = {
        {"metadata-only pairs", keyMetadata},
        {"one-event differences", keyOneEvent},
        {"scoped key", keyScope},
        {"recipe diversity and event report", recipeDiversity},
        {"job duplicates, groups, difference and older records", jobDuplicates},
    };
    for (const auto& c : cases) {
        std::string err;
        try {
            err = c.run();
        } catch (const std::exception& e) {
            err = std::string("exception: ") + e.what();
        }
        if (!err.empty()) {
            std::fprintf(stderr, "variant_distinct_check: %s: %s\n", c.name, err.c_str());
            return 1;
        }
        std::printf("variant_distinct_check: %s passed\n", c.name);
    }
    std::printf("variant_distinct_check: OK\n");
    return 0;
}
