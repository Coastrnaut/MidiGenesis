// MG-5271: see include/midigenesis/core/plan_project_pair.h.
#include "midigenesis/core/plan_project_pair.h"

#include <system_error>
#include <utility>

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
    const auto text = platform::readLimited(p, kMaxProjectFileBytes + kMaxHeaderBytes);  // waits for a file that is held for a moment
    if (!text.ok()) return std::nullopt;
    return sha256Hex(text.value());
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

// In place, though perhaps with a folder that couldn't be flushed.
bool inPlace(const Status& s) { return s.ok() || s.error().code == "io.folder_flush"; }

struct SavedNote {
    fs::path plan;
    std::string planBefore, planNew, projectBefore, projectNew;
    std::string projectText;
};

fs::path backupOf(const fs::path& file) {
    fs::path p = file;
    p += ".bak";
    return p;
}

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

// nullopt: damaged, or of another version; never followed.
std::optional<SavedNote> parseNote(const std::string& s, const fs::path& project) {
    const auto end = s.find('\n');
    if (end == std::string::npos || end > kMaxHeaderBytes) return std::nullopt;
    const auto parsed = Json::parse(s.substr(0, end));
    if (!parsed.ok() || !parsed.value().isObject()) return std::nullopt;
    const Json& h = parsed.value();
    for (const char* key : {"plan", "plan_before", "plan_new", "project_before", "project_new"})
        if (!h.contains(key) || !h[key].isString()) return std::nullopt;
    if (!h.contains("unfinished_save") || !h["unfinished_save"].isNumber() || h["unfinished_save"].asInt() != 1) return std::nullopt;
    SavedNote n;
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

Error notJudged(const fs::path& project, const fs::path& file) {
    return {"io.read", "an earlier save of " + quoted(project) + " may not be finished, and " + quoted(file) +
                           " can't be read just now; nothing was changed, try again"};
}

struct Found {
    std::optional<SavedNote> note;
    PairNews news;  // a damaged note
};
// An error: a note is there and can't be read, so nobody knows whether the two files belong together.
Result<Found> readNote(const fs::path& project) {
    const fs::path file = unfinishedSaveFile(project);
    std::error_code ec;
    if (!fs::exists(file, ec) && !ec) return Found{};
    const auto text = platform::readLimited(file, kMaxProjectFileBytes + kMaxHeaderBytes);
    if (!text.ok()) return Result<Found>(notJudged(project, file));
    Found f{parseNote(text.value(), project), {}};
    if (!f.note)
        f.news = {"mgl.pair.damaged", "the file " + quoted(file) + " of an earlier save is damaged and isn't used; the next 'mgl patch' or 'mgl fill' that saves " +
                                          quoted(project) + " replaces it"};
    return f;
}

enum class State { NothingLeft, Between, Changed };

Result<State> stateOf(const SavedNote& n, const fs::path& project) {
    const auto plan = fingerprint(n.plan);
    if (!plan) return Result<State>(notJudged(project, n.plan.lexically_normal()));
    const auto song = fingerprint(project);
    if (!song) return Result<State>(notJudged(project, project));
    if (*song == n.projectNew) return State::NothingLeft;
    if (*plan == n.planBefore && *plan != n.planNew) return State::NothingLeft;  // it was stopped before it had changed anything
    if (*song != n.projectBefore) return State::Changed;
    if (*plan == n.planNew) return State::Between;
    return State::Changed;
}

// The song is whole only in the note then: a reading command says it, a writing one keeps that song under a name of its own.
std::string changedText(const SavedNote& n, const fs::path& project) {
    std::string text = "a save of " + quoted(project) + " and its plan may not have reached its end, and one of the two files was changed since; both are left as they are";
    if (n.planBefore != n.planNew) text += ". The plan and the project may not belong together any more";
    return text;
}

void dropNote(const fs::path& project) {
    const fs::path note = unfinishedSaveFile(project);
    std::error_code ec;
    platform::tryWhileHeld({note}, [&] { return fs::remove(note, ec) || !ec; });  // one that stays is found "all done" by the next command
}

// The backup of a file as it is before a save.
struct OlderBackup {
    fs::path file;
    bool none = false;
    std::optional<std::string> text = {};  // nullopt: there is none, or it can't be read
    bool known() const { return none || text; }
};
OlderBackup olderBackup(const fs::path& saved) {
    OlderBackup b{backupOf(saved)};
    std::error_code ec;
    b.none = !fs::exists(b.file, ec) && !ec;
    if (b.none) return b;
    if (auto text = platform::readLimited(b.file, kMaxProjectFileBytes + kMaxHeaderBytes); text.ok()) b.text = std::move(text.value());
    return b;
}

// After a failed save: the older backup is put back, a new one goes. What to say when that fails, else empty.
std::string putBack(const OlderBackup& b) {
    if (fingerprint(b.file) == (b.none ? std::string() : sha256Hex(*b.text))) return {};
    std::error_code ec;
    const bool back = b.none ? platform::tryWhileHeld({b.file}, [&] { return fs::remove(b.file, ec) || !ec; })
                             : inPlace(writeTextAtomic(pathToUtf8(b.file), *b.text, false));
    return back ? std::string() : "; the backup " + quoted(b.file) + " was changed and couldn't be put back";
}

// As saveProject. When it fails, the backup is as it was, too (MG-4759).
Status writeProject(const fs::path& project, const std::string& text) {
    const OlderBackup older = olderBackup(project);
    const auto st = writeTextAtomic(pathToUtf8(project), text);
    if (inPlace(st) || !older.known()) return st;
    return Status::fail(st.error().code, st.error().message + putBack(older));
}

Result<PairNews> keepSong(const SavedNote& n, const fs::path& project, const platform::SaveOptions& naming) {
    const auto name = [&](int i) {
        fs::path p = project.stem();
        p += ".stopped-save" + (i > 1 ? "-" + std::to_string(i) : std::string()) + ".mgproj";
        return project.parent_path() / p;
    };
    // Written under a name of its own first, and then given a name that nothing has: no file of the person is ever written over.
    fs::path written = unfinishedSaveFile(project);
    written += ".kept";
    std::error_code ec;
    int i = 1;
    Status st = okStatus();
    for (bool there = false;; ++i) {
        if (fs::exists(name(i), ec)) {
            if (fingerprint(name(i)) == n.projectNew) {  // kept already, by a command that couldn't remove the note
                st = okStatus();                         // an earlier name that was taken is no failure then
                break;
            }
            continue;
        }
        if (!there) {  // once; a name that was taken in that moment only leads to the next name
            st = writeTextAtomic(pathToUtf8(written), n.projectText, false);
            if (!inPlace(st)) break;
            there = true;
        }
        st = platform::placeNewFile(written, name(i), naming);
        if (!st.ok() && st.error().code == "io.no_exclusive_rename") st = platform::writeFileIfNew(name(i), n.projectText);
        if (!st.ok() && st.error().code == "io.exists") continue;
        break;
    }
    fs::remove(written, ec);
    if (!inPlace(st))
        return Result<PairNews>::fail(st.error().code, changedText(n, project) + ". The project of that save can't be kept as " + quoted(name(i)) + ": " +
                                                           st.error().message + "; nothing was changed");
    dropNote(project);
    std::string text = changedText(n, project) + ". The project of that save is kept as " + quoted(name(i));
    if (fingerprint(n.plan) == n.planNew) text += ". The plan as it is now and " + quoted(name(i)) + " belong together";
    return PairNews{"mgl.pair.kept", text};
}

// The caller holds the lock.
Result<PairNews> finish(const SavedNote& n, const fs::path& project, const platform::SaveOptions& naming) {
    const auto state = stateOf(n, project);
    if (!state.ok()) return Result<PairNews>(state.error());
    if (state.value() == State::Changed) return keepSong(n, project, naming);
    if (state.value() == State::NothingLeft) {
        dropNote(project);
        return PairNews{};
    }
    if (const auto st = writeProject(project, n.projectText); !st.ok())
        return Result<PairNews>::fail(st.error().code, "an earlier save of " + quoted(project) + " and its plan was stopped between the two files and can't be finished: " +
                                                           st.error().message + "; " + quoted(n.plan.lexically_normal()) + " is new and " + quoted(project) +
                                                           (inPlace(st) ? " is new, too, which the disk didn't confirm" : " is as before"));
    dropNote(project);
    return PairNews{"mgl.pair.finished", "an earlier save was stopped between the plan and the project; it is finished now, " + quoted(project) + " is new, too"};
}

Status lockFailure(const PairLock& lock, const fs::path& project) {
    return Status::fail("pair.busy", (lock.createFailed() ? "the lock for saving " + quoted(project) + " can't be made"
                                                          : "another program is working on " + quoted(project)) + "; nothing was written");
}

}  // namespace

