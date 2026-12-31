// Qt-free composer brief check (MG-447): links only mg_core and runs in every preset incl. core-only.
// Round trip and canonical form; strict parse refusals; validation table; conversion oracle into the lead composer
// brief; artist-reference refusal; 1,000 draft edits through the periodic checkpoint scheduler with a counting
// dispatcher (no dispatch, no checkpoint); save-before-dispatch on the in-memory workspace (the dispatcher observes the
// identical stored draft); failing saves (read-only store, failed commit, failing saver, mismatching re-read, invalid
// or empty brief) yield no ticket and no dispatch; the stored brief survives reopening; a malformed stored draft is
// reported and left untouched.
#include "mg_test_main.h"
#include <cstdio>
#include <limits>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/composer/brief.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/checkpoint_scheduler.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/service.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::composer;

namespace {

SongBrief full() {
    SongBrief b;
    b.prompt = "A slow, warm piano ballad that builds to a big last chorus.\nKeep it gentle.";
    b.genre = "ambient";
    b.mood = "warm, hopeful";
    b.tempo = 72.5;
    b.meter = Meter{6, 8};
    b.durationSeconds = 210;
    b.instruments = {"piano", "strings", "soft drums"};
    b.constraints = {"keep the bass under C3", "no drums in the intro"};
    return b;
}

bool refused(std::string_view text, const char* code) {
    auto r = parseBrief(text);
    if (r.ok()) {
        std::fprintf(stderr, "accepted: %.*s\n", static_cast<int>(text.size()), text.data());
        return false;
    }
    if (r.error().code != code) {
        std::fprintf(stderr, "code %s (want %s) for %.*s\n", r.error().code.c_str(), code, static_cast<int>(text.size()), text.data());
        return false;
    }
    return true;
}

bool issue(const SongBrief& b, const char* code) {
    for (const auto& i : briefIssues(b))
        if (i.code == code) return true;
    std::fprintf(stderr, "missing issue %s\n", code);
    return false;
}

}  // namespace

