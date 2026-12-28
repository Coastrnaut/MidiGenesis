#pragma once
// MG-5236: the two locks of the Claude Code usage readings. QLockFile makes its file first and writes the owner into it right after;
// a program that is ended between the two leaves a file without an owner, and with a stale time of 0 Qt never takes that for abandoned.
// Windows: such a file is taken once it is 10 s old. A living holder keeps the file open, so Windows refuses the removal, whatever the
// file's age. Linux and macOS: it is never taken, because a slow program isn't safe between making the file and locking it.
// A lock with a readable owner is abandoned only when that program is gone. The file's name and form are QLockFile's.
#include <QDateTime>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QLockFile>
#include <QString>
#include <QTimeZone>

#include <algorithm>

namespace mg::qt {

class UsageLock {
public:
    static constexpr int kOwnerlessMs = 10 * 1000;    // a file without an owner is abandoned after this
    static constexpr int kAheadWatchMs = 5 * 1000;    // the same for a file with a time ahead of the clock: its age says nothing

    explicit UsageLock(const QString& path) : path_(path), lock_(path) { lock_.setStaleLockTime(0); }

    bool tryLock(int waitMs) {
        QElapsedTimer waited;
        waited.start();
        for (;;) {
            lock_.setStaleLockTime(staleTime());
            if (lock_.tryLock(static_cast<int>(std::clamp<qint64>(waitMs - waited.elapsed(), 0, 250)))) return true;
            if (lock_.error() != QLockFile::LockFailedError || waited.elapsed() >= waitMs) return false;
        }
    }
    void unlock() { lock_.unlock(); }

private:
    // For the next try only: 0, or the age from which Qt may take a file without an owner (Qt compares the age without its sign).
    int staleTime() {
#ifdef _WIN32
        qint64 pid = 0;
        QString host, program;
        const QFileInfo file(path_);
        if (!file.exists() || lock_.getLockInfo(&pid, &host, &program)) {
            ahead_.invalidate();
            return 0;
        }
        if (file.lastModified(QTimeZone::UTC) <= QDateTime::currentDateTimeUtc()) {
            ahead_.invalidate();
            return kOwnerlessMs;
        }
        if (!ahead_.isValid()) ahead_.start();
        return ahead_.elapsed() >= kAheadWatchMs ? 1 : 0;
#else
        return 0;
#endif
    }

    QString path_;
    QLockFile lock_;
    QElapsedTimer ahead_;  // since when this object has seen the file with a time ahead of the clock
};

}  // namespace mg::qt
