// Qt-free one-bar diff request check (MG-2206): links only mg_core.
// Fixture: 12 bars, every bar marked by unique note durations (Lead 1013..1123, Bass 1517..1627, private Pad
// 1719..1829). The oracle flattens every field of the request a recording mock provider received (system, turn texts,
// tool calls, tool results, content blocks, tool definitions, output schema, grammar) and lists the bar markers found.
// Cases: interior edit (bar 6 -> bars 5-7 only), first bar (1-2), last bar (11-12), a one-bar song; a planted full-score
// leak in auxiliary fields must be reported; stale base refused at build and at send with 0 provider calls; no-change
// (chord-only), multi-bar, private-only and empty-base refusals; determinism.
#include "mg_test_main.h"
#include <cctype>
#include <initializer_list>
#include <cstdio>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/ai/bar_diff_request.h"
#include "midigenesis/ai/context_scope.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/core/project.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::ai;
constexpr Tick kBar = 1920;
constexpr int kBars = 12;

int leadMarker(int bar) { return 1003 + 10 * bar; }  // bar 1-based
int bassMarker(int bar) { return 1507 + 10 * bar; }
int padMarker(int bar) { return 1709 + 10 * bar; }

Composition song(int bars = kBars) {
    Composition c;
    c.title = "Marker song";
    Track lead; lead.id = c.allocateId(); lead.name = "Lead"; lead.role = TrackRole::Lead; lead.channel = 0;
    Track bass; bass.id = c.allocateId(); bass.name = "Bass"; bass.role = TrackRole::Bass; bass.channel = 1;
    Track pad; pad.id = c.allocateId(); pad.name = "Pad"; pad.role = TrackRole::Pad; pad.channel = 2;
    for (int b = 1; b <= bars; ++b) {
        auto add = [&](Track& t, int dur, int pitch) {
            Note n; n.id = c.allocateId(); n.start = (b - 1) * kBar; n.duration = dur; n.pitch = pitch; n.velocity = 80;
            t.notes.push_back(n);
        };
        add(lead, leadMarker(b), 72);
        add(bass, bassMarker(b), 40);
        add(pad, padMarker(b), 60);
        ChordEvent ch; ch.start = (b - 1) * kBar; ch.duration = kBar; ch.symbol = "C"; ch.root = 0; ch.pitchClasses = {0, 4, 7};
        c.chords.push_back(ch);
    }
    c.tracks = {lead, bass, pad};
    return c;
}

Composition editBar(Composition c, int bar, int track = 0) {
    for (auto& n : c.tracks[static_cast<std::size_t>(track)].notes)
        if (n.start == (bar - 1) * kBar) n.pitch += 2;
    return c;
}

// Every field of a request that could carry text to a provider.
std::string flatten(const StructuredRequest& r) {
    std::string s = r.model + "\n" + r.system + "\n";
    for (const auto& t : r.turns) {
        s += t.role + "\n" + t.text + "\n";
        for (const auto& c : t.toolCalls) s += c.id + " " + c.name + " " + c.input.dump() + "\n";
        for (const auto& x : t.toolResults) s += x.toolUseId + " " + x.content + "\n";
        for (const auto& b : t.contentBlocks) s += b.dump() + "\n";
    }
    for (const auto& d : r.tools) s += d.name + " " + d.description + " " + d.inputSchema.dump() + "\n";
    if (r.outputSchema) s += r.outputSchema->dump() + "\n";
    if (r.grammar) s += r.grammar->id + " " + r.grammar->format + " " + r.grammar->text + "\n";
    return s;
}

bool hasNumber(const std::string& s, int value) {
    const std::string v = std::to_string(value);
    for (std::size_t i = s.find(v); i != std::string::npos; i = s.find(v, i + 1)) {
        const bool leftOk = i == 0 || !std::isdigit(static_cast<unsigned char>(s[i - 1]));
        const bool rightOk = i + v.size() >= s.size() || !std::isdigit(static_cast<unsigned char>(s[i + v.size()]));
        if (leftOk && rightOk) return true;
    }
    return false;
}

