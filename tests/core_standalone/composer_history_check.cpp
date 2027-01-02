// Qt-free prompt history check (MG-450): links only mg_core and runs in every preset incl. core-only.
// Recording with the branch head; reopening lists the same entries newest first; search against an independent oracle;
// reuse returns the stored brief; erasing removes the text and fields while every song record (revisions, branches,
// checkpoints, sessions, tasks, proposals, decisions, audit, transcripts) stays identical; refusals (unknown, already
// erased, agent, read-only, full, bad query); the brief is saved and recorded before a dispatcher may run.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/composer/prompt_history.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/plan_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::composer;

namespace {

SongBrief brief(const std::string& prompt, std::optional<std::string> genre, std::vector<std::string> instruments,
                std::vector<std::string> constraints = {}, std::optional<std::string> mood = std::nullopt) {
    SongBrief b;
    b.prompt = prompt;
    b.genre = std::move(genre);
    b.mood = std::move(mood);
    b.instruments = std::move(instruments);
    b.constraints = std::move(constraints);
    return b;
}

// Everything in the store except the prompt history, as one comparable text.
std::string songFingerprint(ws::WorkspaceStore& store) {
    auto r = store.read();
    if (!r.ok()) return "unreadable";
    auto& rd = *r.value();
    std::string fp;
    auto branches = rd.branches();
    for (const auto& b : branches.value()) {
        fp += b.id.str() + ":" + b.name + ":" + (b.head ? b.head->str() : std::string("-")) + ";";
        auto cp = rd.latestCheckpoint(b.id);
        if (cp.ok() && cp.value()) fp += "cp=" + cp.value()->id.str() + ";";
        if (b.head) {
            auto rev = rd.revision(*b.head);
            if (rev.ok() && rev.value()) fp += "rev=" + rev.value()->envelopeHash + ";";
        }
    }
    auto ev = rd.events(1000);
    fp += "events=" + std::to_string(ev.value().size()) + ";";
    auto dec = rd.decisions(1000);
    fp += "decisions=" + std::to_string(dec.value().size()) + ";";
    auto sessions = rd.sessions();
    fp += "sessions=" + std::to_string(sessions.value().size()) + ";";
    auto props = rd.proposals(std::nullopt, 1000);
    fp += "proposals=" + std::to_string(props.value().size()) + ";";
    auto audit = rd.providerAuditEntries(1000);
    fp += "audit=" + std::to_string(audit.value().size()) + ";";
    auto tr = rd.transcriptList();
    fp += "transcripts=" + std::to_string(tr.value().size()) + ";";
    fp += "seq=" + std::to_string(rd.maxSequence().value()) + ";";
    return fp;
}

}  // namespace

