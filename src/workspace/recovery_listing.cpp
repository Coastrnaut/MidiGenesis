// Recovery listing (MG-1643 AC-1). Contract:
// specs/1643-mg-1643-song-workspace-musician-present-part-2-of-2/contracts/recovery-and-history.md (research R1).
#include "midigenesis/workspace/recovery_listing.h"

#include <algorithm>
#include <filesystem>
#include <system_error>

#include "midigenesis/core/fs.h"
#include "midigenesis/workspace/service.h"

namespace mg::ws {
namespace fs = std::filesystem;

namespace {

// The newest main version whose content reads and that no graph finding names.
Status findLastVerified(WorkspaceStore& store, RecoveryListing& out) {
    auto svc = WorkspaceService::open(store);
    if (!svc.ok()) return svc.error();
    auto report = svc->verifyGraph(true);
    if (!report.ok()) return report.error();
    auto history = svc->history("main", kMaxHistoryLimit);
    if (!history.ok()) return history.error();
    for (const auto& v : history.value()) {  // newest first
        const std::string id = v.record.id.str();
        if (!svc->snapshotAt(id).ok()) continue;
        const bool named = std::any_of(report->findings.begin(), report->findings.end(), [&](const GraphFinding& f) { return f.subject == id; });
        if (named) continue;
        out.lastVerified = v.record.id;
        out.lastVerifiedSequence = v.record.sequence;
        break;
    }
    return okStatus();
}

Result<std::string> songIdOf(WorkspaceStore& store) {
    auto rd = store.read();
    if (!rd.ok()) return rd.error();
    auto ws = rd.value()->workspace();
    if (!ws.ok()) return ws.error();
    if (!ws.value()) return Result<std::string>::fail("ws.recovery.open", "the folder holds no song");
    return ws.value()->id.str();
}

}  // namespace

Result<RecoveryListing> recoveryListing(const std::string& originalFolder, const std::string& databaseFileName, const StoreOpener& open) {
    using R = Result<RecoveryListing>;
    const fs::path folder = pathFromUtf8(originalFolder);
    auto original = open(pathToUtf8(folder / pathFromUtf8(databaseFileName)), true);
    if (!original.ok()) return R::fail("ws.recovery.open", "the song does not open: " + original.error().code);
    auto songId = songIdOf(*original.value());
    if (!songId.ok()) return R::fail("ws.recovery.open", "the song does not open: " + songId.error().code);
    RecoveryListing out;
    if (auto st = findLastVerified(*original.value(), out); !st.ok()) return st.error();

    // Sibling folders, in name order, at most kRecoveryListLimit checked.
    std::error_code ec;
    std::vector<fs::path> siblings;
    const fs::path parent = folder.parent_path();
    for (fs::directory_iterator it(parent, ec), end; !ec && it != end; it.increment(ec)) {
        std::error_code dc;
        if (!it->is_directory(dc) || dc) continue;
        if (fs::equivalent(it->path(), folder, dc)) continue;
        siblings.push_back(it->path());
    }
    std::sort(siblings.begin(), siblings.end());
    std::size_t checked = 0;
    for (const auto& dir : siblings) {
        std::error_code fc;
        const fs::path db = dir / pathFromUtf8(databaseFileName);
        if (!fs::is_regular_file(db, fc) || fc) continue;  // not a song folder
        if (checked++ == kRecoveryListLimit) break;
        CopyEntry entry;
        entry.folderName = pathToUtf8(dir.filename());
        auto copy = open(pathToUtf8(db), true);
        if (!copy.ok()) {
            entry.errorCode = copy.error().code;
            out.copies.push_back(std::move(entry));
            continue;
        }
        auto copyId = songIdOf(*copy.value());
        if (!copyId.ok()) {
            entry.errorCode = copyId.error().code;
            out.copies.push_back(std::move(entry));
            continue;
        }
        if (copyId.value() != songId.value()) continue;  // another song
        auto svc = WorkspaceService::open(*copy.value());
        auto head = svc.ok() ? svc->snapshot("main") : Result<Snapshot>(svc.error());
        if (!head.ok()) {
            entry.errorCode = head.error().code;
            out.copies.push_back(std::move(entry));
            continue;
        }
        auto rd = copy.value()->read();
        if (!rd.ok()) return rd.error();
        auto label = songLabel(*rd.value());
        if (!label.ok()) return label.error();
        rd.value().reset();
        entry.label = std::move(label).take();
        auto cmp = compareHistories(*original.value(), *copy.value());
        if (!cmp.ok()) return cmp.error();
        entry.missing = std::move(cmp.value().onlyFirst);
        entry.openable = true;
        out.copies.push_back(std::move(entry));
    }
    return out;
}

}  // namespace mg::ws
