// MG-3016: every entry of the album run result's `repairs` (AlbumRun::resultJson, the `studio auto album` answer) names
// its fault in the words of the frozen failure taxonomy and gives the album score before the repair, and with a candidate
// the score after, the difference and the kept score. Case `entries`: the scripted seam album (accepted), held-break
// (held_broken) and the t1+t2-locked seam album (lock): every entry is checked against the decision log (SC-001); the
// decision log records and the album_stop body (AlbumRun::toJson) carry none of the new keys (FR-005). Case `planted`:
// the same checker rejects three planted wrong entries made from real ones by one edit (FR-006, SC-002). Offline and
// mock only, 0 USD.
#include "mg_test_main.h"

#include "album_loop_common.h"
#include "midigenesis/orchestration/autonomy_faults.h"

using namespace albumtest;

namespace {

struct Run {
    Json result;                          // AlbumRun::resultJson()
    Json stopBody;                        // AlbumRun::toJson()
    std::vector<DecisionRecord> records;  // the album session's records of this run
};

std::optional<Run> runAlbum(const fs::path& root, const std::string& name, bool scripts, std::set<std::string> locked = {}) {
    auto o = loadAlbum(root, name, scripts);
    if (!o) return std::nullopt;
    o->lockedTracks = std::move(locked);
    AlbumWorld aw;
    auto run = aw.album->run(*o);
    if (!run.ok()) {
        std::fprintf(stderr, "%s: %s %s\n", name.c_str(), run.error().code.c_str(), run.error().message.c_str());
        return std::nullopt;
    }
    return Run{run.value().resultJson(), run.value().toJson(), aw.records(run.value())};
}

// The rules of SC-001 / FR-001..FR-004 for one result against its decision log. Returns "" or the first broken rule.
std::string check(const Run& r) {
    const auto& checks = r.result["checks"].asArray();
    auto faultsBefore = [&](std::int64_t pass) -> std::int64_t {  // fault count of the latest album check before the pass
        std::int64_t n = -1;
        for (const auto& c : checks)
            if (c["round"].asInt() < pass) n = static_cast<std::int64_t>(c["faults"].asArray().size());
        return n;
    };
    auto faultsAt = [&](std::int64_t pass) -> std::int64_t {
        for (const auto& c : checks)
            if (c["round"].asInt() == pass) return static_cast<std::int64_t>(c["faults"].asArray().size());
        return -1;
    };
    for (const auto& e : r.result["repairs"].asArray()) {
        const std::int64_t pass = e["pass"].asInt();
        const std::string code = e["code"].asString(), reason = e["reason"].asString();
        const std::string where = "pass " + std::to_string(pass) + ": ";
        if (code.empty() != !e.contains("name")) return where + "name present exactly when there is a code";
        if (!code.empty()) {
            const auto* f = mg::orch::failureCode(code);
            if (!f || e["name"].asString() != f->meaning) return where + "name is not the taxonomy meaning of " + code;
        }
        if (!e.contains("score_before")) return where + "no score_before";
        if (e["score_before"]["faults"].asInt() != faultsBefore(pass)) return where + "score_before.faults";
        const Json* step = nullptr;
        for (const auto& rec : r.records)
            if (rec.step["kind"].asString() == "album_repair" && rec.step["iteration"].asInt() == pass) step = &rec.step;
        if (!step) return where + "no album_repair step";
        const Json& ev = (*step)["evaluation"];
        for (const char* k : {"name", "score_before", "score_after", "score_difference", "kept"})
            if (ev.contains(k)) return where + "the decision log step carries " + k;
        const bool candidate = ev.contains("satisfied_after");
        if (candidate != e.contains("score_after") || candidate != e.contains("score_difference") || candidate != e.contains("kept"))
            return where + "after, difference and kept exactly with a candidate";
        if (!candidate) continue;
        if (e["score_before"]["satisfied"].asInt() != ev["satisfied_before"].asInt()) return where + "score_before.satisfied";
        if (e["score_after"]["satisfied"].asInt() != ev["satisfied_after"].asInt()) return where + "score_after.satisfied";
        for (const char* k : {"satisfied", "faults"})
            if (e["score_difference"][k].asInt() != e["score_after"][k].asInt() - e["score_before"][k].asInt())
                return where + "score_difference." + k;
        if (e["kept"].asString() != (reason == "accepted" ? "after" : "before")) return where + "kept";
        if (reason == "accepted" && e["score_after"]["faults"].asInt() != faultsAt(pass)) return where + "score_after.faults";
    }
    for (const auto& e : r.stopBody["repairs"].asArray())
        for (const char* k : {"name", "score_before", "score_after", "score_difference", "kept"})
            if (e.contains(k)) return "the album_stop body carries " + std::string(k);
    return {};
}

int entries(const fs::path& root) {
    auto seam = runAlbum(root, "seam-1-2", true);
    auto held = runAlbum(root, "held-break", true);
    auto lock = runAlbum(root, "seam-1-2", false, {"t1", "t2"});
    CHECK(seam && held && lock);
    for (const Run* r : {&*seam, &*held, &*lock}) {
        const std::string bad = check(*r);
        if (!bad.empty()) std::fprintf(stderr, "album_repair_report: %s\n", bad.c_str());
        CHECK(bad.empty());
    }
    const Json& acc = seam->result["repairs"].asArray().front();
    CHECK(acc["reason"].asString() == "accepted" && acc["kept"].asString() == "after");
    CHECK(acc["name"].asString() == mg::orch::failureCode("auto.album.relation")->meaning);
    const auto more = acc["score_difference"]["satisfied"].asInt(), left = acc["score_difference"]["faults"].asInt();
    CHECK(more > 0 || (more == 0 && left < 0));  // the album got better
    const Json& hb = held->result["repairs"].asArray().front();
    CHECK(hb["reason"].asString() == "held_broken" && hb["kept"].asString() == "before" && hb.contains("score_after"));
    const Json& lk = lock->result["repairs"].asArray().front();
    CHECK(lk["reason"].asString() == "lock" && lk.contains("score_before") && !lk.contains("score_after") && !lk.contains("kept"));
    std::printf("album_repair_report entries: OK\n");
    return 0;
}

int planted(const fs::path& root) {
    auto seam = runAlbum(root, "seam-1-2", true);
    auto held = runAlbum(root, "held-break", true);
    CHECK(seam && held);
    CHECK(check(*seam).empty() && check(*held).empty());
    int rejected = 0;
    {  // PF-1: the name removed while the code is set
        Run r = *seam;
        Json reps = r.result["repairs"];
        Json first = reps.asArray().front();
        CHECK(!first["code"].asString().empty());
        JsonObject o = first.asObject();
        o.erase("name");
        reps.mutArray().front() = Json(std::move(o));
        r.result["repairs"] = reps;
        rejected += !check(r).empty();
    }
    {  // PF-2: score_difference.satisfied changed by one
        Run r = *seam;
        Json reps = r.result["repairs"];
        reps.mutArray().front()["score_difference"]["satisfied"] = reps.mutArray().front()["score_difference"]["satisfied"].asInt() + 1;
        r.result["repairs"] = reps;
        rejected += !check(r).empty();
    }
    {  // PF-3: kept set to "after" on the held_broken entry
        Run r = *held;
        Json reps = r.result["repairs"];
        CHECK(reps.mutArray().front()["reason"].asString() == "held_broken");
        reps.mutArray().front()["kept"] = Json(std::string("after"));
        r.result["repairs"] = reps;
        rejected += !check(r).empty();
    }
    std::fprintf(stderr, "album_repair_report planted: %d of 3 rejected\n", rejected);
    CHECK(rejected == 3);
    std::printf("album_repair_report planted: OK\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(album_repair_report_check, int argc, char** argv) {
    if (argc < 3) {
        std::fprintf(stderr, "usage: album_repair_report_check <source root> entries|planted\n");
        return 2;
    }
    const fs::path root = argv[1];
    const std::string mode = argv[2];
    if (mode == "entries") return entries(root);
    if (mode == "planted") return planted(root);
    std::fprintf(stderr, "album_repair_report_check: unknown case %s\n", mode.c_str());
    return 2;
}
