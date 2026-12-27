// MG-4833: the reader for files that guard money, a consent or an approval. See include/midigenesis/core/guard_file.h.
#include "midigenesis/core/guard_file.h"

#include <system_error>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"

namespace mg::guard {
namespace fs = std::filesystem;

namespace {
std::string shown(const fs::path& p) {
    fs::path native = p;
    return pathToUtf8(native.make_preferred());
}
fs::path withEnding(fs::path p, const std::string& ending) {
    p += ending;
    return p;
}
}  // namespace

Look look(const fs::path& file, std::size_t maxBytes, const std::function<bool()>& usedBefore,
          const std::function<std::string(const std::string&)>& problem) {
    Look out;
    std::error_code ec;
    const fs::file_status st = fs::status(file, ec);
    if (st.type() == fs::file_type::not_found) {
        out.state = usedBefore && usedBefore() ? State::Gone : State::Never;
        return out;
    }
    out.state = State::Unreadable;
    if (ec || st.type() == fs::file_type::none || st.type() == fs::file_type::unknown) {
        out.reason = "it can't be opened";
        return out;
    }
    if (st.type() != fs::file_type::regular) {
        out.reason = "it is not a file";
        return out;
    }
    auto text = platform::readLimited(file, maxBytes);
    if (!text.ok()) {
        out.reason = text.error().code == "io.too_large" ? "it is too large" : "it can't be opened";
        return out;
    }
    if (problem) out.reason = problem(text.value());
    if (!out.reason.empty()) return out;
    out.state = State::Readable;
    out.text = std::move(text).take();
    return out;
}

std::string sentence(const Look& l, const fs::path& file, const std::string& what) {
    if (l.usable()) return {};
    const std::string named = what + " " + shown(file);
    if (l.state == State::Gone) return named + " is missing, although earlier records show that it was there";
    return named + " can't be read (" + l.reason + ")";
}

Result<fs::path> keepAside(const fs::path& file) {
    using R = Result<fs::path>;
    for (int n = 1; n < 1000; ++n) {
        const fs::path target = withEnding(file, ".unreadable-" + std::to_string(n));
        const Status s = platform::placeNewFile(file, target);
        // io.folder_flush: the file has its new name, only the flush of the folder failed.
        if (s.ok() || s.error().code == "io.folder_flush") return target;
        if (s.error().code != "io.exists")
            return R::fail("guard.not_kept", shown(file) + " could not be kept under another name (" + s.error().message + "); nothing was changed");
    }
    return R::fail("guard.not_kept", "there are already 999 kept copies of " + shown(file) + "; nothing was changed");
}

fs::path decisionsFile(const fs::path& file) { return withEnding(file, ".decisions.jsonl"); }

Status recordDecision(const fs::path& file, const std::string& decision, const Json& details, std::int64_t at) {
    const Json line(JsonObject{{"schema", Json("mg.guard_decision/1")}, {"file", Json(pathToUtf8(file.filename()))}, {"decision", Json(decision)},
                               {"details", details}, {"at", Json(at)}});
    std::error_code ec;
    fs::create_directories(file.parent_path(), ec);
    fs::path canon = fs::weakly_canonical(file, ec);
    if (ec) canon = file;
    platform::NamedProcessLock lock("mgguard-" + sha256Hex(pathToUtf8(canon)).substr(0, 32));  // two programs never mix their lines
    if (!lock.acquire(true) && !lock.createFailed())
        return Status::fail("guard.decision_unsaved", "another program is writing " + shown(decisionsFile(file)) + "; nothing was changed");
    if (auto s = platform::appendDurable(decisionsFile(file), line.dump() + "\n"); !s.ok())
        return Status::fail("guard.decision_unsaved", "the decision could not be recorded in " + shown(decisionsFile(file)) + " (" + s.error().message +
                                                          "); nothing was changed");
    return okStatus();
}

}  // namespace mg::guard
