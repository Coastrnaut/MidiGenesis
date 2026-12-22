// MG-2480 (backlog.r8_207.ac01, backlog.r8_207.ac02; extends MG-388, with MG-488 and MG-690). Qt-free, offline, no
// provider. Spec: specs/2480-mg-2480-extends-mg-388-candidate-promotion-privacy-provider-consent.
//   ac01: the consent preview's shared-field rows are read from the request itself. For one song and one brief, the
//         summary-only request (MG-179) and the selected-bars request (MG-488) are previewed and each preview is compared
//         with an independent walk of its own request: every part the request carries has its row, no row names a part
//         it does not carry, and the counts agree. The two previews differ exactly as FR-005 says. With the title shared
//         song-wide and a private region over bars 1-2 of the selected track, the title row is there, none of the
//         region's notes are in the request and only their count is shown as withheld. A planted fixed, hand-written
//         list fails the same comparison.
//   ac02: a promotion refused for conflicts keeps every conflict's kind, identity and reason beside the incoming,
//         ancestor and target revisions and the candidate in its report, and writes nothing; a clean promotion keeps
//         its lineage (candidate as second parent, a promote decision naming the candidate's hash) after reopening.
#include "mg_test_main.h"

#include <cstdio>
#include <exception>
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/ai/context_scope.h"
#include "midigenesis/ai/privacy.h"
#include "midigenesis/core/score.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/merge_action.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "midigenesis/workspace/workbench_bridge.h"