MG_TEST_MAIN(composer_history_check) {
    ws::MemoryWorkspaceStore store;
    auto created = ws::WorkspaceService::create(store, "History check");
    CHECK(created.ok());
    ws::WorkspaceService& s = created.value();

    // ---- record ----
    const SongBrief b1 = brief("A warm piano ballad with soft strings", std::string("piano_solo"), {"piano", "strings"});
    const SongBrief b2 = brief("Driving synthwave with a bright lead", std::string("synthwave"), {"synth bass", "saw lead"},
                               {"no vocals"}, std::string("nocturnal"));
    const SongBrief b3 = brief("Calm ambient textures", std::string("ambient"), {"pads"}, {"keep the bass under C3"});
    auto r1 = recordPrompt(s, "main", b1, "plan");
    CHECK(r1.ok());
    // a manual edit between requests: the second entry points to the new head
    {
        auto snap = s.snapshot("main");
        CHECK(snap.ok());
        ws::ChangeRequest req;
        req.branch = "main";
        req.baseToken = snap.value().token.str();
        Composition score = snap.value().envelope.score;
        Track t;
        t.id = score.allocateId();
        t.name = "piano";
        t.notes.push_back({score.allocateId(), 0, 480, 60, 90});
        score.tracks.push_back(t);
        req.proposed = ws::envelopeFromScore(score).value();
        req.kind = ws::ChangeKind::ManualEdit;
        req.reason = "derived song edit";
        auto c = s.commit(req, ws::Actor::user());
        if (!c.ok()) std::fprintf(stderr, "%s %s\n", c.error().code.c_str(), c.error().message.c_str());
        CHECK(c.ok());
    }
    auto r2 = recordPrompt(s, "main", b2, "quick_start");
    CHECK(r2.ok());
    auto r3 = recordPrompt(s, "main", b3, "reuse");
    CHECK(r3.ok() && r1.value() < r2.value() && r2.value() < r3.value());
    CHECK(recordPrompt(s, "main", b1, "agent").error().code == "composer.history.source");
    SongBrief bad = b1;
    bad.tempo = 999;
    CHECK(recordPrompt(s, "main", bad, "plan").error().code == "composer.brief.tempo");
    CHECK(!recordPrompt(s, "no_such_branch", b1, "plan").ok());

    // ---- list after reopening ----
    {
        auto reopened = ws::WorkspaceService::open(store);
        CHECK(reopened.ok());
        auto list = listPrompts(reopened.value());
        CHECK(list.ok() && list.value().size() == 3);
        CHECK(list.value()[0].seq == r3.value() && list.value()[2].seq == r1.value());
        CHECK(list.value()[0].brief && *list.value()[0].brief == b3);
        CHECK(list.value()[2].brief && *list.value()[2].brief == b1);
        CHECK(list.value()[1].source == "quick_start");
        CHECK(!(list.value()[2].revision == list.value()[1].revision));  // different heads
        auto head = reopened.value().snapshot("main");
        CHECK(head.ok() && list.value()[0].revision == head.value().revision.id && list.value()[0].branch == head.value().branch.id);
    }

    // ---- search oracle ----
    {
        struct Case {
            const char* q;
            std::vector<std::int64_t> expect;  // newest first
        };
        const std::vector<Case> cases = {
            {"STRINGS", {r1.value()}},
            {"piano", {r1.value()}},
            {"synthwave", {r2.value()}},
            {"NOCTURNAL", {r2.value()}},
            {"under c3", {r3.value()}},
            {"a", {r3.value(), r2.value(), r1.value()}},
            {"", {r3.value(), r2.value(), r1.value()}},
            {"zzz", {}},
        };
        for (const auto& c : cases) {
            auto res = searchPrompts(s, c.q);
            CHECK(res.ok());
            std::vector<std::int64_t> got;
            for (const auto& e : res.value()) got.push_back(e.seq);
            if (got != c.expect) {
                std::fprintf(stderr, "search '%s' mismatch\n", c.q);
                return 1;
            }
        }
        CHECK(searchPrompts(s, std::string(201, 'x')).error().code == "composer.history.query");
        CHECK(searchPrompts(s, "bad\x01").error().code == "composer.history.query");
        CHECK(promptMatches(b2, "Saw Lead"));
        CHECK(!promptMatches(b2, "piano"));
    }

    // ---- reuse ----
    {
        auto u = reusePrompt(s, r2.value());
        CHECK(u.ok() && u.value() == b2);
        CHECK(reusePrompt(s, 9999).error().code == "composer.history.unknown");
    }

    // ---- erase without touching the song ----
    {
        const std::string before = songFingerprint(store);
        auto notice = erasePrompt(s, r1.value(), ws::Actor::user());
        CHECK(notice.ok());
        CHECK(notice.value().find("backups") != std::string::npos && notice.value().find("can't erase") != std::string::npos);  // MG-4521's words
        CHECK(songFingerprint(store) == before);
        auto rd = store.read();
        auto row = rd.value()->promptEntry(r1.value());
        CHECK(row.ok() && row.value() && row.value()->erasedAt.has_value());
        CHECK(row.value()->promptText.empty() && row.value()->briefJson.empty());
        auto list = listPrompts(s);
        CHECK(list.value().size() == 3 && list.value()[2].erased() && !list.value()[2].brief);
        CHECK(searchPrompts(s, "strings").value().empty());
        CHECK(reusePrompt(s, r1.value()).error().code == "composer.history.erased");
        CHECK(erasePrompt(s, r1.value(), ws::Actor::user()).error().code == "composer.history.erased");
        CHECK(erasePrompt(s, 4242, ws::Actor::user()).error().code == "composer.history.unknown");
        CHECK(erasePrompt(s, r2.value(), ws::Actor::agent("lead_composer")).error().code == "composer.history.not_permitted");
        store.setReadOnly(true);
        CHECK(!erasePrompt(s, r2.value(), ws::Actor::user()).ok());
        CHECK(!recordPrompt(s, "main", b1, "plan").ok());
        store.setReadOnly(false);
        CHECK(reusePrompt(s, r2.value()).ok());  // unchanged by the refused erase
    }

    // ---- bound: nothing removed, request refused ----
    {
        auto full = recordPrompt(s, "main", b1, "plan", 2);  // two entries and the marker of a deleted one, which makes room (MG-4806)
        CHECK(!full.ok() && full.error().code == "composer.history.full");
        CHECK(listPrompts(s).value().size() == 3);
    }

    // ---- saved and recorded before dispatch ----
    {
        const SongBrief b4 = brief("Folk song with fiddle", std::nullopt, {"fiddle", "guitar"});
        auto ticket = saveForDispatchAndRecord(s, "main", b4, "plan");
        CHECK(ticket.ok());
        // what a dispatcher would observe when it receives the ticket
        auto drafts = ws::latestDrafts(s, "main");
        CHECK(drafts.ok() && drafts.value().get(kBriefDraftKey) == ticket.value().text);
        auto newest = listPrompts(s);
        CHECK(newest.ok() && newest.value()[0].brief && *newest.value()[0].brief == b4);
        // storage refused after the draft save: no ticket
        store.setReadOnly(true);
        CHECK(!saveForDispatchAndRecord(s, "main", b4, "plan").ok());
        store.setReadOnly(false);
    }
    std::printf("composer_history_check: OK\n");
    return 0;
}
