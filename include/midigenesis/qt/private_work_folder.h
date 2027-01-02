#pragma once
// MG-4816: the working folder of one Claude Code start. Claude Code adds instructions of its own that can name its working
// folder, so the folder's path must not hold the user's name, as the system temporary folder's usually does.
// - Windows: a new folder below ProgramData, closed to every other user (its access list names the current user only and
//   inherits nothing). Linux: a new folder with mode 0700 below /run/user/<number>, which belongs to this user alone; macOS:
//   below the user's own temporary folder in /var/folders. Without such a place: below /tmp.
// - Claude Code can take instructions (CLAUDE.md, CLAUDE.local.md) and settings (.claude) from the folders above its own, and
//   others may write to ProgramData and /tmp. Every start tells it not to; when one of them lies there, no folder is given.
// - The name is random and the folder is always new; it is removed with this object. Empty ones older than a day that a crash
//   left behind are removed at the next start.
// - When no such folder can be made, valid() is false and problem() says why. The caller starts nothing: there is no silent
//   return to the temporary folder.
#include <QString>

namespace mg::qt {

class PrivateWorkFolder {
public:
    // `parent` empty = the place above. For a named parent (tests) the user name is not looked at, and instructions only in
    // that folder itself: a test's folder lies below the person's own, which may hold some.
    explicit PrivateWorkFolder(const QString& parent = {});
    ~PrivateWorkFolder();
    PrivateWorkFolder(const PrivateWorkFolder&) = delete;
    PrivateWorkFolder& operator=(const PrivateWorkFolder&) = delete;

    bool valid() const { return !path_.isEmpty(); }
    const QString& path() const { return path_; }
    const QString& problem() const { return problem_; }

    // The place above. Empty when Windows does not name it.
    static QString defaultParent();
    // Tests only: a place that stands for the common one of the system, so that a start without a named place can be checked in
    // a folder of the test. Its path may hold the user name. Empty: the real place.
    static void setCommonPlaceForTest(const QString& place);

private:
    QString path_, problem_;
};

// True when a part of `path` is the user name, or `path` lies in the user's own folder (both as given; case is ignored). The
// words of the system's own places (/tmp, /run/user/<number>, /var/folders/...) do not count as the user name.
bool pathNamesUser(const QString& path, const QString& userName, const QString& home);

// The first file or folder in `folder` (and, with `above`, in every folder above it, the nearest first) from which Claude
// Code would take instructions or settings: CLAUDE.md, CLAUDE.local.md, AGENTS.md or .claude. Empty when there is none.
QString claudeInstructionsIn(const QString& folder, bool above);

}  // namespace mg::qt
