// MG-2531 (extends MG-487) Qt-free check, backlog.mg2531.ac01: the excluded-bar listing of a scoped payload names every bar
// the MG-488 context does not carry (outside the selection, private tracks, private regions), its text line says so, the
// context bytes are unchanged, and the cross-check against the context rejects three planted listings (one: a context cut at its note limit
// listed as fully sent, the behaviour before the 2026-12-22 review). Synthetic songs only:
// no provider, no key, no network; not evidence of any real run.
#include "mg_test_main.h"
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/ai/excluded_bars.h"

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

constexpr Tick kBar = 1920;  // 4/4 at 480 ppq

// perBar notes per bar on each of three tracks (song(bars) has one).
Composition denseSong(int bars, int perBar) {
    Composition c;
    c.title = "Dense";
    for (auto role : {TrackRole::Bass, TrackRole::Pad, TrackRole::Drums}) {
        Track t;
        t.id = c.allocateId();
        t.name = "t";
        t.role = role;
        for (int b = 0; b < bars; ++b)
            for (int i = 0; i < perBar; ++i) {
                Note n;
                n.id = c.allocateId();
                n.start = b * kBar + i * (kBar / perBar);
                n.duration = kBar / perBar / 2;
                n.pitch = 40 + i % 12;
                t.notes.push_back(n);
            }
        c.tracks.push_back(t);
    }
    return c;
}

Composition song(int bars) {
    Composition c;
    c.title = "Excluded";
    for (auto [name, role] : {std::pair<const char*, TrackRole>{"Low line", TrackRole::Bass}, {"Pads", TrackRole::Pad}, {"Kit", TrackRole::Drums}}) {
        Track t;
        t.id = c.allocateId();
        t.name = name;
        t.role = role;
        for (int b = 0; b < bars; ++b) {
            Note n;
            n.id = c.allocateId();
            n.start = b * kBar;
            n.duration = kBar / 2;
            n.pitch = 40 + b % 7;
            t.notes.push_back(n);
        }
        c.tracks.push_back(t);
    }
    return c;
}

// Independent oracle: per track reference, the 0-based bars that must be listed as withheld (outside the selection for
// every selected track, plus private tracks and regions inside it), computed bar by bar from the scope.
struct Expect {
    std::set<int> outside;
    std::map<std::string, std::set<int>> privateBars;  // ref -> bars (private track or region)
};
Expect oracle(const Composition& c, const ContextScope& s, const PrivacyPolicy& p) {
    Expect e;
    const int total = contextSongBars(c);
    const auto refs = contextTrackRefs(c, p);
    for (int b = 0; b < total; ++b) {
        const bool inSel = b >= s.startBar && (s.bars == 0 || b < s.startBar + s.bars);
        if (!inSel) {
            e.outside.insert(b);
            continue;
        }
        for (const auto& t : c.tracks) {
            bool sel = false, pt = false;
            for (auto id : s.tracks) sel = sel || id == t.id;
            for (auto id : s.privateTracks) pt = pt || id == t.id;
            if (!sel) continue;
            bool pr = pt;
            for (const auto& r : s.privateRegions)
                if ((r.track == 0 || r.track == t.id) && b >= r.startBar && (r.bars == 0 || b < r.startBar + r.bars)) pr = true;
            if (pr) e.privateBars[refs.at(t.id)].insert(b);
        }
    }
    return e;
}
Expect expand(const ExcludedBarListing& l) {
    Expect e;
    for (const auto& r : l.rows)
        for (int b = r.firstBar - 1; b < r.lastBar; ++b) {
            if (r.reason == "outside_selection") e.outside.insert(b);
            else if (r.reason != "note_limit") e.privateBars[r.track].insert(b);
        }
    return e;
}

struct Case {
    std::string label;
    ContextScope scope;
    PrivacyPolicy policy;
    std::string expectText;  // empty: not compared
};

}  // namespace