struct Found {
    std::set<int> shared;  // bars whose Lead or Bass marker appears
    std::set<int> pad;     // bars whose private Pad marker appears
};
Found oracle(const StructuredRequest& r, int bars = kBars) {
    const std::string s = flatten(r);
    Found f;
    for (int b = 1; b <= bars; ++b) {
        if (hasNumber(s, leadMarker(b)) || hasNumber(s, bassMarker(b))) f.shared.insert(b);
        if (hasNumber(s, padMarker(b))) f.pad.insert(b);
    }
    return f;
}

BarDiffInput input(const Composition& base, const Composition& edited) {
    BarDiffInput in;
    in.base = &base;
    in.edited = &edited;
    in.baseRevision = "rev_A";
    in.privateTracks = {base.tracks[2].id};
    in.model = "mock-model";
    in.system = "You continue the musician's edit.";
    in.instruction = "Make the edited bar flow into the next one.";
    return in;
}

ScriptedModelProvider mockProvider() {
    StructuredResponse ok;
    ok.ok = true;
    ok.text = "done";
    ok.stopReason = StopReason::EndTurn;
    return ScriptedModelProvider("recording-mock", claudeCapabilities(), {ok});
}

int interior() {
    const Composition base = song(), edited = editBar(base, 6);
    auto r = buildBarDiffRequest(input(base, edited));
    CHECK(r.ok());
    const auto& d = r.value();
    CHECK(d.changedBar == 6 && d.firstBar == 5 && d.lastBar == 7 && d.beforeAvailable && d.afterAvailable);
    CHECK(d.payload["base_revision"].asString() == "rev_A" && d.payload["kind"].asString() == kBarDiffKind);
    auto mock = mockProvider();
    auto sent = sendBarDiff(mock, d, "rev_A");
    CHECK(sent.ok() && mock.calls() == 1);
    const Found f = oracle(mock.lastRequest());
    CHECK((f.shared == std::set<int>{5, 6, 7}) && f.pad.empty());
    CHECK(flatten(mock.lastRequest()).find("rev_A") != std::string::npos);
    CHECK(flatten(mock.lastRequest()) == flatten(d.request));
    // The before side of bar 6 carries the old pitch (72) and the window the new one (74).
    CHECK(d.payload["changed_bar_before"].dump().find(",72,") != std::string::npos);
    // Deterministic.
    auto again = buildBarDiffRequest(input(base, edited));
    CHECK(again.ok() && again.value().text == d.text && flatten(again.value().request) == flatten(d.request));
    std::printf("interior: window %d-%d, bars found %zu of %d, private found %zu, %zu bytes\n", d.firstBar, d.lastBar, f.shared.size(),
                kBars, f.pad.size(), d.text.size());

    // Planted fault: the expected diff presented, the full score in auxiliary fields. The oracle must report it.
    ContextScope all;
    for (const auto& t : edited.tracks) all.tracks.push_back(t.id);
    auto full = buildScopedContext(edited, all, PrivacyPolicy{});
    CHECK(full.ok());
    for (int where = 0; where < 4; ++where) {
        StructuredRequest leak = d.request;
        if (where == 0) {
            ChatTurn a; a.role = "assistant"; a.text = "reading"; ToolCall call; call.id = "c1"; call.name = "score_notes";
            call.input = Json::object(); a.toolCalls.push_back(call); leak.turns.push_back(a);
            ChatTurn u; u.role = "user"; ToolResult res; res.toolUseId = "c1"; res.content = full.value().text;
            u.toolResults.push_back(res); leak.turns.push_back(u);
        } else if (where == 1) {
            leak.turns[0].contentBlocks.push_back(full.value().context);
        } else if (where == 2) {
            ToolDefinition t; t.name = "aux"; t.description = full.value().text; t.inputSchema = Json::object(); leak.tools.push_back(t);
        } else {
            Json schema = Json::object(); schema["examples"] = full.value().context; leak.outputSchema = schema;
        }
        const Found g = oracle(leak);
        CHECK(g.shared.size() == static_cast<std::size_t>(kBars) && !g.pad.empty());
    }
    std::printf("planted full-score leak: caught in tool result, content block, tool definition and output schema\n");
    return 0;
}