using mg::Json;
using namespace mg::ai;

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {

// 8 bars of 4/4 at 480 PPQ: BASS and KEYS, one note per beat, two sections, a chord per bar.
mg::Composition song() {
    mg::Composition c;
    c.title = "Planted Title 2480";
    for (int i = 0; i < 2; ++i) {
        mg::Section s;
        s.label = i == 0 ? "verse" : "chorus";
        s.type = s.label;
        s.startBar = i * 4;
        s.bars = 4;
        s.energy = 0.5;
        c.sections.push_back(s);
    }
    for (int bar = 0; bar < 8; ++bar) {
        mg::ChordEvent ch;
        ch.start = bar * 1920;
        ch.duration = 1920;
        ch.symbol = bar % 2 ? "F" : "C";
        ch.roman = bar % 2 ? "IV" : "I";
        c.chords.push_back(ch);
    }
    for (int k = 0; k < 2; ++k) {
        mg::Track t;
        t.id = c.allocateId();
        t.name = k == 0 ? "Bass" : "Keys";
        t.role = k == 0 ? mg::TrackRole::Bass : mg::TrackRole::Piano;
        for (int beat = 0; beat < 32; ++beat) {
            mg::Note n;
            n.id = c.allocateId();
            n.start = beat * 480;
            n.duration = 400;
            n.pitch = (k == 0 ? 36 : 60) + beat % 5;
            n.velocity = 80;
            t.notes.push_back(n);
        }
        c.tracks.push_back(t);
    }
    return c;
}

std::map<std::string, std::int64_t> byField(const std::vector<SharedFieldRow>& rows) {
    std::map<std::string, std::int64_t> m;
    for (const auto& r : rows) m[r.field] = r.count;
    return m;
}

// Independent walk of the scoped request: what it carries, by part, with counts.
std::map<std::string, std::int64_t> walkScoped(const Json& ctx) {
    std::map<std::string, std::int64_t> m;
    if (ctx["music"]["tempo"].isNumber()) m["tempo"] = 1;
    if (ctx["music"]["meter"].isString()) m["metre"] = 1;
    if (ctx["music"]["key"].isString()) m["key"] = 1;
    if (ctx["title"].isString()) m["title"] = 1;
    std::int64_t notes = 0;
    for (const auto& t : ctx["tracks"].asArray()) notes += static_cast<std::int64_t>(t["notes"].size());
    if (notes) m["note_events"] = notes;
    if (ctx["chords"].size()) m["chords"] = static_cast<std::int64_t>(ctx["chords"].size());
    if (ctx["sections"].size()) m["sections"] = static_cast<std::int64_t>(ctx["sections"].size());
    const Json& c = ctx["constraints"];
    const std::int64_t locks = static_cast<std::int64_t>(c["lockedTracks"].size() + c["lockedSections"].size()) + c["lockedNotes"].asInt() + c["lockedChords"].asInt();
    if (locks) m["locks"] = locks;
    if (c["user"].size()) m["constraints"] = static_cast<std::int64_t>(c["user"].size());
    if (ctx["song"]["sections"].size()) m["song_sections"] = static_cast<std::int64_t>(ctx["song"]["sections"].size());
    if (ctx["song"]["otherTracks"].size()) m["track_summaries"] = static_cast<std::int64_t>(ctx["song"]["otherTracks"].size());
    const std::int64_t w = ctx["withheld"]["privateTracks"].asInt() + ctx["withheld"]["privateNotes"].asInt();
    if (w) m["withheld"] = w;
    return m;
}

// Independent walk of the summary text.
std::map<std::string, std::int64_t> walkSummary(const std::string& text, const mg::Composition& c) {
    std::map<std::string, std::int64_t> m;
    if (text.find("tempo: ") == 0) m["tempo"] = 1;
    if (text.find("\nmeter: ") != std::string::npos) m["metre"] = 1;
    if (text.find("\nkey: ") != std::string::npos) m["key"] = 1;
    if (text.find("\ntitle: ") != std::string::npos && text.find("(title withheld)") == std::string::npos) m["title"] = 1;
    m["sections"] = static_cast<std::int64_t>(c.sections.size());
    m["chords"] = static_cast<std::int64_t>(c.chords.size());  // every chord falls in a section here
    m["track_summaries"] = static_cast<std::int64_t>(c.tracks.size());
    return m;
}

using Preview = std::function<std::vector<SharedFieldRow>(const Json& scoped, const std::string& summary, bool scopedSide)>;

int compareAll(const Preview& preview) {
    const mg::Composition c = song();
    const mg::StableId keys = c.tracks[1].id;
    PrivacyPolicy shared;
    shared.shareTitle = true;  // song-wide setting

    // Same brief, two requests: summary-only and selected-bars (KEYS, bars 1-4, one constraint).
    const std::string summary = minimalScoreContext(c, shared);
    ContextScope scope;
    scope.tracks = {keys};
    scope.startBar = 0;
    scope.bars = 4;
    scope.constraints = {"keep the left hand low"};
    auto scoped = buildScopedContext(c, scope, shared);
    CHECK(scoped.ok());

    const auto sumRows = byField(preview(Json(), summary, false));
    const auto scoRows = byField(preview(scoped->context, std::string(), true));
    CHECK(sumRows == walkSummary(summary, c));
    CHECK(scoRows == walkScoped(scoped->context));
    CHECK(!sumRows.count("note_events"));
    CHECK(scoRows.at("note_events") == 16 && scoRows.at("chords") == 4 && scoRows.at("sections") == 1 && scoRows.at("constraints") == 1);
    // FR-005: the selected-bars request adds note events and constraints (no locks or withheld here) and covers only the
    // selection's chords and sections; the summary-only request has every chord and section and every track summary.
    std::set<std::string> onlyScoped, onlySummary;
    for (const auto& [k, v] : scoRows)
        if (!sumRows.count(k)) onlyScoped.insert(k);
    for (const auto& [k, v] : sumRows)
        if (!scoRows.count(k)) onlySummary.insert(k);
    CHECK((onlyScoped == std::set<std::string>{"constraints", "note_events"}));
    CHECK((onlySummary == std::set<std::string>{"track_summaries"}));
    CHECK(sumRows.at("chords") == 8 && sumRows.at("sections") == 2);

    // Private region over bars 1-2 of KEYS with the title shared song-wide.
    ContextScope priv = scope;
    priv.privateRegions = {PrivateRegion{keys, 0, 2}};
    auto withRegion = buildScopedContext(c, priv, shared);
    CHECK(withRegion.ok());
    const auto rows = byField(preview(withRegion->context, std::string(), true));
    CHECK(rows == walkScoped(withRegion->context));
    CHECK(rows.count("title") == 1);                       // the song-wide setting is honoured for the title
    CHECK(rows.at("note_events") == 8);                    // bars 3-4 only
    CHECK(rows.at("withheld") == 8 && withRegion->withheldPrivateNotes == 8);  // counted, never sent
    for (const auto& t : withRegion->context["tracks"].asArray())
        for (const auto& n : t["notes"].asArray()) CHECK(n.asArray()[0].asInt() >= 2);  // no note of bars 1-2 (0-based 0..1)
    std::printf("summary-only:\n%sselected bars, private region:\n%s", sharedFieldsText(preview(Json(), summary, false)).c_str(),
                sharedFieldsText(preview(withRegion->context, std::string(), true)).c_str());
    return 0;
}

int ac01() {
    if (compareAll([](const Json& scoped, const std::string& summary, bool scopedSide) {
            return scopedSide ? scopedContextFields(scoped) : summaryContextFields(summary);
        }))
        return 1;
    // Planted: a fixed, hand-written list (what a preview without the MG-2480 rows would have to claim).
    std::fprintf(stderr, "(planted hand-written list follows: one CHECK failure is expected)\n");
    CHECK(compareAll([](const Json&, const std::string&, bool) {
              return std::vector<SharedFieldRow>{{"tempo", "", 1}, {"metre", "", 1}, {"key", "", 1}, {"note_events", "", 1}};
          }) != 0);
    return 0;
}

// ---------------- ac02 ----------------
using namespace mg::ws;

mg::Composition lead(int bar1) {
    mg::Composition c;
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int bar = 0; bar < 4; ++bar) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = bar * 1920;
        n.duration = 960;
        n.pitch = 60 + bar + (bar == 1 ? bar1 : 0);
        n.velocity = 90;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

bool commitScore(WorkspaceService& svc, const mg::Composition& score) {
    auto head = svc.snapshot("main");
    if (!head.ok()) return false;
    ChangeRequest r;
    r.branch = "main";
    r.baseToken = head->token.str();
    r.proposed = envelopeFromScore(score).value();
    r.kind = ChangeKind::ManualEdit;
    r.reason = "fixture edit";
    return svc.commit(r, Actor::user()).ok();
}

int ac02() {
    // Refused: the candidate moves bar 2 up 5; main then moves the same note up 7.
    {
        MemoryWorkspaceStore store;
        auto svc = WorkspaceService::create(store, "Promotion 2480");
        CHECK(svc.ok());
        CHECK(commitScore(svc.value(), lead(0)));
        auto head = svc->snapshot("main");
        CHECK(head.ok());
        auto cand = saveCandidate(svc.value(), head.value(), "assistant/c", envelopeFromScore(lead(5)).value(), "assistant", "bar 2 up");
        CHECK(cand.ok());
        CHECK(commitScore(svc.value(), lead(7)));
        auto target = svc->snapshot("main");
        CHECK(target.ok());
        const auto seqBefore = store.read().value()->maxSequence().value();
        const auto decisionsBefore = store.read().value()->decisions(1000).value().size();
        MergeActionRequest req;
        req.promote = true;
        req.into = "main";
        req.candidate = cand->revision.str();
        req.candidateHash = cand->hash;
        req.apply = true;
        req.baseToken = target->token.str();
        req.label = "promote 2480";
        const auto out = runMergeAction(svc.value(), req);
        CHECK(!out.ok() && out.error->code == "ws.merge.conflicts");
        CHECK(out.report.has_value());
        const Json& r = *out.report;
        CHECK(r["conflicts"].isArray() && r["conflicts"].size() >= 1);
        for (const auto& cf : r["conflicts"].asArray())
            CHECK(cf["kind"].isString() && !cf["kind"].asString().empty() && cf["identity"].isString() && cf["reason"].isString() &&
                  !cf["reason"].asString().empty());
        CHECK(r["incoming_revision"].asString() == cand->revision.str());
        CHECK(r["ancestor_revision"].isString() && r["ancestor_revision"].asString() == head->revision.id.str());
        CHECK(r["target"]["revision"].asString() == target->revision.id.str());
        CHECK(r["candidate"]["revision"].asString() == cand->revision.str() && r["candidate"]["hash"].asString() == cand->hash);
        CHECK(store.read().value()->maxSequence().value() == seqBefore);                 // nothing written
        CHECK(store.read().value()->decisions(1000).value().size() == decisionsBefore);
        std::printf("refused promotion: %zu conflict(s), first reason '%s'; nothing written\n", r["conflicts"].size(),
                    r["conflicts"].asArray()[0]["reason"].asString().c_str());
    }
    // Committed: a clean candidate (bar 2) promoted while main is unchanged; lineage kept after reopening.
    {
        MemoryWorkspaceStore store;
        std::string candRev, candHash, newRev;
        {
            auto svc = WorkspaceService::create(store, "Promotion 2480 clean");
            CHECK(svc.ok());
            CHECK(commitScore(svc.value(), lead(0)));
            auto head = svc->snapshot("main");
            CHECK(head.ok());
            auto cand = saveCandidate(svc.value(), head.value(), "assistant/c", envelopeFromScore(lead(5)).value(), "assistant", "bar 2 up");
            CHECK(cand.ok());
            candRev = cand->revision.str();
            candHash = cand->hash;
            MergeActionRequest req;
            req.promote = true;
            req.into = "main";
            req.candidate = candRev;
            req.candidateHash = candHash;
            req.apply = true;
            req.baseToken = head->token.str();
            req.label = "promote 2480";
            const auto out = runMergeAction(svc.value(), req);
            if (!out.ok()) std::fprintf(stderr, "promotion refused: %s %s\n", out.error->code.c_str(), out.error->message.c_str());
            CHECK(out.ok() && out.committed.has_value());
            newRev = out.committed->revision.str();
        }
        auto reopened = WorkspaceService::open(store);
        CHECK(reopened.ok());
        auto reader = store.read();
        CHECK(reader.ok());
        auto rev = reader.value()->revision(RevisionId::parse(newRev).value());
        CHECK(rev.ok() && rev.value().has_value());
        CHECK(rev.value()->parents.size() == 2 && rev.value()->parents[1].str() == candRev);
        bool decision = false;
        for (const auto& d : reader.value()->decisions(1000).value())
            if (d.kind == DecisionKind::Promote && d.resultRevision && d.resultRevision->str() == newRev && d.rationale.find(candHash) != std::string::npos)
                decision = true;
        CHECK(decision);
        std::printf("committed promotion: second parent is the candidate, promote decision names its hash (after reopening)\n");
    }
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(shared_fields_preview_check, int argc, char** argv) {
    const std::string part = argc > 1 ? argv[1] : "";
    try {
        if (part == "ac01") {
            if (ac01()) return 1;
        } else if (part == "ac02") {
            if (ac02()) return 1;
        } else {
            std::fprintf(stderr, "usage: shared_fields_preview_check ac01|ac02\n");
            return 2;
        }
    } catch (const std::exception& e) {
        std::fprintf(stderr, "unexpected exception: %s\n", e.what());
        return 1;
    }
    std::printf("shared_fields_preview_check: OK\n");
    return 0;
}
