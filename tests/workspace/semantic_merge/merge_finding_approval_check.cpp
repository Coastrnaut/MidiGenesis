// MG-1621 backlog.cap_0225.ac03_merge_waits_for_finding_approval (CAP-0225 AC-3): a merge that carries a theory finding
// lists every finding and is refused until the person approves; the approval is recorded in the stored version.
//   1. a harmony part a fifth under the melody: the staged report (runMergeAction, stage only) lists the findings; the
//      apply without approval is refused (ws.merge.semantic) with every key in the message and stores nothing; with the
//      approval exactly one version is stored, scope "merge; accept_semantic=<n>: " + every key joined by ", ";
//   2. 200 quarter notes moving in parallel fifths (more keys than fit in 2000 bytes): the record and the refusal keep the
//      count, only whole keys and " +<m> more" with m = the keys left out, each at most 2000 bytes;
//      the same for a merge limited to one track (one parent, MG-4263), whose record starts with the version and the track:
//      the scope and the decision both keep whole keys;
//   3. a clean merge: scope "merge".
// Offline, Qt-free, in-memory song store.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

#include "midigenesis/workspace/merge_action.h"
#include "midigenesis/workspace/merge_conflicts.h"
#include "midigenesis/workspace/selective_merge.h"
#include "midigenesis/workspace/store.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg::ws;
using mg::Composition;
using mg::Tick;

constexpr Tick Q = 480;
constexpr Tick BAR = 4 * Q;

void addNote(Composition& c, std::size_t track, Tick start, int pitch) {
    mg::Note n;
    n.id = c.allocateId();
    n.start = start;
    n.duration = Q;
    n.pitch = pitch;
    c.tracks[track].notes.push_back(n);
    std::sort(c.tracks[track].notes.begin(), c.tracks[track].notes.end(),
              [](const mg::Note& a, const mg::Note& b) { return a.start < b.start; });
}

int melodyPitch(int i) { return 72 + (i % 4) * 2; }  // moves on every note: 72 74 76 78 72 ...

// A melody of `notes` quarter notes over C chords.
Composition melody(int notes) {
    Composition c;
    c.title = "Finding approval";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    c.tracks.push_back(t);
    for (int i = 0; i < notes; ++i) addNote(c, 0, i * Q, melodyPitch(i));
    for (int b = 0; b * 4 < notes; ++b) {
        mg::ChordEvent ch;
        ch.start = b * BAR;
        ch.duration = BAR;
        ch.symbol = "C";
        ch.pitchClasses = {0, 4, 7};
        c.chords.push_back(ch);
    }
    return c;
}

// A harmony part `below` semitones under the first `notes` melody notes, moving with it.
void addHarmony(Composition& c, const std::string& name, int below, int notes) {
    mg::Track t;
    t.id = c.allocateId();
    t.name = name;
    t.channel = static_cast<int>(c.tracks.size());
    c.tracks.push_back(t);
    for (int i = 0; i < notes; ++i) addNote(c, c.tracks.size() - 1, i * Q, melodyPitch(i) - below);
}

std::size_t versions(WorkspaceService& svc) { return svc.history("main", 1000)->size(); }
std::string headScope(WorkspaceService& svc) { return svc.snapshot("main")->revision.scope; }

template <class F>
bool branchWith(WorkspaceService& svc, const std::string& name, F edit) {
    if (!svc.createBranch(name, BranchKind::Alternative, "main", Actor::user()).ok()) return false;
    auto b = DocumentBridge::attach(svc, name);
    if (!b.ok()) return false;
    Composition c = b->score();
    edit(c);
    return b->edit(c, name + " edit").ok();
}

std::string joined(const std::vector<SemanticFinding>& f) {
    std::string keys;
    for (std::size_t i = 0; i < f.size(); ++i) keys += (i ? ", " : "") + f[i].key;
    return keys;
}

