// MG-2214 backlog.cap_0573.ac01_library_facts_per_location (Qt-free): when one workspace identity is sighted at several
// locations the library keeps each location's versions, branches, last commit and interrupted state (sorted by path,
// newest sighting per path), round-trips them through the file and drops them when the identity is found at one place.
// Older library files (no "locations" key, hand-written here in the earlier writer's exact format) load and re-save
// byte-identically, and single-location rebuilds write no new key. A damaged "locations" is refused. The planted fault
// (keeping only the newest copy's facts) is caught by the hand oracle.
#include "mg_test_main.h"
#include "mg_temp_dir.h"
#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/workspace/library_index.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
namespace fs = std::filesystem;
using namespace mg::ws;

WorkspaceId newId() { return WorkspaceId(processIdGenerator().nextUuid().value()); }

WorkspaceSighting at(const std::string& path, const WorkspaceId& id, std::uint64_t seq, std::size_t versions, std::size_t branches,
                     bool interrupted = false, const std::string& reason = {}) {
    WorkspaceSighting s;
    s.path = path;
    s.id = id;
    s.title = "Night Drive";
    s.headSequence = seq;
    s.versions = versions;
    s.branches = branches;
    s.lastCommit = UtcTime{1000 * static_cast<std::int64_t>(seq)};
    s.interrupted = interrupted;
    s.interruptedReason = reason;
    return s;
}

// The oracle: what the musician must see for each copy.
bool facts(const LocationFacts& l, const std::string& path, std::uint64_t seq, std::size_t v, std::size_t b, bool intr,
           const std::string& reason) {
    return l.path == path && l.headSequence == seq && l.versions == v && l.branches == b && l.interrupted == intr &&
           l.interruptedReason == reason && l.lastCommit && l.lastCommit->ms == 1000 * static_cast<std::int64_t>(seq);
}

int checkPerLocation() {
    const WorkspaceId id = newId();
    // B is listed first and A twice (an older and a newer sighting of the same path).
    const std::vector<WorkspaceSighting> seen = {at("E:/backup/night", id, 7, 7, 1, true, "agent task left running"),
                                                 at("D:/songs/night", id, 9, 9, 2), at("D:/songs/night", id, 12, 12, 2)};
    LibraryIndex idx = rebuildLibrary(seen, {}, std::nullopt, UtcTime{10});
    CHECK(idx.entries.size() == 1);
    const LibraryEntry& e = idx.entries[0];
    CHECK(e.state == EntryState::Ambiguous);
    CHECK(e.versions == 12 && e.branches == 2 && !e.interrupted);  // the summary stays the newest copy's
    CHECK(e.locations.size() == 2);                                // planted fault: newest-only keeps 0 or 1
    CHECK(facts(e.locations[0], "D:/songs/night", 12, 12, 2, false, ""));
    CHECK(facts(e.locations[1], "E:/backup/night", 7, 7, 1, true, "agent task left running"));

    // JSON and file round trip.
    auto back = libraryFromJson(libraryToJson(idx));
    CHECK(back.ok());
    CHECK(back->entries[0].locations.size() == 2);
    CHECK(facts(back->entries[0].locations[1], "E:/backup/night", 7, 7, 1, true, "agent task left running"));
    CHECK(libraryToJson(back.value()).dump(1) == libraryToJson(idx).dump(1));
    mgtest::ScopedTempDir dir("mg2214");
    CHECK(dir.ok());
    const std::string file = (dir.path() / "songs.library.json").string();
    CHECK(saveLibrary(file, idx).ok());
    auto loaded = loadLibrary(file);
    CHECK(loaded.ok() && loaded->entries[0].locations.size() == 2);

    // Missing keeps the last known records; found at one place drops them.
    LibraryIndex gone = rebuildLibrary({}, {}, idx, UtcTime{20});
    CHECK(gone.entries[0].state == EntryState::Missing && gone.entries[0].locations.size() == 2);
    LibraryIndex single = rebuildLibrary({at("D:/songs/night", id, 13, 13, 2)}, {}, idx, UtcTime{30});
    CHECK(single.entries[0].state == EntryState::Ok && single.entries[0].locations.empty());
    CHECK(libraryToJson(single).dump().find("\"locations\"") == std::string::npos);

    // Resolution that moves to the one remaining copy clears them with the ambiguity.
    LibraryIndex r = idx;
    const auto res = resolveWorkspace(r, id, [](const std::string&) { return std::optional<WorkspaceId>{}; },
                                      {at("E:/backup/night", id, 7, 7, 1)});
    CHECK(res.kind == ResolveKind::Moved && r.entries[0].locations.empty());
    return 0;
}

