// MG-588 automatic provider parameters, service layer: settings persistence and application to the provider settings.
#include "midigenesis/qt/provider_parameters.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QSettings>
#include <QStandardPaths>
#include <algorithm>
#include <map>
#include <mutex>
#include <vector>

#include "midigenesis/qt/providersettings.h"
#include "midigenesis/qt/usersettings.h"

namespace mg::qt {

using mg::ai::ModelMetadata;
using mg::ai::ParameterOverrides;
using mg::ai::ProviderKind;

QString parameterKindKey(ProviderKind k) { return k == ProviderKind::Claude ? QStringLiteral("claude") : QStringLiteral("local"); }

namespace {

QString key(ProviderKind k, const char* leaf) { return "providers/parameters/" + parameterKindKey(k) + "/" + leaf; }

std::optional<Json> readJson(QSettings& s, const QString& k) {
    const QString text = s.value(k).toString();
    if (text.isEmpty()) return std::nullopt;
    auto j = Json::parse(text.toStdString());
    if (!j.ok()) return std::nullopt;
    return j.value();
}

// Each set override alone; the ones that fail for this model are dropped (with a notice naming the reason).
ParameterOverrides dropInvalid(const ModelMetadata& m, ParameterOverrides o, QStringList& notices) {
    auto tryOne = [&](auto member, const char* label) {
        if (!(o.*member)) return;
        ParameterOverrides single;
        single.*member = o.*member;
        auto r = mg::ai::deriveParameters(m, single);
        if (!r.ok()) {
            notices << QString("Your %1 setting does not fit %2 and was reset to automatic: %3")
                           .arg(label, QString::fromStdString(m.modelId), QString::fromStdString(r.error().message));
            (o.*member).reset();
        }
    };
    tryOne(&ParameterOverrides::contextTokens, "context window");
    tryOne(&ParameterOverrides::requestOutputTokens, "output limit");
    tryOne(&ParameterOverrides::effort, "effort");
    tryOne(&ParameterOverrides::structuredOutput, "structured output");
    tryOne(&ParameterOverrides::toolUse, "tool use");
    tryOne(&ParameterOverrides::timeoutSeconds, "timeout");
    tryOne(&ParameterOverrides::maxRequestsPerSession, "requests per session");
    tryOne(&ParameterOverrides::sessionTokenBudget, "token budget");
    if (!mg::ai::deriveParameters(m, o).ok()) {  // a combination that does not fit (e.g. context below the output limit)
        notices << QString("Your settings do not fit %1 together and were reset to automatic.").arg(QString::fromStdString(m.modelId));
        o = {};
    }
    return o;
}

}  // namespace

ProviderParameterStore::ProviderParameterStore(QString settingsFile) : settingsFile_(std::move(settingsFile)) {}

std::unique_ptr<QSettings> ProviderParameterStore::open() const {
    return qt::openUserSettings(settingsFile_);
}

ParameterOverrides ProviderParameterStore::overrides(ProviderKind k) const {
    auto s = open();
    auto j = readJson(*s, key(k, "overrides"));
    if (!j) return {};
    auto o = mg::ai::overridesFromJson(*j);
    return o.ok() ? o.value() : ParameterOverrides{};
}

std::optional<ModelMetadata> ProviderParameterStore::metadata(ProviderKind k) const {
    auto s = open();
    auto j = readJson(*s, key(k, "metadata"));
    if (!j) return std::nullopt;
    auto m = mg::ai::metadataFromJson(*j);
    if (!m.ok() || m.value().kind != k) return std::nullopt;
    return m.value();
}

std::optional<mg::ai::DerivedParameters> ProviderParameterStore::current(ProviderKind k) const {
    auto m = metadata(k);
    if (!m) return std::nullopt;
    auto r = mg::ai::deriveParameters(*m, overrides(k));
    if (!r.ok()) r = mg::ai::deriveParameters(*m);
    if (!r.ok()) return std::nullopt;
    return r.value();
}

Status ProviderParameterStore::save(const ModelMetadata& m, const ParameterOverrides& o, const mg::ai::DerivedParameters& d, const Change* change) {
    auto s = open();
    s->setValue(key(m.kind, "metadata"), QString::fromStdString(mg::ai::metadataToJson(m).dump()));
    if (o.empty()) s->remove(key(m.kind, "overrides"));
    else s->setValue(key(m.kind, "overrides"), QString::fromStdString(mg::ai::overridesToJson(o).dump()));
    s->setValue(key(m.kind, "derived"), QString::fromStdString(mg::ai::derivedToJson(d).dump()));
    // Write the derived values into the provider settings. The shared limits follow the provider that is selected;
    // the kind-specific fields are always written.
    ProviderSettings p = loadProviderSettings(*s);
    const bool claude = m.kind == ProviderKind::Claude;
    const bool selected = claude ? p.provider == ProviderChoice::Claude : p.provider == ProviderChoice::LocalCompatible;
    // MG-4318: a limit that is no longer the one written from here was changed elsewhere; it stays unless it was edited now.
    const auto write = [change, &d](int& stored, auto edited, auto value) {
        if (!change || (change->edited.*edited).has_value() || stored == value(change->before)) stored = value(d);
    };
    const auto output = [](const mg::ai::DerivedParameters& v) { return std::clamp(v.requestOutputTokens.value, 1, 64000); };
    if (selected) {
        const auto timeout = [](const mg::ai::DerivedParameters& v) { return std::clamp(v.timeoutSeconds.value, 1, 600); };
        const auto requests = [](const mg::ai::DerivedParameters& v) { return std::clamp(v.maxRequestsPerSession.value, 0, 10000); };
        write(p.limits.maxOutputTokens, &ParameterOverrides::requestOutputTokens, output);
        write(p.limits.timeoutSeconds, &ParameterOverrides::timeoutSeconds, timeout);
        write(p.limits.maxRequestsPerSession, &ParameterOverrides::maxRequestsPerSession, requests);
    }
    if (claude) {
        p.claudeEffort = QString::fromStdString(d.effort.value);
    } else {
        const int contextBefore = p.local.contextTokens;
        write(p.local.contextTokens, &ParameterOverrides::contextTokens, [](const mg::ai::DerivedParameters& v) {
            return static_cast<int>(std::clamp<std::int64_t>(v.contextTokens.value, 0, kMaxLocalContextTokens));
        });
        write(p.local.timeoutSeconds, &ParameterOverrides::timeoutSeconds,
              [](const mg::ai::DerivedParameters& v) { return std::clamp(v.timeoutSeconds.value, 1, kMaxLocalTimeoutSeconds); });
        p.local.supportsTools = d.toolUse.value;
        p.local.supportsStructuredOutput = d.structuredOutput.value;
        // MG-4430: a new context length brings its own output limit where the stored one does not fit it.
        if (change && selected && p.local.contextTokens != contextBefore && !validateLocalModelSettings(p.local, p.limits.maxOutputTokens).ok())
            p.limits.maxOutputTokens = output(d);
    }
    saveProviderSettings(*s, p);
    s->sync();
    if (s->status() != QSettings::NoError) return Status::fail("params.settings_write", "the provider parameters could not be saved");
    return okStatus();
}

Result<ProviderParameterStore::Outcome> ProviderParameterStore::deriveAndApply(const ModelMetadata& given) {
    Outcome out;
    // MG-1362: the date a refresh of the same model replaced is kept as the previous one; another model starts clean.
    ModelMetadata m = given;
    m.previousRetiresOn.clear();
    if (const auto stored = metadata(given.kind); stored && stored->modelId == given.modelId && !stored->retiresOn.empty() &&
                                                  stored->retiresOn != given.retiresOn)
        m.previousRetiresOn = stored->retiresOn;
    const ParameterOverrides o = dropInvalid(m, overrides(m.kind), out.notices);
    auto r = mg::ai::deriveParameters(m, o);
    if (!r.ok()) return Error{r.error().code, r.error().message};
    out.params = r.value();
    if (auto s = save(m, o, out.params); !s.ok()) return s.error();
    return out;
}

Result<mg::ai::DerivedParameters> ProviderParameterStore::applyOverrides(ProviderKind k, const ParameterOverrides& o) {
    auto m = metadata(k);
    if (!m) return Error{"params.no_model", "connect a model first; there is nothing to apply settings to"};
    auto r = mg::ai::deriveParameters(*m, o);
    if (!r.ok()) return r;
    if (auto s = save(*m, o, r.value()); !s.ok()) return s.error();
    return r;
}

Result<mg::ai::DerivedParameters> ProviderParameterStore::applyChanges(ProviderKind k, const ParameterOverrides& edited) {
    const auto m = metadata(k);
    const auto before = current(k);
    if (!m || !before) return Error{"params.no_model", "connect a model first; there is nothing to apply settings to"};
    const auto automatic = mg::ai::deriveParameters(*m);
    if (!automatic.ok()) return automatic;
    const auto& a = automatic.value();
    ParameterOverrides o = overrides(k);
    const auto take = [&](auto member, const auto& automaticValue) {
        if (!(edited.*member)) return;
        if (*(edited.*member) == automaticValue) (o.*member).reset();
        else o.*member = edited.*member;
    };
    take(&ParameterOverrides::contextTokens, a.contextTokens.value);
    take(&ParameterOverrides::requestOutputTokens, a.requestOutputTokens.value);
    take(&ParameterOverrides::effort, a.effort.value);
    take(&ParameterOverrides::structuredOutput, a.structuredOutput.value);
    take(&ParameterOverrides::toolUse, a.toolUse.value);
    take(&ParameterOverrides::timeoutSeconds, a.timeoutSeconds.value);
    take(&ParameterOverrides::maxRequestsPerSession, a.maxRequestsPerSession.value);
    take(&ParameterOverrides::sessionTokenBudget, a.sessionTokenBudget.value);
    auto r = mg::ai::deriveParameters(*m, o);
    if (!r.ok()) return r;
    const Change change{*before, edited};
    if (auto s = save(*m, o, r.value(), &change); !s.ok()) return s.error();
    return r;
}

Result<mg::ai::DerivedParameters> ProviderParameterStore::reset(ProviderKind k) { return applyOverrides(k, {}); }

QString limitScopeText(const QString& settingsFile) {
    const QString since = songCountSinceText(settingsFile, ProviderKind::Claude);
    const QString song = since.isEmpty() ? QStringLiteral("since its first paid request after this update")
                         : since.startsWith(QLatin1Char('(')) ? since
                                                                : QStringLiteral("since ") + since;
    return QStringLiteral("The limits count what all pages of this window used since it opened, and, for a model paid per request, what the open song "
                          "used in all its studio windows %1. Changing a limit, or Start a new count, starts the song's count again. A composer "
                          "run that is going keeps the limits it started with. Claude Code is not counted here; it has its own usage limits.")
        .arg(song);
}

// ---------------- MG-4650: the start of the song's count ----------------

QString songCountFile(const QString& settingsFile) {
    const QString dir = settingsFile.isEmpty() ? QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation)
                                               : QFileInfo(settingsFile).absolutePath();
    return QDir(dir).filePath(QStringLiteral("song-limit-count.txt"));
}