// `text` = prefix + whole keys (", ") + " +<m> more", every listed key one of `findings`, m = findings - listed.
bool wholeKeysAndMore(const std::string& text, const std::string& prefix, const std::vector<SemanticFinding>& findings) {
    if (text.rfind(prefix, 0) != 0) return false;
    const auto plus = text.rfind(" +");
    if (plus == std::string::npos || plus < prefix.size() || text.size() < 5 || text.substr(text.size() - 5) != " more") {
        std::fprintf(stderr, "no ' +<m> more' ending: ...%s\n", text.substr(text.size() > 80 ? text.size() - 80 : 0).c_str());
        return false;
    }
    const std::string number = text.substr(plus + 2, text.size() - 5 - (plus + 2));
    if (number.empty() || number.find_first_not_of("0123456789") != std::string::npos) return false;
    std::set<std::string> known;
    for (const auto& f : findings) known.insert(f.key);
    std::size_t listed = 0;
    const std::string keys = text.substr(prefix.size(), plus - prefix.size());
    for (std::size_t at = 0; at <= keys.size();) {
        const auto end = std::min(keys.find(", ", at), keys.size());
        const std::string key = keys.substr(at, end - at);
        if (!known.count(key)) {
            std::fprintf(stderr, "not a whole finding key: '%s'\n", key.c_str());
            return false;
        }
        ++listed;
        at = end + 2;
    }
    const std::size_t more = static_cast<std::size_t>(std::stoul(number));
    if (listed == 0 || more != findings.size() - listed) {
        std::fprintf(stderr, "listed %zu, '+%zu more', findings %zu\n", listed, more, findings.size());
        return false;
    }
    return true;
}

int smallMerge() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "finding-approval").take();
    {
        auto main = DocumentBridge::attach(svc).take();
        CHECK(main.edit(melody(4), "seed").ok());
    }
    CHECK(branchWith(svc, "fifths", [](Composition& c) { addHarmony(c, "Harmony", 7, 4); }));
    auto staged = stageMerge(svc, "main", "fifths", {});
    CHECK(staged.ok() && staged->clean());
    const auto findings = semanticFindings(staged.value());
    CHECK(!findings.empty());
    // The staged report lists every finding before anything is applied (FR-001).
    MergeActionRequest req;
    req.into = "main";
    req.from = "fifths";
    req.label = "merge fifths";
    auto staging = runMergeAction(svc, req);
    CHECK(staging.ok() && staging.report && !staging.committed);
    CHECK((*staging.report)["semantic"].isArray());
    CHECK((*staging.report)["semantic"].asArray().size() == findings.size());
    const std::string reportText = staging.report->dump();
    for (const auto& f : findings) CHECK(reportText.find(f.key) != std::string::npos);
    // Without approval: refused, every key named, nothing stored (FR-002, SC-001).
    const std::size_t before = versions(svc);
    const auto headBefore = svc.snapshot("main")->revision.id;
    {
        auto main = DocumentBridge::attach(svc, "main").take();
        auto held = commitMerge(main, staged.value(), "merge fifths");
        CHECK(CODE(held, "ws.merge.semantic"));
        CHECK(held.error().message == std::to_string(findings.size()) + " semantic finding(s) need explicit approval (accept_semantic): " + joined(findings));
        CHECK(versions(svc) == before);
        CHECK(svc.snapshot("main")->revision.id == headBefore);
        CHECK(commitMerge(main, staged.value(), "merge fifths (approved)", MergeCommitOptions{true}).ok());
    }
    // With approval: one version, the count and every key recorded, byte-identical to the MG-745 record (FR-003, SC-002).
    CHECK(versions(svc) == before + 1);
    CHECK(headScope(svc) == "merge; accept_semantic=" + std::to_string(findings.size()) + ": " + joined(findings));
    // A clean merge records "merge".
    CHECK(branchWith(svc, "clean", [](Composition& c) { addNote(c, 0, 2 * BAR, 79); }));
    {
        auto main = DocumentBridge::attach(svc, "main").take();
        auto s = stageMerge(svc, "main", "clean", {});
        CHECK(s.ok() && semanticFindings(s.value()).empty());
        CHECK(commitMerge(main, s.value(), "merge clean").ok());
    }
    CHECK(headScope(svc) == "merge");
    return 0;
}