MG_TEST_MAIN(mg2531_excluded_bars_check) {
    const Composition c = song(20);
    const StableId bass = c.tracks[0].id, pads = c.tracks[1].id, kit = c.tracks[2].id;
    std::vector<Case> cases;
    {
        Case k{"middle with a private region", {}, {}, "Notes not sent: bars 1-4, 13-20 (outside the selection); bass 1 bars 7-8 (private)."};
        k.scope.tracks = {bass};
        k.scope.startBar = 4;
        k.scope.bars = 8;
        k.scope.privateRegions = {{bass, 6, 2}};
        cases.push_back(k);
    }
    {
        Case k{"whole song", {}, {}, "The notes of every bar of the selected tracks in bars 1-20 are sent."};
        k.scope.tracks = {bass, pads};
        cases.push_back(k);
    }
    {
        Case k{"start of the song", {}, {}, "Notes not sent: bars 9-20 (outside the selection)."};
        k.scope.tracks = {bass};
        k.scope.bars = 8;
        cases.push_back(k);
    }
    {
        Case k{"end of the song, past its end", {}, {}, "Notes not sent: bars 1-16 (outside the selection)."};
        k.scope.tracks = {pads};
        k.scope.startBar = 16;
        k.scope.bars = 10;
        cases.push_back(k);
    }
    {
        // Open-ended, track-0, overlapping and adjacent regions; a private selected track; a region on an unselected track;
        // track names shared (the references follow the sharing toggle).
        Case k{"regions and private track, names shared", {}, {}, ""};
        k.scope.tracks = {bass, pads, kit};
        k.scope.startBar = 2;
        k.scope.bars = 14;
        k.scope.privateTracks = {kit};
        k.scope.privateRegions = {{bass, 3, 2}, {bass, 5, 2}, {bass, 4, 1}, {0, 14, 0}, {pads, 9, 1}};
        k.policy.shareTrackNames = true;
        cases.push_back(k);
    }
    {
        Case k{"region on an unselected track", {}, {}, "Notes not sent: bars 1-2, 11-20 (outside the selection)."};
        k.scope.tracks = {bass};
        k.scope.startBar = 2;
        k.scope.bars = 8;
        k.scope.privateRegions = {{pads, 3, 4}};
        cases.push_back(k);
    }

    std::vector<std::pair<ExcludedBarListing, Json>> kept;
    for (const auto& k : cases) {
        auto before = buildScopedContext(c, k.scope, k.policy);
        auto l = excludedBars(c, k.scope, k.policy);
        auto after = buildScopedContext(c, k.scope, k.policy);
        check(before.ok() && l.ok() && after.ok(), k.label + ": built");
        if (!before.ok() || !l.ok() || !after.ok()) continue;
        check(before.value().text == after.value().text, k.label + ": context bytes unchanged");
        const Expect want = oracle(c, k.scope, k.policy), got = expand(l.value());
        check(got.outside == want.outside, k.label + ": outside-selection bars");
        check(got.privateBars == want.privateBars, k.label + ": private bars");
        auto cross = checkExcludedBars(l.value(), before.value().context, contextSongBars(c));
        check(cross.ok(), k.label + ": cross-check accepts the listing" + (cross.ok() ? "" : " (" + cross.error().code + ")"));
        if (!k.expectText.empty()) check(l.value().text == k.expectText, k.label + ": text '" + l.value().text + "'");
        std::printf("%s: %s\n", k.label.c_str(), l.value().text.c_str());
        kept.emplace_back(l.value(), before.value().context);
    }
    // Merge and order in the rich case: Low line bars 4-7 (3..6 merged), then 15-16 (track-0 open-ended, clipped to the
    // selection end 16); Pads bar 10 and 15-16; Kit as a private track.
    if (kept.size() > 4) {
        const auto& rows = kept[4].first.rows;
        check(rows.size() == 7, "rich case: 7 rows (2 outside, 1 private track, 4 regions), got " + std::to_string(rows.size()));
        if (rows.size() == 7) {
            check(rows[2].reason == "private_track" && rows[2].track == "Kit" && rows[2].firstBar == 3 && rows[2].lastBar == 16, "rich: Kit private track");
            check(rows[3].track == "Low line" && rows[3].firstBar == 4 && rows[3].lastBar == 7, "rich: merged Low line bars 4-7");
            check(rows[4].track == "Low line" && rows[4].firstBar == 15 && rows[4].lastBar == 16, "rich: open-ended clipped");
            check(rows[5].track == "Pads" && rows[5].firstBar == 10 && rows[5].lastBar == 10, "rich: Pads bar 10");
        }
    }
    // Bad scope keeps the context's own error code.
    {
        ContextScope bad;
        auto r = excludedBars(c, bad, {});
        check(!r.ok() && r.error().code == "context.empty_selection", "empty selection refused with the context's code");
    }
    // Planted faults (on the first case).
    if (!kept.empty()) {
        ExcludedBarListing omitted = kept[0].first;
        omitted.rows.erase(omitted.rows.begin() + 1);  // drop bars 13-20
        auto r1 = checkExcludedBars(omitted, kept[0].second, contextSongBars(c));
        const bool c1 = !r1.ok() && r1.error().code == "excluded.range";
        check(c1, "planted omitted range rejected");
        std::printf("planted fault (an excluded range left out of the listing): %s\n", c1 ? "caught" : "MISSED");

        ExcludedBarListing sent = kept[0].first;
        sent.rows.push_back({"private_region", "bass 1", 5, 5});  // bar 5 of bass 1 is sent
        auto r2 = checkExcludedBars(sent, kept[0].second, contextSongBars(c));
        const bool c2 = !r2.ok() && r2.error().code == "excluded.sent_bar";
        check(c2, "planted sent bar rejected");
        std::printf("planted fault (a sent bar named as not sent): %s\n", c2 ? "caught" : "MISSED");

        ExcludedBarListing badRow = kept[0].first;
        badRow.rows.push_back({"hidden", "", 1, 1});
        auto r3 = checkExcludedBars(badRow, kept[0].second, contextSongBars(c));
        check(!r3.ok() && r3.error().code == "excluded.row", "unknown reason rejected");
    }
    // A context cut at its note limit: 40 bars x 20 notes x 3 tracks = 2,400 notes over the default limit of 2,000. The
    // earliest 2,000 notes are kept (bars 1-33 complete, part of bar 34), so the listing names bar 34 on and the counts.
    {
        const Composition d = denseSong(40, 20);
        ContextScope all;
        for (const auto& t : d.tracks) all.tracks.push_back(t.id);
        auto ctx = buildScopedContext(d, all, {});
        auto l = excludedBars(d, all, {});
        check(ctx.ok() && ctx.value().truncated && l.ok(), "cut context: built and marked truncated");
        if (ctx.ok() && l.ok()) {
            const auto& rows = l.value().rows;
            check(rows.size() == 1 && rows[0].reason == "note_limit" && rows[0].firstBar == 34 && rows[0].lastBar == 40,
                  "cut context: one note_limit row from bar 34 to 40");
            check(l.value().notesSent == 2000 && l.value().notesTotal == 2400, "cut context: 2000 of 2400 notes sent");
            check(l.value().text == "Notes not sent: from bar 34, notes over the limit of 2000 (2000 of 2400 notes sent).",
                  "cut context text: '" + l.value().text + "'");
            check(l.value().text.find("every bar") == std::string::npos, "cut context never reads as every bar sent");
            auto cross = checkExcludedBars(l.value(), ctx.value().context, contextSongBars(d));
            check(cross.ok(), "cut context: cross-check accepts the listing" + (cross.ok() ? "" : " (" + cross.error().code + ")"));
            std::printf("cut context: %s\n", l.value().text.c_str());
            // Planted fault: the listing before the review (no note_limit row) for the cut context.
            ExcludedBarListing old = l.value();
            old.rows.clear();
            auto r = checkExcludedBars(old, ctx.value().context, contextSongBars(d));
            const bool caught = !r.ok() && r.error().code == "excluded.truncated";
            check(caught, "planted listing without the note limit rejected");
            std::printf("planted fault (a context cut at its note limit listed as fully sent): %s\n", caught ? "caught" : "MISSED");
            // A note_limit row for a context that was not cut is refused too.
            if (!kept.empty()) {
                ExcludedBarListing extra = kept[0].first;
                extra.rows.push_back({"note_limit", "", 12, 12});
                auto r2 = checkExcludedBars(extra, kept[0].second, contextSongBars(c));
                check(!r2.ok() && r2.error().code == "excluded.truncated", "note_limit row on an uncut context rejected");
            }
        }
    }
    if (failures) return 1;
    std::printf("mg2531_excluded_bars_check: OK\n");
    return 0;
}
