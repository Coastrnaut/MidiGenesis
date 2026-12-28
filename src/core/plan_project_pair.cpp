// MG-5271: see include/midigenesis/core/plan_project_pair.h.
#include "midigenesis/core/plan_project_pair.h"

#include <system_error>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/record_append.h"

namespace mg {
namespace {

namespace fs = std::filesystem;

constexpr std::size_t kMaxHeaderBytes = 64 * 1024;
constexpr const char* kAsBefore = "; both files are as before";

std::string quoted(const fs::path& p) { return "'" + pathToUtf8(p) + "'"; }

// SHA-256 of the file; empty when there is none; nullopt when it can't be read (a folder, no access).
std::optional<std::string> fingerprint(const fs::path& p) {
    std::error_code ec;
    if (!fs::exists(p, ec)) return ec ? std::nullopt : std::optional<std::string>("");
    if (!fs::is_regular_file(p, ec)) return std::nullopt;
    auto h = sha256File(pathToUtf8(p));
    if (!h.ok()) return std::nullopt;
    return h.value().first;
}

fs::path fullPath(const fs::path& p) {
    std::error_code ec;
    const auto absolute = fs::absolute(p, ec);
    const auto full = fs::weakly_canonical(ec ? p : absolute, ec);
    return ec ? p.lexically_normal() : full;
}

bool sameFile(const fs::path& a, const fs::path& b) {
    std::error_code ec;
    if (fs::equivalent(a, b, ec) && !ec) return true;
    return fullPath(a) == fullPath(b);
}

struct Note {
    fs::path plan;
    std::string planBefore, planNew, projectBefore, projectNew;
    std::string projectText;
};

std::string noteText(const PlanProjectFiles& f, const std::string& planBefore, const std::string& projectBefore) {
    // Seen from the project's folder, so that a song's folder can be moved; in full when there is no such way (another drive).
    const fs::path full = fullPath(f.plan);
    const fs::path relative = full.lexically_relative(fullPath(f.project).parent_path());
    Json h = Json::object();
    h["unfinished_save"] = 1;
    h["plan"] = pathToGenericUtf8(relative.empty() ? full : relative);
    h["plan_before"] = planBefore;
    h["plan_new"] = sha256Hex(f.planText);
    h["project_before"] = projectBefore;
    h["project_new"] = sha256Hex(f.projectText);
    h["project_bytes"] = static_cast<std::int64_t>(f.projectText.size());
    return h.dump() + "\n" + f.projectText;
}

// nullopt: there is no note, or one that is damaged or of another version, which is never followed.
std::optional<Note> readNote(const fs::path& project) {
    const fs::path file = unfinishedSaveFile(project);
    std::error_code ec;
    if (!fs::is_regular_file(file, ec)) return std::nullopt;
    auto text = platform::readLimited(file, kMaxProjectFileBytes + kMaxHeaderBytes);
    if (!text.ok()) return std::nullopt;
    const std::string& s = text.value();
    const auto end = s.find('\n');
    if (end == std::string::npos || end > kMaxHeaderBytes) return std::nullopt;
    const auto parsed = Json::parse(s.substr(0, end));
    if (!parsed.ok() || !parsed.value().isObject()) return std::nullopt;
    const Json& h = parsed.value();
    for (const char* key : {"plan", "plan_before", "plan_new", "project_before", "project_new"})
        if (!h.contains(key) || !h[key].isString()) return std::nullopt;
    if (!h.contains("unfinished_save") || !h["unfinished_save"].isNumber() || h["unfinished_save"].asInt() != 1) return std::nullopt;
    Note n;
    n.projectText = s.substr(end + 1);
    n.projectNew = h["project_new"].asString();
    if (!h.contains("project_bytes") || !h["project_bytes"].isNumber() ||
        h["project_bytes"].asInt() != static_cast<std::int64_t>(n.projectText.size()) || sha256Hex(n.projectText) != n.projectNew)
        return std::nullopt;
    const fs::path plan = pathFromUtf8(h["plan"].asString());
    n.plan = plan.is_absolute() ? plan : fullPath(project).parent_path() / plan;
    n.planBefore = h["plan_before"].asString();
    n.planNew = h["plan_new"].asString();
    n.projectBefore = h["project_before"].asString();
    return n;
}

enum class State { NothingLeft, Between, Changed, Unknown };

State stateOf(const Note& n, const fs::path& project) {
    const auto plan = fingerprint(n.plan);
    const auto song = fingerprint(project);
    if (!plan || !song) return State::Unknown;
    if (*song == n.projectNew) return State::NothingLeft;
    if (*song != n.projectBefore) return State::Changed;
    if (*plan == n.planNew) return State::Between;
    return *plan == n.planBefore ? State::NothingLeft : State::Changed;
}

PairNews changedNews(const fs::path& project) {
    return {"mgl.pair.dropped", "an earlier save of " + quoted(project) +
                                    " and its plan was stopped before its end, and one of the two files was changed since; they are left as they are"};
}

void dropNote(const fs::path& project) {
    std::error_code ec;
    fs::remove(unfinishedSaveFile(project), ec);  // one that stays is found "all done" by the next command
}

// In place, though perhaps with a folder that couldn't be flushed.
bool inPlace(const Status& s) { return s.ok() || s.error().code == "io.folder_flush"; }

// The caller holds the lock.
Result<PairNews> finish(const Note& n, const fs::path& project) {
    switch (stateOf(n, project)) {
        case State::Unknown: return PairNews{};  // left for a time when both can be read; the command itself says what it can't read
        case State::NothingLeft: dropNote(project); return PairNews{};
        case State::Changed: dropNote(project); return changedNews(project);
        case State::Between: break;
    }
    if (const auto st = writeTextAtomic(pathToUtf8(project), n.projectText); !st.ok())
        return Result<PairNews>::fail(st.error().code, "an earlier save of " + quoted(project) + " and its plan was stopped between the two files and can't be finished: " +
                                                           st.error().message + "; '" + pathToUtf8(n.plan.lexically_normal()) + "' is new and " + quoted(project) +
                                                           (inPlace(st) ? " is new, too, which the disk didn't confirm" : " is as before"));
    dropNote(project);
    return PairNews{"mgl.pair.finished", "an earlier save was stopped between the plan and the project; it is finished now, " + quoted(project) + " is new, too"};
}

Status lockFailure(const platform::NamedProcessLock& lock, const fs::path& project) {
    return Status::fail("pair.busy", (lock.createFailed() ? "the lock for saving " + quoted(project) + " can't be made"
                                                          : "another program is saving " + quoted(project)) + "; nothing was written");
}

}  // namespace

fs::path unfinishedSaveFile(const fs::path& project) {
    fs::path name = ".";
    name += project.filename();
    name += ".unfinished-save";
    return project.parent_path() / name;
}

Result<PairNews> savePlanAndProject(const PlanProjectFiles& f, const PairOptions& options) {
    using R = Result<PairNews>;
    if (sameFile(f.plan, f.project)) return R::fail("pair.same_file", "the plan and the project can't be one file: " + quoted(f.plan) + "; nothing was written");
    const auto failed = [](const fs::path& file, const Error& e, const std::string& now) {
        return R::fail(e.code, "cannot write " + quoted(file) + ": " + e.message + now);
    };
    platform::NamedProcessLock lock(recordLockName(f.project));
    if (!waitForLock(lock, options.lockWait)) return R(lockFailure(lock, f.project).error());

    PairNews news;
    if (const auto earlier = readNote(f.project)) {
        auto done = finish(*earlier, f.project);
        if (!done.ok()) return done;
        news = done.value();
    }
    // What can be known before anything is written.
    for (const fs::path* p : {&f.project, &f.plan})
        if (const auto st = platform::checkReplaceable(*p); !st.ok()) return failed(*p, st.error(), kAsBefore);
    const auto projectBefore = fingerprint(f.project);
    if (!projectBefore) return failed(f.project, {"io.read", "the file that is there can't be read"}, kAsBefore);
    std::error_code ec;
    std::optional<std::string> oldPlan;
    if (fs::exists(f.plan, ec) || ec) {
        auto text = platform::readLimited(f.plan, kMaxProjectFileBytes);
        if (!text.ok()) return failed(f.plan, {"io.read", "the file that is there can't be read, so it couldn't be put back"}, kAsBefore);
        oldPlan = std::move(text.value());
    }

    const fs::path note = unfinishedSaveFile(f.project);
    if (const auto st = writeTextAtomic(pathToUtf8(note), noteText(f, oldPlan ? sha256Hex(*oldPlan) : "", *projectBefore), false); !st.ok()) {
        dropNote(f.project);
        return failed(f.project, st.error(), kAsBefore);
    }
    if (options.reached) options.reached(PairStep::Note);

    const auto plan = writeTextAtomic(pathToUtf8(f.plan), f.planText, false);
    if (!inPlace(plan)) {
        dropNote(f.project);
        return failed(f.plan, plan.error(), kAsBefore);
    }
    if (options.reached) options.reached(PairStep::Plan);

    // "Song" and "song" are one file on many disks, which shows only when there is one.
    const bool same = fs::equivalent(f.plan, f.project, ec) && !ec;
    const auto project = same ? Status::fail("pair.same_file", "the plan and the project can't be one file")
                              : writeTextAtomic(pathToUtf8(f.project), f.projectText);
    if (!inPlace(project)) {
        bool back = false;
        if (oldPlan) back = inPlace(writeTextAtomic(pathToUtf8(f.plan), *oldPlan, false));
        else back = fs::remove(f.plan, ec) || !ec;
        if (back) {
            dropNote(f.project);
            return failed(f.project, project.error(), kAsBefore);
        }
        return failed(f.project, project.error(), "; " + quoted(f.plan) + " is new and couldn't be put back, " + quoted(f.project) +
                                                      " is as before; the next 'mgl patch' or 'mgl fill' with these two files finishes the save");
    }
    if (options.reached) options.reached(PairStep::Project);
    // Not confirmed by the disk: the note stays, so that a power cut now can still be made good.
    if (!plan.ok()) return failed(f.plan, plan.error(), "; both files are new");
    if (!project.ok()) return failed(f.project, project.error(), "; both files are new");
    dropNote(f.project);
    return news;
}

Result<PairNews> finishUnfinishedSave(const fs::path& plan, const fs::path& project, const PairOptions& options) {
    std::error_code ec;
    if (!fs::exists(unfinishedSaveFile(project), ec)) return PairNews{};  // the usual case, without a lock
    platform::NamedProcessLock lock(recordLockName(project));
    if (!waitForLock(lock, options.lockWait)) return Result<PairNews>(lockFailure(lock, project).error());
    const auto note = readNote(project);
    if (!note || !sameFile(note->plan, plan)) return PairNews{};
    return finish(*note, project);
}

UnfinishedSave unfinishedSave(const fs::path& plan, const fs::path& project) {
    UnfinishedSave u;
    auto note = readNote(project);
    if (!note || !sameFile(note->plan, plan)) return u;
    const State state = stateOf(*note, project);
    if (state == State::Changed) u.news = changedNews(project);
    if (state != State::Between) return u;
    u.projectText = std::move(note->projectText);
    u.news = {"mgl.pair.unfinished", "a save was stopped between the plan and the project; this is about the finished state. The next 'mgl patch' or "
                                     "'mgl fill' with these two files writes " + quoted(project)};
    return u;
}

}  // namespace mg
