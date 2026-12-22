// MG-120 extension SDK: manifest discovery, explicit enable, isolated execution through the worker protocol.
#include "midigenesis/qt/extensions.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>

namespace mg::qt {

std::vector<ExtensionManifest> discoverExtensions(const QString& dir) {
    std::vector<ExtensionManifest> out;
    QDir root(dir);
    for (const auto& sub : root.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name)) {
        ExtensionManifest m;
        m.directory = QDir::cleanPath(root.filePath(sub));
        QFile f(m.directory + "/extension.json");
        if (!f.exists()) continue;
        if (f.size() > 64 * 1024 || !f.open(QIODevice::ReadOnly)) { m.problem = "manifest unreadable or too large"; out.push_back(m); continue; }
        QJsonParseError pe;
        auto doc = QJsonDocument::fromJson(f.readAll(), &pe);
        if (pe.error != QJsonParseError::NoError || !doc.isObject()) { m.problem = "manifest is not valid JSON"; out.push_back(m); continue; }
        auto o = doc.object();
        m.id = o["id"].toString();
        m.name = o["name"].toString();
        m.version = o["version"].toString();
        m.license = o["license"].toString();
        m.executable = o["executable"].toString();
        m.apiVersion = o["apiVersion"].toInt();
        for (const auto& c : o["capabilities"].toArray()) m.capabilities << c.toString();
        static const QRegularExpression idRe("^[a-z0-9_]{1,64}$");
        QString exe = QDir::cleanPath(m.directory + "/" + m.executable);
        if (o["schema"].toString() != "midigenesis.extension") m.problem = "wrong manifest schema";
        else if (!idRe.match(m.id).hasMatch()) m.problem = "invalid extension id";
        else if (m.apiVersion != kExtensionApiVersion) m.problem = QString("API version %1 does not match host API %2; refused").arg(m.apiVersion).arg(kExtensionApiVersion);
        else if (m.license.trimmed().isEmpty()) m.problem = "license missing";
        else if (m.capabilities.isEmpty() || !std::all_of(m.capabilities.begin(), m.capabilities.end(), [](const QString& c) { return c == "generator"; })) m.problem = "unsupported capabilities";
        else if (m.executable.isEmpty() || m.executable.contains("..") || QFileInfo(m.executable).isAbsolute() || !exe.startsWith(m.directory + "/")) m.problem = "executable must live inside the extension folder";
        else m.valid = true;
        m.executable = exe;
        out.push_back(m);
    }
    return out;
}

Status ExtensionHost::enable(const ExtensionManifest& m) {
    auto st = [&]() -> Status {
        if (!m.valid) return Status::fail("extension.invalid", "extension refused: " + m.problem.toStdString());
        if (!QFileInfo::exists(m.executable)) return Status::fail("extension.missing", "extension executable not found");
        auto host = std::make_unique<WorkerHost>();
        WorkerLimits limits;
        limits.noNetwork = true;  // MG-2022
        auto info = host->start(m.executable, {}, limits);
        if (!info) return info.error();
        if (!info.value().capabilities.contains("generator")) return Status::fail("extension.capability", "extension does not provide a generator");
        isolated_[m.id] = info.value().networkIsolated;
        hosts_[m.id] = std::move(host);
        return okStatus();
    }();
    if (st) startProblems_.erase(m.id);
    else if (m.valid) startProblems_[m.id] = QString::fromStdString(st.error().message);  // MG-1741: kept for the window
    return st;
}

bool ExtensionHost::workerStopped(const QString& id) const {
    auto it = hosts_.find(id);
    return it != hosts_.end() && !it->second->running();
}

QString ExtensionHost::startProblem(const QString& id) const {
    auto it = startProblems_.find(id);
    return it == startProblems_.end() ? QString() : it->second;
}

void ExtensionHost::endWorker(const QString& id) {
    auto it = hosts_.find(id);
    if (it != hosts_.end()) it->second->stop();
}

void ExtensionHost::disable(const QString& id) {
    auto it = hosts_.find(id);
    if (it != hosts_.end()) { it->second->stop(); hosts_.erase(it); }
    isolated_.erase(id);
    startProblems_.erase(id);
}

bool ExtensionHost::networkIsolated(const QString& id) const {
    auto it = isolated_.find(id);
    return enabled(id) && it != isolated_.end() && it->second;
}

bool ExtensionHost::enabled(const QString& id) const { auto it = hosts_.find(id); return it != hosts_.end() && it->second->running(); }

Result<std::vector<Note>> ExtensionHost::generate(const QString& id, Tick startTick, Tick endTick, int low, int high) {
    auto it = hosts_.find(id);
    if (it == hosts_.end()) return Result<std::vector<Note>>::fail("extension.not_enabled", "extension is not enabled");
    if (!it->second->running())  // MG-1741: nothing is sent to a stopped worker and nothing restarts it
        return Result<std::vector<Note>>::fail("extension.worker_unavailable", "extension '" + id.toStdString() +
                                               "' is unavailable: its worker process stopped; enable it again in Tools > Extensions");
    auto r = it->second->request("generate", {{"start", static_cast<qint64>(startTick)}, {"end", static_cast<qint64>(endTick)}, {"low", low}, {"high", high}});
    if (!r) return r.error();
    std::vector<Note> out;
    for (const auto& v : r.value()["notes"].toArray()) {
        auto o = v.toObject();
        Tick s = o["start"].toInteger(), d = o["duration"].toInteger();
        int p = o["pitch"].toInt(-1), vel = o["velocity"].toInt(0);
        if (s < startTick || s >= endTick || d <= 0 || p < low || p > high || vel < 1 || vel > 127) continue;  // validated
        out.push_back({0, s, std::min(d, endTick - s), p, vel});
    }
    return out;
}

}  // namespace mg::qt