int checkDamaged() {
    const WorkspaceId id = newId();
    LibraryIndex idx = rebuildLibrary({at("A:/x", id, 2, 2, 1), at("B:/x", id, 3, 3, 1)}, {}, std::nullopt, UtcTime{10});
    mg::Json j = libraryToJson(idx);
    mg::Json bad = j;
    bad["entries"].mutArray()[0]["locations"] = mg::Json("not a list");
    CHECK(!libraryFromJson(bad).ok() && libraryFromJson(bad).error().code == "ws.library.schema");
    mg::Json bad2 = j;
    bad2["entries"].mutArray()[0]["locations"].mutArray()[0]["versions"] = mg::Json("two");
    CHECK(!libraryFromJson(bad2).ok());
    return 0;
}

// An older library file, written in the earlier writer's exact format (dump(1) plus a newline), without "locations".
std::string olderFile(const std::string& a, const std::string& b, const std::string& c) {
    return std::string("{\n \"builtAt\": \"1970-01-01T00:00:00.010Z\",\n \"entries\": [\n") +
           "  {\n   \"branches\": 1,\n   \"headSequence\": 3,\n   \"id\": \"" + a + "\",\n   \"interrupted\": false,\n" +
           "   \"interruptedReason\": \"\",\n   \"lastCommit\": \"1970-01-01T00:00:03.000Z\",\n   \"lastOpened\": null,\n" +
           "   \"otherPaths\": [],\n   \"path\": \"D:/a\",\n   \"state\": \"ok\",\n   \"title\": \"A ok\",\n   \"versions\": 3\n  },\n" +
           "  {\n   \"branches\": 2,\n   \"headSequence\": 9,\n   \"id\": \"" + b + "\",\n   \"interrupted\": true,\n" +
           "   \"interruptedReason\": \"session left open\",\n   \"lastCommit\": \"1970-01-01T00:00:09.000Z\",\n" +
           "   \"lastOpened\": \"1970-01-01T00:00:00.100Z\",\n   \"otherPaths\": [\n    \"D:/b\",\n    \"E:/b\"\n   ],\n" +
           "   \"path\": \"\",\n   \"state\": \"ambiguous\",\n   \"title\": \"B copies\",\n   \"versions\": 9\n  },\n" +
           "  {\n   \"branches\": 1,\n   \"headSequence\": 1,\n   \"id\": \"" + c + "\",\n   \"interrupted\": false,\n" +
           "   \"interruptedReason\": \"\",\n   \"lastCommit\": null,\n   \"lastOpened\": null,\n   \"otherPaths\": [],\n" +
           "   \"path\": \"D:/c\",\n   \"state\": \"missing\",\n   \"title\": \"C missing\",\n   \"versions\": 1\n  }\n" +
           " ],\n \"schema\": \"mg.workspace.library/1\",\n \"unreadable\": [\n  {\n   \"error\": \"ws.store.corrupt\",\n" +
           "   \"path\": \"D:/broken\"\n  }\n ]\n}\n";
}

int checkOlderFile() {
    std::vector<WorkspaceId> ids = {newId(), newId(), newId()};
    const std::string text = olderFile(ids[0].str(), ids[1].str(), ids[2].str());
    mgtest::ScopedTempDir dir("mg2214old");
    CHECK(dir.ok());
    const std::string file = (dir.path() / "old.library.json").string();
    CHECK(mg::writeTextAtomic(file, text, false).ok());
    auto idx = loadLibrary(file);
    CHECK(idx.ok());
    CHECK(idx->entries.size() == 3);
    for (const auto& e : idx->entries) CHECK(e.locations.empty());
    CHECK(idx->entries[1].otherPaths.size() == 2 && idx->entries[1].interrupted);
    const std::string again = (dir.path() / "again.library.json").string();
    CHECK(saveLibrary(again, idx.value()).ok());
    auto bytes = mg::readText(again, 1 << 20);
    CHECK(bytes.ok());
    CHECK(bytes.value() == text);  // byte-identical re-save
    return 0;
}
}  // namespace

MG_TEST_MAIN(workspace_library_locations_check) {
    if (checkPerLocation() || checkDamaged() || checkOlderFile()) return 1;
    std::printf("workspace_library_locations_check: OK\n");
    return 0;
}
