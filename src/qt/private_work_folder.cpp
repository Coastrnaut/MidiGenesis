// MG-4816: see include/midigenesis/qt/private_work_folder.h.
#include "midigenesis/qt/private_work_folder.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRandomGenerator>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <sddl.h>
#include <shlobj.h>
#include <vector>
#else
#include <cstdlib>
#include <limits.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace mg::qt {

namespace {

const QString kPrefix = QStringLiteral("mg-claude-cli-");

QString& placeOfTest() {
    static QString place;
    return place;
}

#ifdef _WIN32
// The access list of the new folder: the current user owns it and is the only one with access; nothing is inherited from
// the parent, and everything made inside inherits it. Empty on a failure.
QString onlyThisUserSddl() {
    HANDLE token = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token)) return {};
    DWORD need = 0;
    GetTokenInformation(token, TokenUser, nullptr, 0, &need);
    std::vector<BYTE> buffer(need);
    QString out;
    LPWSTR sid = nullptr;
    if (need > 0 && GetTokenInformation(token, TokenUser, buffer.data(), need, &need) &&
        ConvertSidToStringSidW(reinterpret_cast<TOKEN_USER*>(buffer.data())->User.Sid, &sid)) {
        const QString s = QString::fromWCharArray(sid);
        out = QStringLiteral("O:%1D:P(A;OICI;FA;;;%1)").arg(s);
        LocalFree(sid);
    }
    CloseHandle(token);
    return out;
}

// A volume without access lists would leave the folder open to everybody.
bool keepsAccessLists(const QString& folder) {
    wchar_t volume[MAX_PATH] = {};
    DWORD flags = 0;
    const std::wstring f = QDir::toNativeSeparators(folder).toStdWString();
    return GetVolumePathNameW(f.c_str(), volume, MAX_PATH) &&
           GetVolumeInformationW(volume, nullptr, 0, nullptr, nullptr, &flags, nullptr, 0) && (flags & FILE_PERSISTENT_ACLS) != 0;
}

QString makeFolder(const QString& parent, QString& problem) {
    if (!keepsAccessLists(parent)) {
        problem = QStringLiteral("its disk keeps no access rights");
        return {};
    }
    const QString sddl = onlyThisUserSddl();
    PSECURITY_DESCRIPTOR sd = nullptr;
    if (sddl.isEmpty() || !ConvertStringSecurityDescriptorToSecurityDescriptorW(sddl.toStdWString().c_str(), SDDL_REVISION_1, &sd, nullptr)) {
        problem = QStringLiteral("its access rights could not be prepared");
        return {};
    }
    SECURITY_ATTRIBUTES sa{sizeof(SECURITY_ATTRIBUTES), sd, FALSE};
    QString made;
    DWORD error = 0;
    for (int i = 0; i < 16 && made.isEmpty(); ++i) {
        const QString path = QDir(parent).filePath(kPrefix + QStringLiteral("%1").arg(QRandomGenerator::securelySeeded().generate64(), 16, 16, QLatin1Char('0')));
        if (CreateDirectoryW(QDir::toNativeSeparators(path).toStdWString().c_str(), &sa)) {
            made = path;
        } else if ((error = GetLastError()) != ERROR_ALREADY_EXISTS) {
            break;
        }
    }
    LocalFree(sd);
    if (made.isEmpty()) problem = QStringLiteral("it could not be created (Windows error %1)").arg(error);
    return made;
}
#else
QString makeFolder(const QString& parent, QString& problem) {
    struct stat st {};
    const QByteArray p = QFile::encodeName(parent);
    // Where others may write, only the sticky bit keeps them from renaming this user's folder.
    if (::stat(p.constData(), &st) != 0 || !S_ISDIR(st.st_mode) || ((st.st_mode & S_IWOTH) && !(st.st_mode & S_ISVTX))) {
        problem = QStringLiteral("the folder above it is missing or open to changes by other users");
        return {};
    }
    QByteArray name = QFile::encodeName(QDir(parent).filePath(kPrefix + QStringLiteral("XXXXXX")));
    if (!::mkdtemp(name.data())) {
        problem = QStringLiteral("it could not be created");
        return {};
    }
    if (::lstat(name.constData(), &st) != 0 || !S_ISDIR(st.st_mode) || st.st_uid != ::geteuid() || (st.st_mode & 077) != 0) {
        ::rmdir(name.constData());
        problem = QStringLiteral("its access rights are not limited to this user");
        return {};
    }
    return QFile::decodeName(name);
}
#endif

// The first of the user's own places that exists, belongs to this user and is closed to everybody else; otherwise /tmp.
#ifndef _WIN32
QString posixParent() {
    QString own;
#ifdef __APPLE__
    char dir[PATH_MAX] = {};
    const size_t n = ::confstr(_CS_DARWIN_USER_TEMP_DIR, dir, sizeof dir);
    if (n > 0 && n <= sizeof dir) own = QDir::cleanPath(QFile::decodeName(dir));
#else
    own = QStringLiteral("/run/user/%1").arg(::geteuid());
#endif
    struct stat st {};
    if (!own.isEmpty() && ::stat(QFile::encodeName(own).constData(), &st) == 0 && S_ISDIR(st.st_mode) && st.st_uid == ::geteuid() &&
        (st.st_mode & 077) == 0 && ::access(QFile::encodeName(own).constData(), W_OK | X_OK) == 0)
        return own;
    return QStringLiteral("/tmp");
}
#endif