QString songCountLimits(const mg::ai::BudgetLimits& l, std::int64_t costMicros) {
    return QStringLiteral("r%1_t%2_c%3").arg(std::max(0, l.maxRequests)).arg(std::max<std::int64_t>(0, l.maxTotalTokens)).arg(std::max<std::int64_t>(0, costMicros));
}

namespace {
struct CountLine {
    QString limits;
    mg::ws::UtcTime from;
};
// The file's lines "<way> <limits> <time>"; nullopt = no file; an error = the cause.
Result<std::optional<std::map<QString, CountLine>>> readCountFile(const QString& path) {
    QFile f(path);
    if (!f.exists()) return std::optional<std::map<QString, CountLine>>{};
    const auto damaged = [&path](const QString& why) {
        return Result<std::optional<std::map<QString, CountLine>>>::fail(
            "params.song_count", (QStringLiteral("the start of their count in %1 ").arg(QDir::toNativeSeparators(path)) + why).toStdString());
    };
    if (!f.open(QIODevice::ReadOnly)) return damaged(QStringLiteral("cannot be read (%1)").arg(f.errorString()));
    if (f.size() > 4096) return damaged(QStringLiteral("is damaged (too long)"));
    std::map<QString, CountLine> lines;
    for (const QString& raw : QString::fromUtf8(f.readAll()).split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
        const QStringList w = raw.trimmed().split(QLatin1Char(' '), Qt::SkipEmptyParts);
        if (w.isEmpty()) continue;
        const auto t = w.size() == 3 ? mg::ws::parseUtc(w[2].toStdString()) : Result<mg::ws::UtcTime>::fail("x", "x");
        if (w.size() != 3 || (w[0] != QLatin1String("claude") && w[0] != QLatin1String("local_compatible")) || !t.ok())
            return damaged(QStringLiteral("is damaged"));
        lines[w[0]] = CountLine{w[1], t.value()};
    }
    return std::optional<std::map<QString, CountLine>>(std::move(lines));
}
Status writeCountFile(const QString& path, const std::map<QString, CountLine>& lines) {
    QDir().mkpath(QFileInfo(path).absolutePath());
    QSaveFile f(path);
    if (!f.open(QIODevice::WriteOnly)) return Status::fail("params.song_count", ("the start of the count cannot be written to " + path + ": " + f.errorString()).toStdString());
    QByteArray text;
    for (const auto& [way, line] : lines) text += (way + QLatin1Char(' ') + line.limits + QLatin1Char(' ')).toUtf8() + mg::ws::formatUtc(line.from).c_str() + '\n';
    f.write(text);
    if (!f.commit()) return Status::fail("params.song_count", ("the start of the count cannot be written to " + path + ": " + f.errorString()).toStdString());
    return Status{};
}
QString wayName(ProviderKind k) { return QString::fromStdString(mg::ai::providerKindName(k)); }
}  // namespace

