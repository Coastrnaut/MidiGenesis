// MG-096 OS-isolated execution: AppContainer (zero capabilities) + Job Object limits. Windows only.
#include "midigenesis/qt/sandbox.h"

#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QThread>
#include <atomic>

#ifdef _WIN32
#include <windows.h>
#include <sddl.h>
#include <userenv.h>
#pragma comment(lib, "userenv.lib")
#pragma comment(lib, "advapi32.lib")
#endif

namespace mg::qt {

#ifdef _WIN32
namespace {
const wchar_t* kContainer = L"MidiGenesis.Sandbox.v1";

struct SidHolder {
    PSID sid = nullptr;
    ~SidHolder() { if (sid) FreeSid(sid); }
};

bool containerSid(SidHolder& out, QString* why) {
    HRESULT hr = CreateAppContainerProfile(kContainer, L"MidiGenesis sandbox", L"Isolated experimental generators (no network, no user files)", nullptr, 0, &out.sid);
    if (hr == HRESULT_FROM_WIN32(ERROR_ALREADY_EXISTS)) hr = DeriveAppContainerSidFromAppContainerName(kContainer, &out.sid);
    if (FAILED(hr) || !out.sid) {
        if (why) *why = QString("AppContainer unavailable (HRESULT 0x%1)").arg(static_cast<unsigned>(hr), 8, 16, QChar('0'));
        return false;
    }
    return true;
}

QString containerFolder(PSID sid, QString* why) {
    LPWSTR sidStr = nullptr;
    if (!ConvertSidToStringSidW(sid, &sidStr)) { if (why) *why = "cannot stringify container SID"; return {}; }
    PWSTR path = nullptr;
    HRESULT hr = GetAppContainerFolderPath(sidStr, &path);
    LocalFree(sidStr);
    if (FAILED(hr) || !path) { if (why) *why = "cannot resolve AppContainer folder"; return {}; }
    QString p = QString::fromWCharArray(path);
    CoTaskMemFree(path);
    return p;
}

struct Handle {
    HANDLE h = nullptr;
    ~Handle() { if (h && h != INVALID_HANDLE_VALUE) CloseHandle(h); }
};
std::atomic<int> gRunCounter{0};
}  // namespace

bool sandboxAvailable(QString* why) {
    SidHolder sid;
    if (!containerSid(sid, why)) return false;
    return !containerFolder(sid.sid, why).isEmpty();
}

Result<SandboxResult> runSandboxed(const QString& exe, const QStringList& args, const QByteArray& stdinData, const SandboxLimits& limits) {
    using R = Result<SandboxResult>;
    if (!QFileInfo::exists(exe)) return R::fail("sandbox.missing", "executable not found");
    QString why;
    SidHolder sid;
    if (!containerSid(sid, &why)) return R::fail("sandbox.unavailable", "isolation unavailable, refusing to run: " + why.toStdString());
    QString folder = containerFolder(sid.sid, &why);
    if (folder.isEmpty()) return R::fail("sandbox.unavailable", "isolation unavailable, refusing to run: " + why.toStdString());
    // Stage the binary inside the container folder (the only path the container may read).
    QDir dir(folder);
    dir.mkpath("run");
    QString staged = dir.filePath(QString("run/w%1_%2.exe").arg(GetCurrentProcessId()).arg(gRunCounter++));
    QFile::remove(staged);
    if (!QFile::copy(exe, staged)) return R::fail("sandbox.stage", "cannot stage executable into the AppContainer folder");

    SECURITY_ATTRIBUTES sa{sizeof sa, nullptr, TRUE};
    Handle outRead, outWrite, inRead, inWrite;
    if (!CreatePipe(&outRead.h, &outWrite.h, &sa, 0) || !CreatePipe(&inRead.h, &inWrite.h, &sa, 0)) { QFile::remove(staged); return R::fail("sandbox.pipe", "cannot create pipes"); }
    SetHandleInformation(outRead.h, HANDLE_FLAG_INHERIT, 0);
    SetHandleInformation(inWrite.h, HANDLE_FLAG_INHERIT, 0);

    SECURITY_CAPABILITIES caps{};
    caps.AppContainerSid = sid.sid;  // no capabilities: no internetClient, no loopback, no libraries
    SIZE_T attrSize = 0;
    InitializeProcThreadAttributeList(nullptr, 2, 0, &attrSize);
    std::vector<unsigned char> attrBuf(attrSize);
    auto* attrs = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(attrBuf.data());
    if (!InitializeProcThreadAttributeList(attrs, 2, 0, &attrSize)) { QFile::remove(staged); return R::fail("sandbox.attrs", "cannot init attribute list"); }
    HANDLE inherit[2] = {outWrite.h, inRead.h};
    UpdateProcThreadAttribute(attrs, 0, PROC_THREAD_ATTRIBUTE_SECURITY_CAPABILITIES, &caps, sizeof caps, nullptr, nullptr);
    UpdateProcThreadAttribute(attrs, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, inherit, sizeof inherit, nullptr, nullptr);

    STARTUPINFOEXW si{};
    si.StartupInfo.cb = sizeof si;
    si.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
    si.StartupInfo.hStdOutput = outWrite.h;
    si.StartupInfo.hStdError = outWrite.h;
    si.StartupInfo.hStdInput = inRead.h;
    si.lpAttributeList = attrs;

    QString cmd = "\"" + QDir::toNativeSeparators(staged) + "\"";
    for (const auto& a : args) cmd += " \"" + QString(a).replace("\"", "\\\"") + "\"";
    std::wstring wcmd = cmd.toStdWString();
    std::wstring wexe = QDir::toNativeSeparators(staged).toStdWString();

    Handle job;
    job.h = CreateJobObjectW(nullptr, nullptr);
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION lim{};
    lim.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_PROCESS_MEMORY | JOB_OBJECT_LIMIT_PROCESS_TIME | JOB_OBJECT_LIMIT_ACTIVE_PROCESS |
                                           JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE | JOB_OBJECT_LIMIT_DIE_ON_UNHANDLED_EXCEPTION;
    lim.BasicLimitInformation.ActiveProcessLimit = 1;
    lim.BasicLimitInformation.PerProcessUserTimeLimit.QuadPart = static_cast<LONGLONG>(limits.cpuTimeMs) * 10000;
    lim.ProcessMemoryLimit = static_cast<SIZE_T>(limits.memoryBytes);
    JOBOBJECT_BASIC_UI_RESTRICTIONS ui{JOB_OBJECT_UILIMIT_DESKTOP | JOB_OBJECT_UILIMIT_DISPLAYSETTINGS | JOB_OBJECT_UILIMIT_EXITWINDOWS |
                                       JOB_OBJECT_UILIMIT_GLOBALATOMS | JOB_OBJECT_UILIMIT_HANDLES | JOB_OBJECT_UILIMIT_READCLIPBOARD |
                                       JOB_OBJECT_UILIMIT_SYSTEMPARAMETERS | JOB_OBJECT_UILIMIT_WRITECLIPBOARD};
    if (!job.h || !SetInformationJobObject(job.h, JobObjectExtendedLimitInformation, &lim, sizeof lim) ||
        !SetInformationJobObject(job.h, JobObjectBasicUIRestrictions, &ui, sizeof ui)) {
        DeleteProcThreadAttributeList(attrs);
        QFile::remove(staged);
        return R::fail("sandbox.job", "cannot configure job limits; refusing to run");
    }
    PROCESS_INFORMATION pi{};
    BOOL created = CreateProcessW(wexe.c_str(), wcmd.data(), nullptr, nullptr, TRUE, EXTENDED_STARTUPINFO_PRESENT | CREATE_SUSPENDED | CREATE_NO_WINDOW,
                                  nullptr, QDir::toNativeSeparators(dir.filePath("run")).toStdWString().c_str(), &si.StartupInfo, &pi);
    DeleteProcThreadAttributeList(attrs);
    if (!created) { QFile::remove(staged); return R::fail("sandbox.create", "cannot create isolated process (error " + std::to_string(GetLastError()) + ")"); }
    Handle proc, thread;
    proc.h = pi.hProcess;
    thread.h = pi.hThread;
    if (!AssignProcessToJobObject(job.h, proc.h)) {
        TerminateProcess(proc.h, 1);
        QFile::remove(staged);
        return R::fail("sandbox.job", "cannot assign process to job; refused");
    }
    ResumeThread(thread.h);
    CloseHandle(outWrite.h); outWrite.h = nullptr;
    CloseHandle(inRead.h); inRead.h = nullptr;
    if (!stdinData.isEmpty()) { DWORD w = 0; WriteFile(inWrite.h, stdinData.constData(), static_cast<DWORD>(stdinData.size()), &w, nullptr); }
    CloseHandle(inWrite.h); inWrite.h = nullptr;

    SandboxResult res;
    QElapsedTimer timer;
    timer.start();
    auto drain = [&] {
        DWORD avail = 0;
        while (PeekNamedPipe(outRead.h, nullptr, 0, nullptr, &avail, nullptr) && avail > 0) {
            char buf[4096];
            DWORD got = 0;
            if (!ReadFile(outRead.h, buf, std::min<DWORD>(avail, sizeof buf), &got, nullptr) || got == 0) break;
            res.output.append(buf, static_cast<int>(got));
        }
    };
    while (true) {
        DWORD w = WaitForSingleObject(proc.h, 20);
        drain();
        if (res.output.size() > limits.maxOutputBytes) { TerminateJobObject(job.h, 1); res.killed = true; res.reason = "output-limit"; break; }
        if (w == WAIT_OBJECT_0) break;
        if (timer.elapsed() > limits.wallTimeMs) { TerminateJobObject(job.h, 1); res.killed = true; res.reason = "wall-time"; WaitForSingleObject(proc.h, 2000); break; }
    }
    drain();
    DWORD code = 0;
    GetExitCodeProcess(proc.h, &code);
    res.exitCode = static_cast<int>(code);
    // Job CPU-time limit terminates the process with STATUS_QUOTA_EXCEEDED (0xC0000044); some builds report 1816.
    if (!res.killed && (code == 0xC0000044u || code == ERROR_NOT_ENOUGH_QUOTA)) { res.killed = true; res.reason = "cpu-time"; }
    proc.h = nullptr;  // close before deleting the staged binary
    CloseHandle(pi.hProcess);
    QFile::remove(staged);
    return res;
}

#else

bool sandboxAvailable(QString* why) {
    if (why) *why = "OS sandbox implemented for Windows only";
    return false;
}
Result<SandboxResult> runSandboxed(const QString&, const QStringList&, const QByteArray&, const SandboxLimits&) {
    return Result<SandboxResult>::fail("sandbox.unavailable", "isolation unavailable on this platform; refusing to run");
}

#endif

}  // namespace mg::qt