// Folders that a crash left behind. Only empty ones go (rmdir), and the system refuses those of other users.
void sweep(const QString& parent) {
    const QDateTime old = QDateTime::currentDateTimeUtc().addDays(-1);
    const auto left = QDir(parent).entryInfoList({kPrefix + QLatin1Char('*')}, QDir::Dirs | QDir::NoDotAndDotDot | QDir::NoSymLinks);
    for (const QFileInfo& f : left)
        if (f.lastModified().toUTC() < old) (void)QDir(parent).rmdir(f.fileName());
}

QString currentUser() {
#ifdef _WIN32
    wchar_t name[257] = {};
    DWORD n = 257;
    if (GetUserNameW(name, &n)) return QString::fromWCharArray(name);
    return qEnvironmentVariable("USERNAME");
#else
    const QString u = qEnvironmentVariable("USER");
    return u.isEmpty() ? qEnvironmentVariable("LOGNAME") : u;
#endif
}

}  // namespace

QString claudeInstructionsIn(const QString& folder, bool above) {
    const QString real = QFileInfo(folder).canonicalFilePath();
    QDir dir(real.isEmpty() ? QDir(folder).absolutePath() : real);
    do {
        for (const char* name : {"CLAUDE.md", "CLAUDE.local.md", "AGENTS.md", ".claude"}) {
            const QFileInfo f(dir.filePath(QString::fromLatin1(name)));
            if (f.exists() || f.isSymLink()) return f.filePath();
        }
    } while (above && dir.cdUp());
    return {};
}

// The fixed places of Linux and macOS. Their words are the system's: a user called "user", "run" or "tmp" is not named by them.
static bool ownPlaceOfTheSystem(const QString& p) {
    if (p == QLatin1String("/tmp") || p.startsWith(QLatin1String("/var/folders/"))) return true;
    const QString run = QStringLiteral("/run/user/");
    bool number = false;
    if (p.startsWith(run)) (void)p.mid(run.size()).toUInt(&number);
    return number;
}

bool pathNamesUser(const QString& path, const QString& userName, const QString& home) {
    const QString p = QDir::cleanPath(QDir::fromNativeSeparators(path));
    const QString h = QDir::cleanPath(QDir::fromNativeSeparators(home));
    if (h.size() > 1 && (p.compare(h, Qt::CaseInsensitive) == 0 || p.startsWith(h + QLatin1Char('/'), Qt::CaseInsensitive))) return true;
    if (userName.isEmpty() || ownPlaceOfTheSystem(p)) return false;
    for (const QString& part : p.split(QLatin1Char('/'), Qt::SkipEmptyParts))
        if (part.compare(userName, Qt::CaseInsensitive) == 0) return true;
    return false;
}

void PrivateWorkFolder::setCommonPlaceForTest(const QString& place) { placeOfTest() = place; }

QString PrivateWorkFolder::defaultParent() {
    if (!placeOfTest().isEmpty()) return placeOfTest();
#ifdef _WIN32
    PWSTR dir = nullptr;
    QString out;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_ProgramData, 0, nullptr, &dir))) out = QDir::fromNativeSeparators(QString::fromWCharArray(dir));
    CoTaskMemFree(dir);
    return out;
#else
    return posixParent();
#endif
}

PrivateWorkFolder::PrivateWorkFolder(const QString& parent) {
    const QString root = parent.isEmpty() ? defaultParent() : parent;
    if (root.isEmpty()) {
        problem_ = QStringLiteral("Windows names no common program data folder");
        return;
    }
    if (parent.isEmpty()) {
        if (placeOfTest().isEmpty() && pathNamesUser(root, currentUser(), QDir::homePath())) {
            problem_ = QStringLiteral("the common folder's path holds the user name");
            return;
        }
        sweep(root);
    } else {
        QDir().mkpath(root);
    }
    path_ = makeFolder(root, problem_);
    if (path_.isEmpty()) return;
    // Looked for last, so that as little time as possible is left for somebody to add one.
    const QString found = claudeInstructionsIn(root, parent.isEmpty());
    if (found.isEmpty()) return;
    QDir().rmdir(path_);
    path_.clear();
    problem_ = QStringLiteral("%1 could give Claude Code instructions or settings that are not yours; remove or rename it, or ask the "
                              "administrator of this computer if you can't")
                   .arg(QDir::toNativeSeparators(found));
}

PrivateWorkFolder::~PrivateWorkFolder() {
    if (!path_.isEmpty()) QDir(path_).removeRecursively();
}

}  // namespace mg::qt
