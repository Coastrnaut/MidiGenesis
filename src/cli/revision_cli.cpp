// midigenesis revisions: the command line of the revision store (MG-3632, F23; CLI by MG-3634). Offline and Qt-free.
// The store is the authority; this only reads it and asks it for leased, generation-checked pointer moves, so the CLI,
// the studio monitor and the experiment controller see the same records. Exit codes: 0 ok, 2 usage, 3 file problem,
// 7 refused (the error names why: revision.lease, revision.stale_generation, revision.stale_parent, ...).
#include <chrono>
#include <cstdint>
#include <iostream>
#include <limits>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/core/exit_codes.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/option_number.h"
#include "midigenesis/workspace/experiment_controller.h"
#include "midigenesis/workspace/revision_store.h"
#include "command_usage.h"

using namespace mg;
namespace fs = std::filesystem;

void writeRevisionsUsage(std::ostream& os) {
    os << "usage:\n"
                 "  midigenesis revisions STORE scan                       (every record, verified or why not)\n"
                 "  midigenesis revisions STORE show REVISION_ID\n"
                 "  midigenesis revisions STORE pointer|trusted|journal|recover TITLE\n"
                 "  midigenesis revisions STORE lease|release TITLE --holder NAME\n"
                 "  midigenesis revisions STORE promote TITLE CANDIDATE_ID --parent ID --generation N --holder NAME\n"
                 "  midigenesis revisions STORE rollback TITLE --generation N --holder NAME\n"
                 "  promote and rollback need the live title lease and the current generation; nothing else moves a pointer.\n";
}

namespace {

int revisionsUsage() {
    writeRevisionsUsage(std::cout);
    return exitcode::kUsage;
}

int refuse(const Error& e) {
    const bool io = e.code.rfind("io.", 0) == 0 || e.code.rfind("json.", 0) == 0;
    std::cerr << "error: [" << e.code << "] " << e.message << "\n";
    return io ? exitcode::kIo : exitcode::kRefused;
}

constexpr auto kMaxGeneration = static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max());

int print(const Json& j) {
    std::cout << j.dump(1) << "\n";
    return exitcode::kOk;
}

// The store measures lease age on the steady clock; the lease is taken on the same clock.
double now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

Json pointerJson(const std::optional<rev::Pointer>& p) {
    if (!p) return Json();
    return Json(JsonObject{{"title", p->title},
                           {"revision", p->revision},
                           {"prior", p->prior},
                           {"txn", p->txn},
                           {"source_sha256", p->pair.source},
                           {"midi_sha256", p->pair.midi},
                           {"generation", p->generation},
                           {"verified", p->verified},
                           {"available", p->available},
                           {"error", p->error}});
}

Json withId(const rev::Revision& r) {
    Json j = rev::revisionJson(r);
    j["id"] = r.id;
    return j;
}

}  // namespace

int runRevisionsCommand(int argc, char** argv) {
    if (argc < 4) return revisionsUsage();
    rev::RevisionStore store(pathFromUtf8(argv[2]));
    const std::string sub = argv[3];
    std::vector<std::string> pos;
    std::map<std::string, std::string> opt;
    for (int i = 4; i < argc; ++i) {
        const std::string a = argv[i];
        if (a.rfind("--", 0) == 0 && i + 1 < argc) opt[a.substr(2)] = argv[++i];
        else if (a.rfind("--", 0) == 0) return revisionsUsage();
        else pos.push_back(a);
    }
    if (opt.count("generation"))  // MG-4870: a number is read whole
        if (const auto n = readWhole("--generation", opt["generation"], 0, kMaxGeneration); !n.ok()) {
            std::cerr << "error: [" << n.error().code << "] " << n.error().message << "\n";
            return exitcode::kUsage;
        }
    auto generation = [&]() -> std::optional<std::int64_t> {
        if (!opt.count("generation")) return std::nullopt;
        return static_cast<std::int64_t>(readWhole("--generation", opt["generation"], 0, kMaxGeneration).value());
    };
    const std::string holder = opt.count("holder") ? opt["holder"] : std::string();

    if (sub == "scan" && pos.empty() && opt.empty()) {
        JsonArray rows;
        for (const auto& s : store.scan()) {
            Json row = withId(s.revision);
            row["file"] = s.file;
            row["verified"] = s.verified;
            row["reason"] = s.reason;
            rows.push_back(std::move(row));
        }
        return print(Json(JsonObject{{"schema", "mg.revision.scan/1"}, {"revisions", Json(std::move(rows))}}));
    }
    if (sub == "show" && pos.size() == 1 && opt.empty()) {
        auto r = store.revision(pos[0]);
        return r ? print(withId(r.value())) : refuse(r.error());
    }
    if ((sub == "pointer" || sub == "trusted") && pos.size() == 1 && opt.empty()) {
        auto p = sub == "pointer" ? store.pointer(pos[0]) : store.trusted(pos[0]);
        return p ? print(pointerJson(p.value())) : refuse(p.error());
    }
    if (sub == "journal" && pos.size() == 1 && opt.empty()) {
        auto j = store.journal(pos[0]);
        if (!j) return refuse(j.error());
        JsonArray rows(j.value().begin(), j.value().end());
        return print(Json(std::move(rows)));
    }
    if (sub == "recover" && pos.size() == 1 && opt.empty()) {
        auto r = store.recover(pos[0]);
        return r ? print(r.value()) : refuse(r.error());
    }
    if ((sub == "lease" || sub == "release") && pos.size() == 1 && opt.size() == 1 && !holder.empty()) {
        if (sub == "release") {
            auto st = exper::releaseLease(store.root(), pos[0], holder);
            return st ? print(Json(JsonObject{{"title", pos[0]}, {"released", true}})) : refuse(st.error());
        }
        auto l = exper::takeLease(store.root(), pos[0], holder, now(), 3600);
        if (!l) return refuse(l.error());
        return print(Json(JsonObject{{"title", l.value().title}, {"holder", l.value().holder}, {"generation", l.value().generation}}));
    }
    if (sub == "promote" && pos.size() == 2 && opt.size() == 3 && opt.count("parent") && generation() && !holder.empty()) {
        rev::RevisionStore::Promotion p;
        p.title = pos[0];
        p.candidate = pos[1];
        p.expectedParent = opt["parent"];
        p.expectedGeneration = *generation();
        p.holder = holder;
        auto r = store.promote(p);
        return r ? print(r.value()) : refuse(r.error());
    }
    if (sub == "rollback" && pos.size() == 1 && opt.size() == 2 && generation() && !holder.empty()) {
        auto r = store.rollback(pos[0], *generation(), holder);
        return r ? print(r.value()) : refuse(r.error());
    }
    return revisionsUsage();
}