fs::path unfinishedSaveFile(const fs::path& project) {
    fs::path name = ".";
    name += project.filename();
    name += ".unfinished-save";
    return project.parent_path() / name;
}

bool PairLock::take(const fs::path& project, std::chrono::milliseconds wait) {
    const std::string name = recordLockName(project);
    if (lock_ && name == name_) return true;
    lock_.reset();  // never two at once, so that two programs can't wait for each other
    name_ = name;
    lock_ = std::make_unique<platform::NamedProcessLock>(name);
    if (waitForLock(*lock_, wait)) return true;
    createFailed_ = lock_->createFailed();
    lock_.reset();
    return false;
}

Status checkPairNames(const fs::path& plan, const fs::path& project) {
    if (sameFile(plan, project))
        return Status::fail("pair.same_file", "the plan and the project can't be one file: " + quoted(plan) + "; nothing was written");
    for (const fs::path& own : {backupOf(project), unfinishedSaveFile(project)})
        if (sameFile(plan, own))
            return Status::fail("pair.same_file", "the plan can't be saved as " + quoted(plan) + ": saving the project uses that file; nothing was written");
    if (sameFile(project, backupOf(plan)))  // MG-5326
        return Status::fail("pair.same_file", "the project can't be saved as " + quoted(project) + ": saving the plan uses that file; nothing was written");
    return okStatus();
}

