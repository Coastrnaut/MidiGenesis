#pragma once
// MG-990 native library checks shared by the optional FluidSynth (MG-294) and libprojectM (MG-296) loaders. A file is
// handed to the system loader only after its name and image header say it is a library for this platform, so a wrong
// file is a typed error and never a crash or a system dialog. The checks are portable (tested on every platform with
// hand-built headers); loading itself stays in the loaders (Windows: LoadLibraryExW; POSIX: openLibrary below).
// Nothing is searched for or downloaded: only the absolute path the person configured is used.
#include <QByteArray>
#include <QString>

namespace mg::qt::native {

enum class LibraryFormat {
    WindowsX64,  // PE image ("MZ", "PE\0\0", machine 0x8664) named *.dll
    LinuxX64,    // ELF64 little-endian shared object (e_type 3) for x86-64 (e_machine 62) named *.so or *.so.<n>[.<n>...]
    MacOSArm64,  // Mach-O 64-bit dynamic library (MH_DYLIB) for arm64, or a universal file with an arm64 slice, named
                 // *.dylib (docs/lab/macos.md MAC-RUN-004)
};

#if defined(_WIN32)
inline constexpr LibraryFormat kHostLibraryFormat = LibraryFormat::WindowsX64;
#elif defined(__APPLE__)
inline constexpr LibraryFormat kHostLibraryFormat = LibraryFormat::MacOSArm64;
#else
inline constexpr LibraryFormat kHostLibraryFormat = LibraryFormat::LinuxX64;
#endif

// True when the file name (no directory) has the library name of the format; case-insensitive for .dll and .dylib.
bool hasLibraryFileName(const QString& fileName, LibraryFormat format);

// Empty when `head` (the first bytes of the file; 4096 are enough) is a library image of the format, otherwise a short
// reason such as "not a Linux x86-64 shared library (no ELF header)".
QString libraryImageProblem(const QByteArray& head, LibraryFormat format);

#if !defined(_WIN32)
// dlopen(path, RTLD_NOW | RTLD_LOCAL): every dependency resolved at load time, so a missing one is reported here.
// nullptr on failure with the loader's text in *error.
void* openLibrary(const QString& absolutePath, QString* error);
void* librarySymbol(void* handle, const char* name);
void closeLibrary(void* handle);
#endif

}  // namespace mg::qt::native
