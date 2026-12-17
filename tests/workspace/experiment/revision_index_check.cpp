// MG-3632 (F23): the rebuildable SQLite index over the revision store (workspace_qt.revision_index_rebuild). Builds a
// store with an original, a private step, a final pair, two aliased siblings, a partial, a quarantined and a damaged
// record; indexes it; deletes the index and rebuilds it; both answer identically (lineage, siblings, aliases, failure
// reasons) and active selections hold verified revisions only. Synthetic, offline.
#include "mg_test_main.h"

#include <QCoreApplication>

#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/revision_store.h"
#include "midigenesis/workspace_qt/revision_index.h"

#define CHECK(x) do { if (!(x)) { std::printf("revision_index_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {
namespace fs = std::filesystem;
using namespace mg;

rev::Revision make(rev::RevisionStore& st, const std::string& kind, const std::string& parent, const std::string& tag,
                   const std::string& alias = "", const std::string& status = "verified") {
    rev::Revision r;
    r.title = "146";
    r.kind = kind;
    r.parent = parent;
    r.pair.source = st.putArtifact("source " + tag).value();
    r.pair.midi = st.putArtifact("midi " + tag).value();
    r.alias = alias;
    r.status = status;
    if (status != "verified") r.failure = tag + " never verified";
    return st.addRevision(r).value();
}

std::string answers(ws::RevisionIndex& ix, const std::vector<std::string>& ids) {
    std::string out;
    for (const auto& x : ix.active("146").value()) out += "A:" + x + "\n";
    for (const auto& id : ids) {
        for (const auto& x : ix.lineage(id).value()) out += "L:" + id + ">" + x + "\n";
        for (const auto& x : ix.siblings(id).value()) out += "S:" + id + ">" + x + "\n";
    }
    for (const auto& x : ix.aliases("146").value()) out += "N:" + x + "\n";
    for (const auto& f : ix.failures().value()) out += "F:" + f.id + ":" + f.reason + "\n";
    return out;
}
}  // namespace

MG_TEST_MAIN_ARGS(revision_index_check, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    if (argc < 2) return 2;
    const fs::path root = fs::path(argv[1]) / "revision-index";
    std::error_code ec;
    fs::remove_all(root, ec);
    rev::RevisionStore st(root / "store");
    const auto o = make(st, "original", "", "O");
    const auto s = make(st, "step", o.id, "S");
    const auto f = make(st, "final", s.id, "F");
    const auto a = make(st, "sibling", o.id, "A", "take-1");
    const auto b = make(st, "sibling", o.id, "B", "take-2");
    const auto p = make(st, "sibling", o.id, "P", "", "partial");
    const auto q = make(st, "sibling", o.id, "Q", "", "quarantined");
    // A damaged record on disk.
    const auto d = make(st, "sibling", o.id, "D");
    CHECK(platform::saveAtomic(root / "store" / "revisions" / (d.id + ".json"), "{\"id\":\"" + d.id + "\"}\n").ok());

    const std::string db = (root / "index.sqlite").string();
    auto c1 = ws::RevisionIndex::rebuild(st, db);
    CHECK(c1.ok() && c1.value().verified == 5 && c1.value().failures == 3);
    const std::vector<std::string> ids{o.id, s.id, f.id, a.id, b.id, p.id};
    std::string first;
    {
        auto ix = ws::RevisionIndex::open(db);
        CHECK(ix.ok());
        auto& x = *ix.value();
        const auto lin = x.lineage(f.id).value();
        CHECK(lin.size() == 3 && lin[0] == f.id && lin[1] == s.id && lin[2] == o.id);
        const auto sib = x.siblings(a.id).value();
        CHECK(sib.size() == 2);  // S and B share O with A; P, Q and D are not verified
        const auto act = x.active("146").value();
        CHECK(act.size() == 5);
        for (const auto& id : act) CHECK(id != p.id && id != q.id && id != d.id);
        const auto fails = x.failures().value();
        CHECK(fails.size() == 3);
        bool sawPartial = false;
        for (const auto& fl : fails) sawPartial |= fl.id == p.id && fl.reason.find("partial") == 0;
        CHECK(sawPartial);
        CHECK(x.aliases("146").value().size() == 2);
        first = answers(x, ids);
    }
    // Delete the disposable index and rebuild it from the checked JSON alone.
    fs::remove(db, ec);
    CHECK(!fs::exists(db));
    auto c2 = ws::RevisionIndex::rebuild(st, db);
    CHECK(c2.ok() && c2.value().verified == c1.value().verified && c2.value().failures == c1.value().failures);
    {
        auto ix = ws::RevisionIndex::open(db);
        CHECK(ix.ok() && answers(*ix.value(), ids) == first);
    }
    std::printf("revision_index_check: OK\n");
    return 0;
}