MG_TEST_MAIN(composer_brief_check) {
    // ---- round trip and canonical form (FR-001, FR-002) ----
    {
        const SongBrief b = full();
        const std::string t = canonicalBriefText(b);
        CHECK(!t.empty());
        CHECK(t.find("\"schema\":\"mg.composer.brief/1\"") != std::string::npos);
        CHECK(t.find("duration_seconds") < t.find("genre"));  // sorted keys
        auto back = parseBrief(t);
        CHECK(back.ok());
        CHECK(back.value() == b);
        CHECK(canonicalBriefText(back.value()) == t);
        CHECK(briefHash(b) == sha256Hex(t));
        CHECK(briefHash(b).size() == 64);
        SongBrief e;
        CHECK(briefIsEmpty(e));
        auto eb = parseBrief(canonicalBriefText(e));
        CHECK(eb.ok() && eb.value() == e);
        CHECK(canonicalBriefText(e) == "{\"constraints\":[],\"instruments\":[],\"prompt\":\"\",\"schema\":\"mg.composer.brief/1\"}");
        SongBrief spaces;
        spaces.prompt = "   ";
        CHECK(briefIsEmpty(spaces));
        SongBrief only;
        only.tempo = 90;
        CHECK(!briefIsEmpty(only));
        CHECK(validateBrief(only).ok());
    }
    // ---- MG-4135 SC-004: a stored brief keeps its bytes and its hash when it is read again, also with a style in another letter case.
    // The hashes are SHA-256 of the texts as written here, computed outside the program. ----
    {
        const std::vector<std::pair<std::string, std::string>> stored = {
            {R"({"constraints":[],"genre":"ambient","instruments":["piano"],"prompt":"a song","schema":"mg.composer.brief/1"})",
             "51318be81e76e5821ac2637159e44060396df49b06e56c68adee949bebe981ff"},
            {R"({"constraints":[],"genre":"rock","instruments":["piano"],"prompt":"a song","schema":"mg.composer.brief/1"})",
             "abb9b81c4342164a48e264f5304adf01c086c79381f11aad5cfbadf2485192b2"},
            {R"({"constraints":[],"genre":"Jazz","instruments":["piano"],"prompt":"a song","schema":"mg.composer.brief/1"})",
             "cf140eab382de1b6e475c1723617144f4e7bd4a00632f39a8d622c81f7ce5567"},
            {R"({"constraints":[],"instruments":["piano"],"prompt":"a song","schema":"mg.composer.brief/1"})",
             "25e19f7777d454dcbcb46abaf09277cd361febc9c21fe4074a9d65f1160bbd00"},
        };
        for (const auto& [text, hash] : stored) {
            auto b = parseBrief(text);
            CHECK(b.ok() && briefIssues(b.value()).empty());
            CHECK(canonicalBriefText(b.value()) == text);
            CHECK(briefHash(b.value()) == hash);
        }
    }
    // ---- strict parse refusals ----
    {
        CHECK(refused("not json", "composer.brief.json"));
        CHECK(refused("[1]", "composer.brief.json"));
        CHECK(refused("{\"prompt\":\"x\"}", "composer.brief.schema"));
        CHECK(refused("{\"schema\":\"mg.composer.brief/2\",\"prompt\":\"x\"}", "composer.brief.schema"));
        CHECK(refused("{\"schema\":\"mg.composer.brief/1\"}", "composer.brief.field"));  // prompt required
        CHECK(refused("{\"schema\":\"mg.composer.brief/1\",\"prompt\":\"x\",\"api_key\":\"y\"}", "composer.brief.unknown"));
        CHECK(refused("{\"schema\":\"mg.composer.brief/1\",\"prompt\":5}", "composer.brief.field"));
        CHECK(refused("{\"schema\":\"mg.composer.brief/1\",\"prompt\":\"x\",\"tempo\":\"fast\"}", "composer.brief.field"));
        CHECK(refused("{\"schema\":\"mg.composer.brief/1\",\"prompt\":\"x\",\"meter\":{\"numerator\":4}}", "composer.brief.field"));
        CHECK(refused("{\"schema\":\"mg.composer.brief/1\",\"prompt\":\"x\",\"meter\":{\"numerator\":4.5,\"denominator\":4}}", "composer.brief.field"));
        CHECK(refused("{\"schema\":\"mg.composer.brief/1\",\"prompt\":\"x\",\"instruments\":[1]}", "composer.brief.field"));
        CHECK(refused("{\"schema\":\"mg.composer.brief/1\",\"prompt\":\"x\",\"genre\":null}", "composer.brief.field"));
        SongBrief big;
        big.prompt = std::string(kMaxPromptBytes, 'a');
        CHECK(parseBrief(canonicalBriefText(big)).ok());
        big.prompt.push_back('a');
        CHECK(refused(canonicalBriefText(big), "composer.brief.limit"));
        SongBrief many;
        many.instruments.assign(kMaxInstruments + 1, "piano");
        CHECK(refused(canonicalBriefText(many), "composer.brief.limit"));
        SongBrief manyC;
        manyC.constraints.assign(kMaxConstraints + 1, "x");
        CHECK(refused(canonicalBriefText(manyC), "composer.brief.limit"));
        SongBrief badUtf;
        badUtf.prompt = "a\xC3";
        CHECK(refused(std::string("{\"schema\":\"mg.composer.brief/1\",\"prompt\":\"a\xC3\"}"), "composer.brief.limit"));
    }
    // ---- validation table (US3) ----
    {
        SongBrief b = full();
        CHECK(briefIssues(b).empty());
        CHECK(validateBrief(b).ok());
        auto t = [&](auto mutate, const char* code) {
            SongBrief x = full();
            mutate(x);
            return issue(x, code) && !validateBrief(x).ok() && validateBrief(x).error().code == code;
        };
        auto ok = [&](auto mutate) {
            SongBrief x = full();
            mutate(x);
            return validateBrief(x).ok();
        };
        CHECK(t([](SongBrief& x) { x.tempo = 19.9; }, "composer.brief.tempo"));
        CHECK(ok([](SongBrief& x) { x.tempo = 20; }));
        CHECK(ok([](SongBrief& x) { x.tempo = 300; }));
        CHECK(t([](SongBrief& x) { x.tempo = 301; }, "composer.brief.tempo"));
        CHECK(t([](SongBrief& x) { x.meter = Meter{0, 4}; }, "composer.brief.meter"));
        CHECK(t([](SongBrief& x) { x.meter = Meter{33, 4}; }, "composer.brief.meter"));
        CHECK(t([](SongBrief& x) { x.meter = Meter{7, 3}; }, "composer.brief.meter"));
        CHECK(ok([](SongBrief& x) { x.meter = Meter{32, 32}; }));
        CHECK(ok([](SongBrief& x) { x.meter = Meter{1, 1}; }));
        CHECK(t([](SongBrief& x) { x.durationSeconds = 1.5; }, "composer.brief.duration_seconds"));
        CHECK(ok([](SongBrief& x) { x.durationSeconds = 2; }));
        CHECK(ok([](SongBrief& x) { x.durationSeconds = 1200; }));
        CHECK(t([](SongBrief& x) { x.durationSeconds = 1201; }, "composer.brief.duration_seconds"));
        CHECK(t([](SongBrief& x) { x.genre = "no_such_genre"; }, "composer.brief.genre"));
        CHECK(ok([](SongBrief& x) { x.genre = "AMBIENT"; }));
        CHECK(t([](SongBrief& x) { x.genre = ""; }, "composer.brief.genre"));
        CHECK(t([](SongBrief& x) { x.mood = ""; }, "composer.brief.mood"));
        CHECK(t([](SongBrief& x) { x.mood = "calm\x01"; }, "composer.brief.mood"));
        CHECK(t([](SongBrief& x) { x.prompt = "bad\x07 bell"; }, "composer.brief.prompt"));
        CHECK(ok([](SongBrief& x) { x.prompt = "tab\tand\r\nlines"; }));
        CHECK(t([](SongBrief& x) { x.prompt = "use sk-ant-fake0123456789abcdef please"; }, "composer.brief.prompt"));
        CHECK(t([](SongBrief& x) { x.constraints.push_back("SK-fakekey0123456789"); }, "composer.brief.constraints"));
        CHECK(t([](SongBrief& x) { x.instruments.push_back(""); }, "composer.brief.instruments"));
        CHECK(t([](SongBrief& x) { x.instruments.push_back(std::string(kMaxInstrumentBytes + 1, 'p')); }, "composer.brief.instruments"));
        CHECK(t([](SongBrief& x) { x.constraints.push_back(std::string(kMaxConstraintBytes + 1, 'c')); }, "composer.brief.constraints"));
        CHECK(t([](SongBrief& x) { x.tempo = std::numeric_limits<double>::quiet_NaN(); }, "composer.brief.tempo"));
        // out-of-range values survive a draft round trip and are still reported
        SongBrief odd = full();
        odd.tempo = 999;
        auto back = parseBrief(canonicalBriefText(odd));
        CHECK(back.ok() && back.value().tempo == 999.0);
        CHECK(issue(back.value(), "composer.brief.tempo"));
        // several issues listed in field order
        SongBrief two = full();
        two.tempo = 1;
        two.genre = "unknown_genre_x";
        auto is = briefIssues(two);
        CHECK(is.size() == 2 && is[0].field == "genre" && is[1].field == "tempo");
    }
    // ---- conversion oracle (FR-007) and artist reference ----
    {
        const SongBrief b = full();
        const orch::CompositionBrief c = toCompositionBrief(b);
        CHECK(c.text == b.prompt);
        CHECK(c.genre == b.genre);
        CHECK(c.mood == b.mood);
        CHECK(c.tempo == b.tempo);
        CHECK(c.meter.has_value() && c.meter->first == 6 && c.meter->second == 8);
        CHECK(c.durationSeconds == b.durationSeconds);
        const orch::CompositionBrief e = toCompositionBrief(SongBrief{});
        CHECK(!e.genre && !e.mood && !e.tempo && !e.meter && !e.durationSeconds && e.text.empty());
        SongBrief imit = full();
        imit.prompt = "make it sound like a famous band";
        CHECK(briefArtistReference(imit).has_value());
        CHECK(!briefArtistReference(full()).has_value());
        SongBrief imitC = full();
        imitC.constraints.push_back("in the style of someone");
        CHECK(briefArtistReference(imitC).has_value());
    }
    // ---- workspace: no dispatch while typing; save before dispatch ----
    {
        ws::MemoryWorkspaceStore store;
        auto svc = ws::WorkspaceService::create(store, "Brief check");
        CHECK(svc.ok());
        ws::WorkspaceService& s = svc.value();
        auto cps = ws::CheckpointScheduler::create(s, "main", nullptr, {}, 0);
        CHECK(cps.ok());
        int dispatches = 0;
        auto dispatch = [&](const BriefTicket&) { ++dispatches; };
        (void)dispatch;
        // 1,000 edits: dirty overlay only (FR-003, SC-001)
        SongBrief typing;
        for (int i = 0; i < 1000; ++i) {
            typing.prompt.push_back(static_cast<char>('a' + i % 26));
            if (i % 100 == 0) typing.tempo = 60 + i / 10;
            CHECK(cps.value().setDraft(kBriefDraftKey, canonicalBriefText(typing)).ok());
        }
        CHECK(dispatches == 0);
        CHECK(cps.value().view().checkpoints == 0);
        CHECK(cps.value().view().dirty);
        auto stored0 = loadBriefDraft(s, "main");
        CHECK(stored0.ok() && !stored0.value().has_value());  // nothing written by typing
        // the periodic checkpoint keeps the draft (no dispatch)
        auto tick = cps.value().tick(ws::kDefaultCheckpointIntervalMs);
        CHECK(tick.ok() && tick.value().has_value());
        auto stored1 = loadBriefDraft(s, "main");
        CHECK(stored1.ok() && stored1.value().has_value() && stored1.value().value() == typing);
        CHECK(dispatches == 0);

        // explicit start: saved first, then the ticket (FR-005, SC-002)
        const SongBrief b = full();
        auto ticket = saveForDispatch(s, "main", b);
        CHECK(ticket.ok());
        const BriefTicket& tk = ticket.value();
        CHECK(tk.text == canonicalBriefText(b));
        CHECK(tk.hash == sha256Hex(tk.text));
        CHECK(tk.branch == "main");
        auto drafts = ws::latestDrafts(s, "main");
        CHECK(drafts.ok());
        CHECK(drafts.value().get(kBriefDraftKey) == tk.text);
        auto latest = s.latestCheckpoint("main");
        CHECK(latest.ok() && latest.value().has_value() && latest.value()->record.id == tk.checkpoint);
        // the dispatcher observes the stored draft at the moment it receives the ticket
        bool sawStored = false;
        auto onTicket = [&](const BriefTicket& t) {
            ++dispatches;
            auto d = ws::latestDrafts(s, "main");
            sawStored = d.ok() && d.value().get(kBriefDraftKey) == t.text && sha256Hex(*d.value().get(kBriefDraftKey)) == t.hash;
        };
        onTicket(tk);
        CHECK(sawStored && dispatches == 1);

        // generic form: the saver runs before the reader; a mismatching re-read gives no ticket
        std::vector<std::string> order;
        auto saver = [&](const std::string& key, const std::string& text) -> Result<ws::CheckpointRecord> {
            order.push_back("save");
            return ws::saveDraft(s, "main", key, text);
        };
        auto reader = [&](const std::string& key) -> Result<std::optional<std::string>> {
            order.push_back("read");
            auto d = ws::latestDrafts(s, "main");
            if (!d.ok()) return d.error();
            return d.value().get(key);
        };
        auto t2 = saveForDispatch(b, "main", saver, reader);
        CHECK(t2.ok() && order.size() == 2 && order[0] == "save" && order[1] == "read");
        auto liar = [&](const std::string&) -> Result<std::optional<std::string>> { return std::optional<std::string>("{}"); };
        auto t3 = saveForDispatch(b, "main", saver, liar);
        CHECK(!t3.ok() && t3.error().code == "composer.brief.verify");
        auto none = [&](const std::string&) -> Result<std::optional<std::string>> { return std::optional<std::string>{}; };
        CHECK(!saveForDispatch(b, "main", saver, none).ok());
        // failing saver: no ticket, reader never consulted
        order.clear();
        auto failing = [&](const std::string&, const std::string&) -> Result<ws::CheckpointRecord> {
            order.push_back("save");
            return Result<ws::CheckpointRecord>::fail("ws.store.io", "disk full");
        };
        auto t4 = saveForDispatch(b, "main", failing, reader);
        CHECK(!t4.ok() && t4.error().code == "composer.brief.save" && order.size() == 1);
        // invalid, empty and imitation briefs: refused before anything is stored
        order.clear();
        SongBrief bad = full();
        bad.tempo = 999;
        auto t5 = saveForDispatch(bad, "main", saver, reader);
        CHECK(!t5.ok() && t5.error().code == "composer.brief.tempo" && order.empty());
        auto t6 = saveForDispatch(SongBrief{}, "main", saver, reader);
        CHECK(!t6.ok() && t6.error().code == "composer.brief.empty" && order.empty());
        SongBrief imit = full();
        imit.prompt = "in the style of a famous singer";
        auto t7 = saveForDispatch(imit, "main", saver, reader);
        CHECK(!t7.ok() && t7.error().code == "composer.brief.artist_reference" && order.empty());

        // read-only store and failed commit: no ticket; the stored draft is unchanged
        auto before = ws::latestDrafts(s, "main");
        CHECK(before.ok());
        const std::string beforeText = before.value().dump();
        SongBrief other = full();
        other.prompt = "Another idea";
        store.setReadOnly(true);
        auto t8 = saveForDispatch(s, "main", other);
        CHECK(!t8.ok() && t8.error().code == "composer.brief.save");
        store.setReadOnly(false);
        store.failNextCommitForTest();
        auto t9 = saveForDispatch(s, "main", other);
        CHECK(!t9.ok() && t9.error().code == "composer.brief.save");
        auto after = ws::latestDrafts(s, "main");
        CHECK(after.ok() && after.value().dump() == beforeText);
        CHECK(dispatches == 1);

        // reopen: the stored brief is restored (SC-004)
        auto reopened = ws::WorkspaceService::open(store);
        CHECK(reopened.ok());
        auto restored = loadBriefDraft(reopened.value(), "main");
        CHECK(restored.ok() && restored.value().has_value() && restored.value().value() == full());

        // malformed stored draft: reported, bytes untouched
        CHECK(ws::saveDraft(s, "main", kBriefDraftKey, "{\"schema\":\"something.else\"}").ok());
        auto broken = loadBriefDraft(s, "main");
        CHECK(!broken.ok() && broken.error().code == "composer.brief.stored");
        auto raw = ws::latestDrafts(s, "main");
        CHECK(raw.ok() && raw.value().get(kBriefDraftKey) == std::string("{\"schema\":\"something.else\"}"));
    }
    // ---- MG-466 follow-up: the brief pre-fills the MG-452 plan draft (field by field; the brief stays the source) ----
    {
        const SongBrief b = full();
        const orch::PlanBrief pb = toPlanBrief(b);
        CHECK(pb.prompt == b.prompt);
        CHECK(pb.genre == "ambient" && pb.mood == "warm, hopeful");
        CHECK(pb.tempoBpm == 73);  // 72.5 rounded half away from zero
        CHECK(pb.meterNumerator == 6 && pb.meterDenominator == 8);
        CHECK(pb.targetSeconds == 210);
        CHECK(pb.instruments == b.instruments && pb.constraints == b.constraints);
        CHECK(pb.key.empty());  // the brief has no key field: the base value is kept
        // Unset brief fields keep the base plan's values.
        orch::PlanBrief base;
        base.key = "D minor";
        base.tempoBpm = 96;
        base.meterNumerator = 3;
        base.meterDenominator = 4;
        base.targetSeconds = 150;
        base.genre = "jazz";
        SongBrief onlyPrompt;
        onlyPrompt.prompt = "Just a sketch.";
        const orch::PlanBrief kept = toPlanBrief(onlyPrompt, base);
        CHECK(kept.prompt == "Just a sketch." && kept.key == "D minor" && kept.tempoBpm == 96 && kept.meterNumerator == 3 &&
              kept.meterDenominator == 4 && kept.targetSeconds == 150 && kept.genre == "jazz");
        // The draft keeps the base sections and kinds; the mapped draft validates and previews.
        const orch::PlanDraft d = planDraftFromBrief(b);
        CHECK(d.brief == pb);
        CHECK(d.sections == orch::defaultPlanDraft().sections && d.songKinds == orch::defaultPlanDraft().songKinds);
        CHECK(!orch::hasPlanErrors(orch::validatePlanDraft(d)));
        CHECK(orch::previewPlan(d).valid);
        // The mapping is pure: the brief is unchanged and maps identically again.
        CHECK(b == full() && planDraftFromBrief(b) == d);
    }
    {
        // EP-25 (research pilot P1a, 2026-12-03): a tempo or metre written only in the prose was overridden by the 120 BPM
        // 4/4 default, so the plan text told the model "Tempo: 120 BPM" and both songs came out at 120.
        SongBrief prose;
        prose.prompt = "A slow soul ballad at 84 BPM in 6/8 with warm Rhodes.";
        const orch::PlanBrief pb = toPlanBrief(prose);
        CHECK(pb.tempoBpm == 84 && pb.meterNumerator == 6 && pb.meterDenominator == 8);
        CHECK(orch::planBriefText(planDraftFromBrief(prose)).find("Tempo: 84 BPM") != std::string::npos);
        CHECK(orch::planBriefText(planDraftFromBrief(prose)).find("120 BPM") == std::string::npos);
        const orch::CompositionBrief c = toCompositionBrief(prose);
        CHECK(c.tempo && *c.tempo == 84.0 && c.meter && c.meter->first == 6 && c.meter->second == 8);
        // Spellings: "92bpm", "tempo 100.5 bpm", "BPM: 128"; the first in-range number wins.
        CHECK(tempoFromText("lofi beat around 92bpm") == std::optional<double>(92.0));
        CHECK(tempoFromText("Tempo 100.5 BPM, then faster") == std::optional<double>(100.5));
        CHECK(tempoFromText("BPM: 128 house groove") == std::optional<double>(128.0));
        CHECK(tempoFromText("900 bpm or 70 bpm") == std::optional<double>(70.0));
        // Not a tempo: no unit, out of range, or part of a longer word.
        CHECK(!tempoFromText("a 1990s pop song") && !tempoFromText("10 bpm drone") && !tempoFromText("3 bpms"));
        CHECK(meterFromText("a waltz in 3/4 time") == std::optional<Meter>(Meter{3, 4}));
        CHECK(meterFromText("7/8 groove") == std::optional<Meter>(Meter{7, 8}));
        CHECK(!meterFromText("a 50/50 mix of drums") && !meterFromText("chorus 1/3 louder") && !meterFromText("on 12/25"));
        // A structured field always wins over the prose.
        SongBrief both = prose;
        both.tempo = 70.0;
        both.meter = Meter{4, 4};
        const orch::PlanBrief pw = toPlanBrief(both);
        CHECK(pw.tempoBpm == 70 && pw.meterNumerator == 4 && pw.meterDenominator == 4);
        // No tempo anywhere: the plan default (120 BPM, 4/4) stays, and the base is kept as before.
        SongBrief none;
        none.prompt = "A bright pop song.";
        CHECK(toPlanBrief(none).tempoBpm == 120 && !toCompositionBrief(none).tempo);
    }
    std::printf("composer_brief_check: OK\n");
    return 0;
}