Result<std::optional<mg::ws::UtcTime>> songCountFrom(const QString& settingsFile, ProviderKind k, const QString& limits) {
    const QString path = songCountFile(settingsFile);
    auto read = readCountFile(path);
    if (!read.ok()) return read.error();
    std::map<QString, CountLine> lines = read.value().value_or(std::map<QString, CountLine>{});
    const QString way = wayName(k);
    const auto it = lines.find(way);
    if (it != lines.end() && it->second.limits == limits) return std::optional<mg::ws::UtcTime>(it->second.from);
    // A new count: by the button (its own moment), or limits set or changed, or none kept yet (now).
    const mg::ws::UtcTime from = it != lines.end() && it->second.limits == QLatin1String("-") ? it->second.from : mg::ws::utcNow();
    lines[way] = CountLine{limits, from};
    if (auto w = writeCountFile(path, lines); !w.ok()) return w.error();  // a moment that isn't kept would make room at every check
    return std::optional<mg::ws::UtcTime>(from);
}

namespace {
struct NewCountListeners {
    std::mutex m;
    std::map<int, std::function<void()>> all;
    int next = 0;
};
NewCountListeners& newCountListeners() {
    static NewCountListeners l;
    return l;
}
}  // namespace

std::shared_ptr<void> listenForNewSongCount(std::function<void()> listener) {
    auto& l = newCountListeners();
    const std::lock_guard lock(l.m);
    const int id = l.next++;
    l.all[id] = std::move(listener);
    return std::shared_ptr<void>(nullptr, [id](void*) {
        auto& l = newCountListeners();
        const std::lock_guard lock(l.m);
        l.all.erase(id);
    });
}

