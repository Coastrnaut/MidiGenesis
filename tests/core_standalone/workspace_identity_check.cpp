// Qt-free workspace identity check (MG-318): links only mg_core and runs in every preset including the core-only one.
// Typed RFC 9562 v7 IDs (format, refusals, kinds), monotonic concurrent minting, UTC timestamps, project identity
// rename / JSON round trip / v1 project-file export-import, and canonical MIDI unchanged by the stamp.
#include "mg_test_main.h"
#include "mg_temp_dir.h"
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <mutex>
#include <set>
#include <string>
#include <thread>
#include <unordered_set>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/utc_time.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;

int checkUuidFormat() {
    const std::string canon = "0190163d-8694-739b-aea5-966c26f8ad91";
    auto u = Uuid::parse(canon);
    CHECK(u.ok());
    CHECK(u->toString() == canon);
    CHECK(u->unixMillis() == 0x0190163d8694LL);
    auto upper = Uuid::parse("0190163D-8694-739B-AEA5-966C26F8AD91");
    CHECK(upper.ok() && upper->toString() == canon);  // case-insensitive input, lowercase output
    struct Bad { const char* text; const char* code; };
    const Bad bad[] = {
        {"0190163d-8694-739b-aea5-966c26f8ad9", "ws.id.length"},
        {"0190163d-8694-739b-aea5-966c26f8ad911", "ws.id.length"},
        {"0190163d8694-739b-aea5-966c26f8ad91-", "ws.id.syntax"},
        {"0190163d-8694-739b-aea5-966c26f8ad9g", "ws.id.syntax"},
        {"00000000-0000-0000-0000-000000000000", "ws.id.nil"},
        {"ffffffff-ffff-ffff-ffff-ffffffffffff", "ws.id.nil"},
        {"0190163d-8694-439b-aea5-966c26f8ad91", "ws.id.version"},  // v4
        {"0190163d-8694-739b-cea5-966c26f8ad91", "ws.id.variant"},  // variant 110
        {"0190163d-8694-739b-6ea5-966c26f8ad91", "ws.id.variant"},  // variant 0xx
    };
    for (const auto& b : bad) {
        auto r = Uuid::parse(b.text);
        if (r.ok() || r.error().code != b.code) {
            std::fprintf(stderr, "bad uuid %s: expected %s got %s\n", b.text, b.code, r.ok() ? "ok" : r.error().code.c_str());
            return 1;
        }
    }
    return 0;
}

int checkTypedIds() {
    const char* prefixes[] = {"wsp", "brn", "rev", "ses", "tsk", "att", "cnd", "prp", "dec", "evt", "chk", "bdg", "pat"};
    for (int k = 0; k <= static_cast<int>(IdKind::ProviderAttempt); ++k)
        CHECK(idPrefix(static_cast<IdKind>(k)) == prefixes[k]);
    auto u = Uuid::parse("0190163d-8694-739b-aea5-966c26f8ad91").value();
    TaskId t(u);
    CHECK(!t.isNull());
    CHECK(TaskId().isNull());
    CHECK(t.str() == "tsk_0190163d-8694-739b-aea5-966c26f8ad91");
    auto back = TaskId::parse(t.str());
    CHECK(back.ok() && back.value() == t);
    auto wrongKind = CandidateId::parse(t.str());
    CHECK(!wrongKind.ok() && wrongKind.error().code == "ws.id.kind");
    auto noPrefix = TaskId::parse("0190163d-8694-739b-aea5-966c26f8ad91");
    CHECK(!noPrefix.ok() && noPrefix.error().code == "ws.id.prefix");
    auto unknown = parseAnyId("xyz_0190163d-8694-739b-aea5-966c26f8ad91");
    CHECK(!unknown.ok() && unknown.error().code == "ws.id.prefix");
    auto any = parseAnyId("REV_0190163D-8694-739B-AEA5-966C26F8AD91");
    CHECK(!any.ok());  // prefixes are lowercase only; uppercase prefix refused
    auto any2 = parseAnyId("rev_0190163D-8694-739B-AEA5-966C26F8AD91");
    CHECK(any2.ok() && any2->kind == IdKind::Revision && any2->uuid == u);
    std::unordered_set<TaskId> hs{t, t};
    CHECK(hs.size() == 1);
    return 0;
}