int edges() {
    const Composition base = song();
    {
        const Composition edited = editBar(base, 1);
        auto r = buildBarDiffRequest(input(base, edited));
        CHECK(r.ok());
        const auto& d = r.value();
        CHECK(d.changedBar == 1 && d.firstBar == 1 && d.lastBar == 2 && !d.beforeAvailable && d.afterAvailable);
        const Found f = oracle(d.request);
        CHECK((f.shared == std::set<int>{1, 2}) && f.pad.empty());
        CHECK(d.request.turns[0].text.find("no bar before: song start") != std::string::npos);
    }
    {
        const Composition edited = editBar(base, kBars, 1);  // the Bass of the last bar
        auto r = buildBarDiffRequest(input(base, edited));
        CHECK(r.ok());
        const auto& d = r.value();
        CHECK(d.changedBar == 12 && d.firstBar == 11 && d.lastBar == 12 && d.beforeAvailable && !d.afterAvailable);
        const Found f = oracle(d.request);
        CHECK((f.shared == std::set<int>{11, 12}) && f.pad.empty());
        CHECK(d.request.turns[0].text.find("no bar after: song end") != std::string::npos);
    }
    {
        const Composition one = song(1), edited = editBar(one, 1);
        auto r = buildBarDiffRequest(input(one, edited));
        CHECK(r.ok() && r.value().firstBar == 1 && r.value().lastBar == 1 && !r.value().beforeAvailable && !r.value().afterAvailable);
        CHECK((oracle(r.value().request, 1).shared == std::set<int>{1}));
    }
    std::printf("edges: first bar window 1-2, last bar window 11-12, one-bar song window 1-1\n");
    return 0;
}

int refusals() {
    const Composition base = song(), edited = editBar(base, 6);
    auto r = buildBarDiffRequest(input(base, edited));
    CHECK(r.ok());
    // Stale at send: the branch moved to rev_B; nothing reaches the provider.
    auto mock = mockProvider();
    auto sent = sendBarDiff(mock, r.value(), "rev_B");
    CHECK(!sent.ok() && sent.error().code == "ai.bar_diff.stale" && mock.calls() == 0);
    CHECK(sent.error().message.find("rev_A") != std::string::npos && sent.error().message.find("rev_B") != std::string::npos);
    CHECK(checkBarDiffBase(r.value(), "rev_A").ok());
    // Stale at build.
    BarDiffInput in = input(base, edited);
    in.headRevision = "rev_B";
    auto b = buildBarDiffRequest(in);
    CHECK(!b.ok() && b.error().code == "ai.bar_diff.stale");
    in.headRevision = "rev_A";
    CHECK(buildBarDiffRequest(in).ok());
    // Empty base.
    in = input(base, edited);
    in.baseRevision.clear();
    CHECK(!buildBarDiffRequest(in).ok() && buildBarDiffRequest(in).error().code == "ai.bar_diff.no_base");
    // No change; a chord-only change is no change either.
    Composition chordOnly = base;
    chordOnly.chords[5].symbol = "Am";
    chordOnly.chords[5].root = 9;
    for (const Composition* c : std::initializer_list<const Composition*>{&base, &chordOnly}) {
        auto x = buildBarDiffRequest(input(base, *c));
        CHECK(!x.ok() && x.error().code == "ai.bar_diff.no_change");
    }
    // Two bars.
    auto two = buildBarDiffRequest(input(base, editBar(editBar(base, 3), 7)));
    CHECK(!two.ok() && two.error().code == "ai.bar_diff.not_one_bar" && two.error().message.find("3, 7") != std::string::npos);
    // Only the private Pad changed.
    auto priv = buildBarDiffRequest(input(base, editBar(base, 6, 2)));
    CHECK(!priv.ok() && priv.error().code == "ai.bar_diff.private_only");
    // The private Pad changed with the Lead in the same bar: the Pad is still never shared.
    auto both = buildBarDiffRequest(input(base, editBar(editBar(base, 6), 6, 2)));
    CHECK(both.ok() && oracle(both.value().request).pad.empty());
    // changedBars reports 1-based bars and ignores private tracks.
    CHECK((changedBars(base, editBar(editBar(base, 3), 7), {base.tracks[2].id}) == std::vector<int>{3, 7}));
    CHECK(changedBars(base, editBar(base, 6, 2), {base.tracks[2].id}).empty());
    std::printf("refusals: stale at send (0 calls), stale at build, no_base, no_change (incl. chord-only), not_one_bar, private_only\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN(bar_diff_request_check) {
    if (interior() || edges() || refusals()) return 1;
    std::printf("bar_diff_request_check: OK\n");
    return 0;
}