int longMerge() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "finding-approval-long").take();
    {
        auto main = DocumentBridge::attach(svc).take();
        CHECK(main.edit(melody(200), "seed").ok());
    }
    CHECK(branchWith(svc, "fifths", [](Composition& c) { addHarmony(c, "Harmony", 7, 200); }));
    auto staged = stageMerge(svc, "main", "fifths", {});
    CHECK(staged.ok() && staged->clean());
    const auto findings = semanticFindings(staged.value());
    std::fprintf(stderr, "findings: %zu, keys joined: %zu bytes\n", findings.size(), joined(findings).size());
    CHECK(findings.size() >= 100);
    CHECK(joined(findings).size() > kMaxScopeBytes);
    const std::string count = std::to_string(findings.size());
    const std::size_t before = versions(svc);
    {
        auto main = DocumentBridge::attach(svc, "main").take();
        auto held = commitMerge(main, staged.value(), "merge fifths");
        CHECK(CODE(held, "ws.merge.semantic"));
        CHECK(held.error().message.size() <= kMaxReasonBytes);
        CHECK(wholeKeysAndMore(held.error().message, count + " semantic finding(s) need explicit approval (accept_semantic): ", findings));
        CHECK(versions(svc) == before);
        CHECK(commitMerge(main, staged.value(), "merge fifths (approved)", MergeCommitOptions{true}).ok());
    }
    CHECK(versions(svc) == before + 1);
    const std::string scope = headScope(svc);
    CHECK(scope.size() <= kMaxScopeBytes);
    CHECK(wholeKeysAndMore(scope, "merge; accept_semantic=" + count + ": ", findings));  // SC-003
    return 0;
}

// A merge of one track of two leaves the other behind, so its record holds the version and the scope before the approval.
int longPartialMerge() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "finding-approval-partial").take();
    {
        auto main = DocumentBridge::attach(svc).take();
        CHECK(main.edit(melody(200), "seed").ok());
    }
    CHECK(branchWith(svc, "fifths", [](Composition& c) {
        addHarmony(c, "Harmony", 7, 200);
        addHarmony(c, "Low", 24, 8);
    }));
    MergeScope one;
    one.tracks = {svc.snapshot("fifths")->envelope.score.tracks[1].id};
    auto staged = stageMerge(svc, "main", "fifths", one);
    CHECK(staged.ok() && staged->clean() && staged->partial());
    const auto findings = semanticFindings(staged.value());
    CHECK(joined(findings).size() > kMaxScopeBytes);
    const std::string approval = "; merge; accept_semantic=" + std::to_string(findings.size()) + ": ";
    const std::string label(400, 'x');  // a long reason of the person takes nothing from the list of keys
    {
        auto main = DocumentBridge::attach(svc, "main").take();
        CHECK(commitMerge(main, staged.value(), label, MergeCommitOptions{true}).ok());
    }
    const std::string scope = headScope(svc);
    CHECK(scope.size() <= kMaxScopeBytes);
    const std::string prefix = std::string("partial-merge ") + staged->incomingRevision.str() + " " + partialScopeText(staged->scope) + approval;
    CHECK(wholeKeysAndMore(scope, prefix, findings));
    CHECK(parsePartialRecord(scope).has_value());  // the record is still read back as this merge
    auto reader = store.read();
    CHECK(reader.ok());
    const auto decisions = reader.value()->decisions(1);
    CHECK(decisions.ok() && !decisions->empty());
    const std::string rationale = decisions->front().rationale;
    const auto end = rationale.find("): xxx");
    CHECK(rationale.size() <= kMaxReasonBytes && end != std::string::npos);
    CHECK(wholeKeysAndMore(rationale.substr(0, end), "partial merge of " + staged->incomingRevision.str() + " (" + partialScopeText(staged->scope) + approval, findings));
    return 0;
}

}  // namespace

MG_TEST_MAIN(merge_finding_approval_check) {
    try {
        if (smallMerge()) return 1;
        if (longMerge()) return 1;
        if (longPartialMerge()) return 1;
    } catch (const std::exception& e) {  // a Result taken on error throws; name it instead of ending without a word
        std::fprintf(stderr, "merge_finding_approval_check: exception: %s\n", e.what());
        return 1;
    }
    std::printf("merge_finding_approval_check: OK (findings listed, held without approval, approval recorded, whole keys and '+<m> more' past 2000 bytes)\n");
    return 0;
}