int checkGeneratorMonotonic() {
    // Frozen clock, deterministic random: every ID strictly greater than the previous.
    std::uint8_t fill = 0;
    IdGenerator frozen([] { return std::int64_t{1700000000000}; },
                       [&fill](std::uint8_t* out, std::size_t n) { for (std::size_t i = 0; i < n; ++i) out[i] = fill; return true; });
    Uuid prev{};
    for (int i = 0; i < 1000; ++i) {
        auto u = frozen.nextUuid();
        CHECK(u.ok());
        CHECK(Uuid::parse(u->toString()).ok());  // version 7, RFC variant
        if (i > 0) CHECK(prev < u.value());
        prev = u.value();
    }
    // Backwards clock.
    std::int64_t now = 1700000005000;
    IdGenerator back([&now] { now -= 7; return now; },
                     [](std::uint8_t* out, std::size_t n) { for (std::size_t i = 0; i < n; ++i) out[i] = 0xff; return true; });
    prev = Uuid{};
    for (int i = 0; i < 500; ++i) {
        auto u = back.nextUuid();
        CHECK(u.ok());
        CHECK(Uuid::parse(u->toString()).ok());
        if (i > 0) CHECK(prev < u.value());  // all-ones random forces carries into the timestamp
        prev = u.value();
    }
    // Random failure is a typed error, not a weak ID.
    IdGenerator broken([] { return std::int64_t{1700000000000}; }, [](std::uint8_t*, std::size_t) { return false; });
    auto f = broken.next<IdKind::Task>();
    CHECK(!f.ok() && f.error().code == "ws.id.random_unavailable");
    return 0;
}

int checkConcurrent() {
    IdGenerator& gen = processIdGenerator();
    constexpr int kThreads = 8, kPer = 25000;
    std::vector<std::vector<Uuid>> got(kThreads);
    std::atomic<bool> failed{false};
    std::vector<std::thread> ts;
    for (int t = 0; t < kThreads; ++t)
        ts.emplace_back([&, t] {
            got[t].reserve(kPer);
            for (int i = 0; i < kPer; ++i) {
                auto u = gen.nextUuid();
                if (!u.ok()) { failed = true; return; }
                if (!got[t].empty() && !(got[t].back() < u.value())) failed = true;  // per-thread order follows generator order
                got[t].push_back(u.value());
            }
        });
    for (auto& th : ts) th.join();
    CHECK(!failed);
    std::set<Uuid> all;
    for (const auto& v : got) all.insert(v.begin(), v.end());
    CHECK(all.size() == static_cast<std::size_t>(kThreads) * kPer);
    std::printf("concurrent: %zu distinct ids from %d threads\n", all.size(), kThreads);
    return 0;
}

int checkUtc() {
    struct Rt { std::int64_t ms; const char* text; };
    const Rt rts[] = {
        {0, "1970-01-01T00:00:00.000Z"},
        {951782400000, "2000-02-29T00:00:00.000Z"},
        {1700000000000, "2023-11-14T22:13:20.000Z"},
        {1735689599999, "2024-12-31T23:59:59.999Z"},
        {kMaxUtcMs, "9999-12-31T23:59:59.999Z"},
    };
    for (const auto& r : rts) {
        CHECK(formatUtc(UtcTime{r.ms}) == r.text);
        auto p = parseUtc(r.text);
        CHECK(p.ok() && p->ms == r.ms);
    }
    struct Bad { const char* text; const char* code; };
    const Bad bad[] = {
        {"2023-11-14T22:13:20.000+02:00", "ws.time.offset"},
        {"2023-11-14T22:13:20.000z", "ws.time.syntax"},
        {"2023-11-14T22:13:20Z", "ws.time.syntax"},
        {"2023-02-30T00:00:00.000Z", "ws.time.range"},
        {"2023-13-01T00:00:00.000Z", "ws.time.range"},
        {"2023-11-14T24:00:00.000Z", "ws.time.range"},
        {"1969-12-31T23:59:59.999Z", "ws.time.range"},
        {"10000-01-01T00:00:00.000Z", "ws.time.syntax"},
        {"2023-11-14 22:13:20.000Z", "ws.time.syntax"},
    };
    for (const auto& b : bad) {
        auto r = parseUtc(b.text);
        if (r.ok() || r.error().code != b.code) {
            std::fprintf(stderr, "bad time %s: expected %s got %s\n", b.text, b.code, r.ok() ? "ok" : r.error().code.c_str());
            return 1;
        }
    }
    const auto now = utcNow();
    CHECK(now.ms > 1700000000000 && now.ms <= kMaxUtcMs);
    return 0;
}

