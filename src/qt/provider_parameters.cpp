// MG-588 automatic provider parameters, service layer: settings persistence and application to the provider settings.
#include "midigenesis/qt/provider_parameters.h"

#include <QSettings>
#include <algorithm>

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

QString limitScopeText() {
    return QStringLiteral("The limits count what all pages of this window used since this window opened. A composer run that is going keeps the limits it "
                          "started with. Claude Code is not counted here; it has its own usage limits.");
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
