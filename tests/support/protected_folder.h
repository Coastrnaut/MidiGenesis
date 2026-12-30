#pragma once
// MG-4909: a folder in which this user may not make files, for as long as the object lives. applied() is false where that
// cannot be produced (root on Linux and macOS): the test then skips that part and says so. Test folders only.
#include <QDir>
#include <QFile>
#include <QProcess>
#include <QString>

namespace mg_test {

class ProtectedFolder {
public:
    explicit ProtectedFolder(const QString& dir) : dir_(dir) {
        set(true);
        QFile probe(QDir(dir_).filePath(QStringLiteral("protected-folder-probe")));
        applied_ = !probe.open(QIODevice::WriteOnly);
        if (!applied_) {
            probe.close();
            probe.remove();
        }
    }
    ~ProtectedFolder() { set(false); }
    ProtectedFolder(const ProtectedFolder&) = delete;
    ProtectedFolder& operator=(const ProtectedFolder&) = delete;
    bool applied() const { return applied_; }

private:
    void set(bool on) {
#if defined(_WIN32)
        // Everyone (S-1-1-0) may not add files; the folder's other rights stay as they are.
        const QString native = QDir::toNativeSeparators(dir_);
        QProcess::execute(QStringLiteral("icacls"), on ? QStringList{native, QStringLiteral("/deny"), QStringLiteral("*S-1-1-0:(WD)"), QStringLiteral("/Q")}
                                                       : QStringList{native, QStringLiteral("/remove:d"), QStringLiteral("*S-1-1-0"), QStringLiteral("/Q")});
#else
        const auto readable = QFileDevice::ReadOwner | QFileDevice::ExeOwner;
        QFile::setPermissions(dir_, on ? readable : (readable | QFileDevice::WriteOwner));
#endif
    }
    QString dir_;
    bool applied_ = false;
};

}  // namespace mg_test