Status startNewSongCount(const QString& settingsFile) {
    const QString path = songCountFile(settingsFile);
    auto read = readCountFile(path);
    std::map<QString, CountLine> lines;  // a damaged file is replaced: this is the person's own choice to count from now
    if (read.ok() && read.value()) lines = *read.value();
    const mg::ws::UtcTime now = mg::ws::utcNow();
    for (const auto k : {ProviderKind::Claude, ProviderKind::LocalCompatible}) lines[wayName(k)] = CountLine{QStringLiteral("-"), now};
    if (auto w = writeCountFile(path, lines); !w.ok()) return w;
    std::vector<std::function<void()>> tell;
    {
        auto& l = newCountListeners();
        const std::lock_guard lock(l.m);
        for (const auto& [id, f] : l.all) tell.push_back(f);
    }
    for (const auto& f : tell) f();
    return Status{};
}

QString songCountSinceText(const QString& settingsFile, ProviderKind k) {
    auto read = readCountFile(songCountFile(settingsFile));
    if (!read.ok()) return QStringLiteral("(") + QString::fromStdString(read.error().message) + QStringLiteral(")");
    if (!read.value()) return {};
    const auto it = read.value()->find(wayName(k));
    if (it == read.value()->end()) return {};
    const std::string t = mg::ws::formatUtc(it->second.from);  // 2026-12-28T09:00:00.000Z
    return QString::fromStdString(t.substr(0, 10) + " " + t.substr(11, 5) + " UTC");
}

std::optional<mg::ai::BudgetLimits> parameterLimits(const QString& settingsFile, mg::ai::ProviderKind k) {
    const ProviderParameterStore store(settingsFile);
    const auto p = store.current(k);
    std::optional<mg::ai::BudgetLimits> l;
    if (p) l = mg::ai::budgetLimitsFrom(*p);
    // What is stored and cannot be read is not "no limit": a paid request is refused until the person connects again.
    const auto s = qt::openUserSettings(settingsFile);
    const auto readable = [&s, k](const char* name, auto read) {
        if (!s->contains(key(k, name))) return true;
        const auto j = readJson(*s, key(k, name));
        return j && read(*j).ok();
    };
    if ((!p && (s->contains(key(k, "metadata")) || s->contains(key(k, "derived")))) || !readable("overrides", mg::ai::overridesFromJson)) {
        if (!l) l.emplace();
        l->unconfirmed = mg::ai::kParametersUnreadable;
    }
    return l;
}

QString parameterLimitsKey(const QString& settingsFile) {
    QString key;
    for (const auto k : {ProviderKind::Claude, ProviderKind::LocalCompatible})
        if (const auto l = parameterLimits(settingsFile, k))
            key += QStringLiteral("%1 %2 %3;").arg(l->maxRequests).arg(l->maxTotalTokens).arg(QString::fromStdString(l->unconfirmed));
        else key += QLatin1Char(';');
    return key;
}

}  // namespace mg::qt
