// MG-990 native library checks; see include/midigenesis/qt/native_library.h.
#include "midigenesis/qt/native_library.h"

#include <QRegularExpression>

#if !defined(_WIN32)
#include <dlfcn.h>
#endif

namespace mg::qt::native {

namespace {
quint32 le32(const QByteArray& b, int at) {
    return quint32(quint8(b[at])) | quint32(quint8(b[at + 1])) << 8 | quint32(quint8(b[at + 2])) << 16 | quint32(quint8(b[at + 3])) << 24;
}
int le16(const QByteArray& b, int at) { return quint8(b[at]) | quint8(b[at + 1]) << 8; }
}  // namespace

bool hasLibraryFileName(const QString& fileName, LibraryFormat format) {
    if (format == LibraryFormat::WindowsX64) return fileName.size() > 4 && fileName.endsWith(QStringLiteral(".dll"), Qt::CaseInsensitive);
    static const QRegularExpression so(QStringLiteral(R"(^.+\.so(\.[0-9]+)*$)"));
    return so.match(fileName).hasMatch();
}

QString libraryImageProblem(const QByteArray& head, LibraryFormat format) {
    if (format == LibraryFormat::WindowsX64) {
        if (head.size() < 64 || head[0] != 'M' || head[1] != 'Z') return QStringLiteral("not a Windows library (no MZ header)");
        const quint32 off = le32(head, 60);
        if (off < 64 || off + 6 > quint32(head.size())) return QStringLiteral("not a Windows library (bad PE offset)");
        if (head.mid(int(off), 4) != QByteArray("PE\0\0", 4)) return QStringLiteral("not a Windows library (no PE signature)");
        if (le16(head, int(off) + 4) != 0x8664) return QStringLiteral("not an x64 library");
        return {};
    }
    if (head.size() < 64 || head.left(4) != QByteArray("\x7f" "ELF", 4)) return QStringLiteral("not a Linux x86-64 shared library (no ELF header)");
    if (quint8(head[4]) != 2) return QStringLiteral("not a Linux x86-64 shared library (not a 64-bit image)");
    if (quint8(head[5]) != 1) return QStringLiteral("not a Linux x86-64 shared library (not little-endian)");
    if (le16(head, 16) != 3) return QStringLiteral("not a Linux x86-64 shared library (not a shared object)");
    if (le16(head, 18) != 62) return QStringLiteral("not a Linux x86-64 shared library (not an x86-64 image)");
    return {};
}

#if !defined(_WIN32)
void* openLibrary(const QString& absolutePath, QString* error) {
    const QByteArray path = absolutePath.toLocal8Bit();
    dlerror();
    void* h = dlopen(path.constData(), RTLD_NOW | RTLD_LOCAL);
    if (!h && error) {
        const char* e = dlerror();
        *error = e ? QString::fromLocal8Bit(e) : QStringLiteral("unknown loader error");
    }
    return h;
}
void* librarySymbol(void* handle, const char* name) { return handle ? dlsym(handle, name) : nullptr; }
void closeLibrary(void* handle) {
    if (handle) dlclose(handle);
}
#endif

}  // namespace mg::qt::native