int checkProjectIdentity() {
    IdGenerator& gen = processIdGenerator();
    auto a = newProjectIdentity(gen, "Night Drive");
    auto b = newProjectIdentity(gen, "Night Drive");
    CHECK(a.ok() && b.ok());
    CHECK(a->id != b->id);  // never derived from the title
    CHECK(!newProjectIdentity(gen, "").ok());
    CHECK(!newProjectIdentity(gen, std::string(257, 'x')).ok());
    CHECK(newProjectIdentity(gen, "bad\ttitle").error().code == "ws.identity.title");

    auto r = renamed(a.value(), "Night Drive (final)");
    CHECK(r.ok() && r->id == a->id && r->createdAt == a->createdAt && r->title == "Night Drive (final)");

    const std::string text = identityToJson(r.value()).dump();
    auto parsed = mg::Json::parse(text);
    CHECK(parsed.ok());
    auto again = identityFromJson(parsed.value());
    CHECK(again.ok() && again->id == r->id && again->createdAt == r->createdAt && again->title == r->title);
    CHECK(identityToJson(again.value()).dump() == text);  // byte-identical "reopen"

    mg::Json wrong = identityToJson(r.value());
    wrong["schema"] = mg::Json(std::string("mg.workspace.identity/2"));
    CHECK(identityFromJson(wrong).error().code == "ws.identity.schema");
    mg::Json badId = identityToJson(r.value());
    badId["id"] = mg::Json(std::string("tsk_") + r->id.uuid().toString());
    CHECK(identityFromJson(badId).error().code == "ws.id.kind");

    // v1 project export/import keeps the stamped ID; MIDI bytes are unaffected by the stamp.
    mg::gen::ComposeRequest req;
    req.title = "Identity check";
    req.seed = 7;
    auto comp = mg::gen::composeSong(req);
    CHECK(comp.ok());
    mg::Composition c = comp.value();
    auto none = projectIdOf(c);
    CHECK(none.ok() && !none->has_value());
    const auto midiBefore = mg::midi::writeSmf(mg::midi::compositionToSmf(c));
    stampProjectId(c, r->id);
    CHECK(mg::midi::writeSmf(mg::midi::compositionToSmf(c)) == midiBefore);
    const auto dir = std::filesystem::temp_directory_path() / "mg_workspace_identity_check";
    const mgtest::TempGuard tempGuard(dir);  // chore C49: removed on every exit, MG_KEEP_TEMP=1 keeps it
    std::filesystem::create_directories(dir);
    const std::string path = (dir / "stamped.mgproj").string();
    CHECK(mg::saveProject(path, c).ok());
    auto loaded = mg::loadProject(path);
    CHECK(loaded.ok());
    auto stamped = projectIdOf(loaded.value());
    CHECK(stamped.ok() && stamped->has_value() && *stamped.value() == r->id);
    loaded->title = "Renamed after import";
    CHECK(*projectIdOf(loaded.value()).value() == r->id);
    loaded->metadata[kProjectIdMetadataKey] = "wsp_not-a-uuid";
    CHECK(!projectIdOf(loaded.value()).ok());
    std::error_code ec;
    std::filesystem::remove_all(dir, ec);
    return 0;
}
}  // namespace

MG_TEST_MAIN(workspace_identity_core_check) {
    if (checkUuidFormat()) return 1;
    if (checkTypedIds()) return 1;
    if (checkGeneratorMonotonic()) return 1;
    if (checkConcurrent()) return 1;
    if (checkUtc()) return 1;
    if (checkProjectIdentity()) return 1;
    std::printf("workspace_identity_check: OK\n");
    return 0;
}