Status savePlanAndProject(const PlanProjectFiles& f, const PairOptions& options) {
    if (options.planCopied) *options.planCopied = false;
    if (const auto names = checkPairNames(f.plan, f.project); !names.ok()) return names;
    if (const auto st = checkProjectText(f.projectText); !st.ok()) return st;  // MG-4922: before anything is written
    const auto failed = [](const fs::path& file, const Error& e, const std::string& now) {
        return Status::fail(e.code, "cannot write " + quoted(file) + ": " + e.message + now);
    };
    PairLock own;
    PairLock& lock = options.lock ? *options.lock : own;
    if (!lock.take(f.project, options.lockWait)) return lockFailure(lock, f.project);

    const auto earlier = readNote(f.project);
    if (!earlier.ok()) return Status(earlier.error());
    if (earlier.value().note) {
        const auto done = finish(*earlier.value().note, f.project, options.keep);
        if (!done.ok()) return Status(done.error());
        if (options.say && !done.value().message.empty()) options.say(done.value());
    } else if (options.say && !earlier.value().news.message.empty()) {
        options.say(earlier.value().news);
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
    // MG-5326: the earlier plan is kept as the earlier project is. The same text again leaves an older copy alone: that may be the one written by hand.
    const bool copies = oldPlan && *oldPlan != f.planText;
    OlderBackup planBackup;
    if (copies) {
        if (const auto st = platform::checkReplaceable(backupOf(f.plan)); !st.ok()) return failed(backupOf(f.plan), st.error(), kAsBefore);
        planBackup = olderBackup(f.plan);
        if (!planBackup.known())
            return failed(f.plan, {"io.read", "the backup " + quoted(planBackup.file) + " can't be read, so it couldn't be put back"}, kAsBefore);
    }
    const auto backupBack = [&] { return copies ? putBack(planBackup) : std::string(); };

    const fs::path note = unfinishedSaveFile(f.project);
    if (const auto st = writeTextAtomic(pathToUtf8(note), noteText(f, oldPlan ? sha256Hex(*oldPlan) : "", *projectBefore), false); !st.ok()) {
        dropNote(f.project);
        return failed(f.project, st.error(), kAsBefore);
    }
    if (options.reached) options.reached(PairStep::Note);

    const auto plan = writeTextAtomic(pathToUtf8(f.plan), f.planText, copies);
    if (!inPlace(plan)) {
        const std::string kept = backupBack();
        dropNote(f.project);
        return failed(f.plan, plan.error(), kept + kAsBefore);
    }
    if (options.reached) options.reached(PairStep::Plan);

    // "Song" and "song" are one file on many disks, which shows only when there is one.
    bool same = false;
    for (const fs::path& other : {f.project, backupOf(f.project), note}) same = same || (fs::equivalent(f.plan, other, ec) && !ec);
    same = same || (fs::equivalent(f.project, backupOf(f.plan), ec) && !ec);
    const auto project = same ? Status::fail("pair.same_file", "the plan can't be the project, its backup or the note of this save, and the project can't be the plan's backup")
                              : writeProject(f.project, f.projectText);
    if (!inPlace(project)) {
        bool back = false;
        if (oldPlan) back = inPlace(writeTextAtomic(pathToUtf8(f.plan), *oldPlan, false));
        else back = fs::remove(f.plan, ec) || !ec;
        if (back) {
            const std::string kept = backupBack();
            dropNote(f.project);
            return failed(f.project, project.error(), kept + kAsBefore);
        }
        // The plan's backup stays: it is the only place of the earlier plan, and the next save replaces it.
        return failed(f.project, project.error(), "; " + quoted(f.plan) + " is new and couldn't be put back" +
                                                      (copies ? " (the earlier plan is in " + quoted(backupOf(f.plan)) + ")" : std::string()) + ", " + quoted(f.project) +
                                                      " is as before; the next 'mgl patch' or 'mgl fill' with these two files finishes the save");
    }
    if (options.planCopied) *options.planCopied = copies;
    if (options.reached) options.reached(PairStep::Project);
    // Not confirmed by the disk: the note stays, so that a power cut now can still be made good.
    if (!plan.ok()) return failed(f.plan, plan.error(), "; both files are new");
    if (!project.ok()) return failed(f.project, project.error(), "; both files are new");
    dropNote(f.project);
    return okStatus();
}

Result<PairNews> finishUnfinishedSave(const fs::path& plan, const fs::path& project, const PairOptions& options) {
    PairLock own;
    PairLock& lock = options.lock ? *options.lock : own;
    std::error_code ec;
    if (!options.lock && !fs::exists(unfinishedSaveFile(project), ec) && !ec) return PairNews{};  // the usual case, without a lock
    if (!lock.take(project, options.lockWait)) return Result<PairNews>(lockFailure(lock, project).error());
    const auto found = readNote(project);
    if (!found.ok()) return Result<PairNews>(found.error());
    if (!found.value().note) return found.value().news;
    if (!sameFile(found.value().note->plan, plan)) return PairNews{};
    return finish(*found.value().note, project, options.keep);
}

Result<UnfinishedSave> unfinishedSave(const fs::path& plan, const fs::path& project) {
    using R = Result<UnfinishedSave>;
    const auto found = readNote(project);
    if (!found.ok()) return R(found.error());
    UnfinishedSave u{std::nullopt, found.value().news};
    if (!found.value().note || !sameFile(found.value().note->plan, plan)) return u;
    const SavedNote& note = *found.value().note;
    const auto state = stateOf(note, project);
    if (!state.ok()) return R(state.error());
    if (state.value() == State::Changed)
        u.news = {"mgl.pair.changed", changedText(note, project) + ". The next 'mgl patch' or 'mgl fill' with these two files keeps the project of that save under another name"};
    if (state.value() != State::Between) return u;
    u.projectText = note.projectText;
    u.news = {"mgl.pair.unfinished", "a save of these two files isn't finished; this is about the finished state. If no program is saving them now, the next "
                                     "'mgl patch' or 'mgl fill' with them writes " + quoted(project)};
    return u;
}

}  // namespace mg
