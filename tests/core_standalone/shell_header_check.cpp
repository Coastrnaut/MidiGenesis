// Qt-free global project header check (MG-397): links only mg_core; runs in every preset.
// Acceptance: status reflects actual committed state and no ambiguous saved indicator.
// - contract table (specs/397-mg-397-global-project-header/contracts/header-contract.md), 14 rows;
// - 200 random save-tracker event sequences: "Saved" iff the tracker's last transition was a commit, and then always
//   with a revision number; uncommitted states never numbered, the committed head named as safe;
// - draft checkpoint texts never claim a saved revision; provider badges (offline, Claude, local, other, unknown)
//   and running requests; elision with complete tooltips; no origin or path in any header text.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/ai/provider_profile.h"
#include "midigenesis/orchestration/routing.h"
#include "midigenesis/shell/project_header.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::shell;

namespace {
struct Lcg {
    std::uint64_t s;
    std::uint32_t next() {
        s = s * 6364136223846793005ULL + 1442695040888963407ULL;
        return static_cast<std::uint32_t>(s >> 33);
    }
    std::uint32_t below(std::uint32_t n) { return next() % n; }
};

ws::RevisionToken tok(std::uint64_t seq) {
    ws::RevisionToken t;
    t.sequence = seq;
    t.contentHash = std::string(64, 'a');
    return t;
}
std::string tokStr(std::uint64_t seq) { return tok(seq).str(); }

HeaderInput attached(std::uint64_t head) {
    HeaderInput in;
    in.songTitle = "Night Drive";
    in.mode = StorageMode::Attached;
    in.revisionToken = head ? tokStr(head) : std::string("w1-0-") + std::string(64, 'a');
    return in;
}

bool contains(const std::string& s, const char* part) { return s.find(part) != std::string::npos; }

int checkNoSecrets(const HeaderView& v) {
    for (const HeaderElement* e : {&v.song, &v.branch, &v.revision, &v.saveState, &v.drafts, &v.providers}) {
        for (const std::string* t : {&e->text, &e->tooltip, &e->accessibleName}) {
            CHECK(!contains(*t, "http"));
            CHECK(!contains(*t, "127.0.0.1"));
            CHECK(!contains(*t, ":\\"));
            CHECK(!contains(*t, "@"));
        }
        CHECK(!e->text.empty());
        CHECK(!e->accessibleName.empty());
    }
    return 0;
}

int contractTable() {
    int rows = 0;
    // read-only: never Saved / Not saved
    {
        HeaderInput in = attached(7);
        in.mode = StorageMode::ReadOnly;
        in.save.state = ws::SaveState::Pending;
        const HeaderView v = buildProjectHeader(in);
        CHECK(v.save == HeaderSave::ReadOnly);
        CHECK(v.revision.text == "Revision 7");
        CHECK(!v.savedRevision && !v.retryOffered);
        ++rows;
    }
    // legacy rows: never a number
    for (int k = 0; k < 3; ++k) {
        HeaderInput in;
        in.songTitle = "Sketch";
        in.revisionToken = "legacy-5";
        in.legacyDirty = k == 0;
        in.legacyHasPath = k == 1;
        const HeaderView v = buildProjectHeader(in);
        const HeaderSave want[] = {HeaderSave::NotSaved, HeaderSave::SavedToFile, HeaderSave::NoChanges};
        CHECK(v.save == want[k]);
        CHECK(v.revision.text == "No revisions (file mode)");
        CHECK(!v.savedRevision && !v.safeRevision);
        CHECK(!contains(v.saveState.text, "5"));
        ++rows;
    }
    // attached clean / pending / saving
    {
        HeaderInput in = attached(12);
        const HeaderView c = buildProjectHeader(in);
        CHECK(c.save == HeaderSave::NoChanges && c.revision.text == "Revision 12");
        CHECK(contains(c.saveState.tooltip, "Revision 12 is saved"));
        in.save.state = ws::SaveState::Pending;
        const HeaderView p = buildProjectHeader(in);
        CHECK(p.save == HeaderSave::NotSaved && p.safeRevision == 12u && !p.savedRevision);
        CHECK(p.saveState.text == "Not saved - revision 12 is safe");
        in.save.state = ws::SaveState::Saving;
        in.save.saving = true;
        const HeaderView s = buildProjectHeader(in);
        CHECK(s.save == HeaderSave::Saving && s.saveState.text == "Saving..." && s.safeRevision == 12u);
        rows += 3;
    }
    // saved with token M (head ignored), saved without token (head), saved without token and without head
    {
        HeaderInput in = attached(12);
        in.save.state = ws::SaveState::Saved;
        in.save.token = tok(13);
        const HeaderView a = buildProjectHeader(in);
        CHECK(a.save == HeaderSave::Saved && a.savedRevision == 13u && a.saveState.text == "Saved - revision 13");
        CHECK(a.revision.text == "Revision 13");
        in.save.token.reset();
        const HeaderView b = buildProjectHeader(in);
        CHECK(b.save == HeaderSave::Saved && b.savedRevision == 12u && b.saveState.text == "Saved - revision 12");
        HeaderInput none = attached(0);
        none.save.state = ws::SaveState::Saved;
        const HeaderView c = buildProjectHeader(none);
        CHECK(c.save == HeaderSave::NoChanges && !c.savedRevision);
        CHECK(c.revision.text == "No saved revision yet");
        rows += 3;
    }
    // failed (with head, while retrying, without head, without message)
    {
        HeaderInput in = attached(41);
        in.save.state = ws::SaveState::Failed;
        in.save.error = Error{"ws.store.io", "the disk is full"};
        const HeaderView f = buildProjectHeader(in);
        CHECK(f.save == HeaderSave::SaveFailed && f.retryOffered && f.safeRevision == 41u && !f.savedRevision);
        CHECK(f.saveState.text == "Save failed - revision 41 is safe");
        CHECK(contains(f.saveState.tooltip, "the disk is full"));
        in.save.saving = true;
        CHECK(contains(buildProjectHeader(in).saveState.text, "(retrying)"));
        HeaderInput nohead = attached(0);
        nohead.save.state = ws::SaveState::Failed;
        const HeaderView g = buildProjectHeader(nohead);
        CHECK(g.save == HeaderSave::SaveFailed && g.retryOffered && !g.safeRevision);
        CHECK(g.saveState.text == "Save failed");
        CHECK(contains(g.saveState.tooltip, "unknown error"));
        rows += 3;
    }
    // draft branch
    {
        HeaderInput in = attached(3);
        in.branch = "alt-bridge";
        in.branchIsMain = false;
        const HeaderView v = buildProjectHeader(in);
        CHECK(v.draft && v.branch.text == "alt-bridge (draft)");
        in.branch = "main";
        in.branchIsMain = true;
        CHECK(buildProjectHeader(in).branch.text == "main (accepted)");
        ++rows;
    }
    CHECK(rows >= 12);
    std::printf("contract rows: %d\n", rows);
    return 0;
}

int randomSequences() {
    Lcg rng{397};
    int savedSeen = 0;
    for (int seq = 0; seq < 200; ++seq) {
        ws::SaveTracker tracker;
        std::uint64_t head = 1 + rng.below(5);
        enum { None, Commit, Other } last = None;
        const int n = 1 + static_cast<int>(rng.below(30));
        for (int i = 0; i < n; ++i) {
            switch (rng.below(6)) {
                case 0: tracker.markPending(); last = Other; break;
                case 1: tracker.beginSave(); last = Other; break;
                case 2:
                    if (rng.below(2)) {
                        ++head;
                        tracker.committed(tok(head));
                    } else {
                        tracker.committed();
                    }
                    last = Commit;
                    break;
                case 3: tracker.failed(Error{"ws.store.io", "write failed"}); last = Other; break;
                case 4: tracker.discardPending(); last = Other; break;
                default: tracker.clearFailure(); last = Other; break;
            }
            HeaderInput in = attached(head);
            in.save = tracker.view();
            const HeaderView v = buildProjectHeader(in);
            const bool trackerSaved = in.save.state == ws::SaveState::Saved;
            CHECK((v.save == HeaderSave::Saved) == trackerSaved);
            if (v.save == HeaderSave::Saved) {
                ++savedSeen;
                CHECK(v.savedRevision.has_value());
                CHECK(contains(v.saveState.text, "revision"));
                CHECK(v.saveState.text != "Saved");
                // The tracker reaches Saved only through committed() or discardPending()/clearFailure() after one.
                CHECK(in.save.commits > 0);
            } else {
                CHECK(!v.savedRevision);
                CHECK(!contains(v.saveState.text, "Saved"));
            }
            if (in.save.state == ws::SaveState::Failed) CHECK(v.save == HeaderSave::SaveFailed && v.retryOffered);
            if (last == Commit) CHECK(v.save == HeaderSave::Saved);
        }
    }
    CHECK(savedSeen > 0);
    std::printf("random sequences: 200, saved states seen: %d\n", savedSeen);
    return 0;
}

int drafts() {
    HeaderInput in = attached(9);
    CHECK(buildProjectHeader(in).drafts.text == "No drafts");
    ws::CheckpointView cv;
    in.checkpoint = cv;
    CHECK(buildProjectHeader(in).drafts.text == "No drafts");
    cv.dirty = true;
    in.checkpoint = cv;
    CHECK(buildProjectHeader(in).drafts.text == "Drafts not kept yet");
    ws::CheckpointRecord rec;
    rec.createdAt = ws::UtcTime{(13 * 3600 + 4 * 60 + 5) * 1000LL};
    cv.dirty = false;
    cv.last = rec;
    in.checkpoint = cv;
    const HeaderView kept = buildProjectHeader(in);
    CHECK(kept.drafts.text == "Drafts kept 13:04:05 UTC");
    CHECK(!contains(kept.drafts.text, "Saved") && !contains(kept.drafts.text, "revision"));
    cv.error = Error{"ws.store.io", "checkpoint write failed"};
    in.checkpoint = cv;
    CHECK(buildProjectHeader(in).drafts.text == "Draft checkpoint failed: checkpoint write failed");
    return 0;
}

int providers() {
    ai::ProviderProfileRegistry reg;
    auto claude = ai::makeProviderProfile(ai::ProviderKind::Claude, "https://api.anthropic.com/v1/messages", "claude-model",
                                          ai::ProfileCapabilities{true, true, true, false, 0, 0}, "Studio Claude");
    CHECK(claude.ok());
    auto local = ai::makeProviderProfile(ai::ProviderKind::LocalCompatible, "http://127.0.0.1:1234/v1/chat/completions",
                                         "qwen-local", ai::ProfileCapabilities{}, "");
    CHECK(local.ok());
    CHECK(reg.add(claude.value()).ok());
    CHECK(reg.add(local.value()).ok());

    orch::RoutingTable rt;
    CHECK(providerBadges(rt, reg).empty());
    HeaderInput in = attached(1);
    CHECK(buildProjectHeader(in).providers.text == "Offline");

    CHECK(rt.setRole("bass_specialist", orch::RouteTarget::profile(claude.value().id)).ok());
    CHECK(rt.setRole("percussion_specialist", orch::RouteTarget::profile(claude.value().id)).ok());
    CHECK(rt.setTask("t1", orch::RouteTarget::profile(local.value().id)).ok());
    CHECK(rt.setDefault(orch::RouteTarget::profile("pp_0123456789abcdef")).ok());
    const auto badges = providerBadges(rt, reg);
    CHECK(badges.size() == 3);
    CHECK(badges[0].badge == ProviderBadge::Claude && badges[0].routes == 2);
    CHECK(badges[1].badge == ProviderBadge::LocalModel && badges[1].routes == 1);
    CHECK(badges[2].badge == ProviderBadge::Unknown && badges[2].routes == 1);
    in.providers = badges;
    in.runningProviderJobs = 2;
    const HeaderView v = buildProjectHeader(in);
    CHECK(contains(v.providers.text, "Claude"));
    CHECK(contains(v.providers.text, "Local model"));
    CHECK(contains(v.providers.text, "Unknown provider"));
    CHECK(contains(v.providers.text, "2 provider jobs running"));
    if (checkNoSecrets(v)) return 1;
    in.runningProviderJobs = 1;
    CHECK(contains(buildProjectHeader(in).providers.text, "1 provider job running"));
    // Models panel selection merged with routing (same label gains a route; offline ignored).
    std::vector<HeaderProvider> list = badges;
    mergeProvider(list, HeaderProvider{ProviderBadge::Claude, badges[0].label, 1});
    CHECK(list.size() == 3 && list[0].routes == 3);
    mergeProvider(list, HeaderProvider{ProviderBadge::Offline, "Offline", 1});
    CHECK(list.size() == 3);
    mergeProvider(list, HeaderProvider{ProviderBadge::Other, "Other provider", 1});
    CHECK(list.size() == 4 && list[2].badge == ProviderBadge::Other);
    CHECK(isLoopbackEndpoint("http://127.0.0.1:1234/v1") && isLoopbackEndpoint("http://localhost/v1"));
    CHECK(isLoopbackEndpoint("http://[::1]:8080") && !isLoopbackEndpoint("https://example.org/v1"));
    CHECK(!isLoopbackEndpoint("http://localhost.example.org/"));
    return 0;
}

int elision() {
    HeaderInput in = attached(2);
    in.songTitle = std::string(60, 'x');
    in.branch = std::string(50, 'b');
    in.branchIsMain = false;
    const HeaderView v = buildProjectHeader(in);
    CHECK(v.song.text.size() <= kHeaderElideChars + 2);
    CHECK(v.song.text.substr(v.song.text.size() - 3) == "...");
    CHECK(contains(v.song.tooltip, in.songTitle.c_str()));
    CHECK(contains(v.song.accessibleName, in.songTitle.c_str()));
    CHECK(contains(v.branch.accessibleName, in.branch.c_str()));
    CHECK(elide("short") == "short");
    CHECK(elide("\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9", 3) == "...");
    CHECK(elide("\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9", 4) == "\xC3\xA9...");
    HeaderInput untitled = attached(2);
    untitled.songTitle.clear();
    CHECK(buildProjectHeader(untitled).song.text == "Untitled song");
    CHECK(committedSequence("w1-17-abc") == 17u);
    CHECK(!committedSequence("legacy-3"));
    CHECK(!committedSequence("w1-x-abc"));
    return 0;
}

int labels() {
    static_assert(kHeaderElideChars == 40);
    CHECK(headerSaveLabel(HeaderSave::Saved) == "Saved");
    CHECK(headerSaveLabel(HeaderSave::NotSaved) == "Not saved");
    CHECK(headerSaveLabel(HeaderSave::Saving) == "Saving...");
    CHECK(headerSaveLabel(HeaderSave::SaveFailed) == "Save failed");
    CHECK(headerSaveId(HeaderSave::SavedToFile) == "saved_to_file");
    CHECK(providerBadgeLabel(ProviderBadge::LocalModel) == "Local model");
    return 0;
}
}  // namespace

MG_TEST_MAIN(shell_header_check) {
    if (labels() || contractTable() || randomSequences() || drafts() || providers() || elision()) return 1;
    std::printf("shell_header_check: OK\n");
    return 0;
}
