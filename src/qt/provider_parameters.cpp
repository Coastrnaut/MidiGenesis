// MG-588 automatic provider parameters, service layer: settings persistence and application to the provider settings.
#include "midigenesis/qt/provider_parameters.h"

#include <QSettings>
#include <algorithm>

#include "midigenesis/qt/providersettings.h"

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
    return std::unique_ptr<QSettings>(settingsFile_.isEmpty() ? new QSettings() : new QSettings(settingsFile_, QSettings::IniFormat));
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

Status ProviderParameterStore::save(const ModelMetadata& m, const ParameterOverrides& o, const mg::ai::DerivedParameters& d) {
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
    if (selected) {
        p.limits.maxOutputTokens = std::clamp(d.requestOutputTokens.value, 1, 64000);
        p.limits.timeoutSeconds = std::clamp(d.timeoutSeconds.value, 1, 600);
        p.limits.maxRequestsPerSession = std::clamp(d.maxRequestsPerSession.value, 0, 10000);
    }
    if (claude) {
        p.claudeEffort = QString::fromStdString(d.effort.value);
    } else {
        p.local.contextTokens = static_cast<int>(std::clamp<std::int64_t>(d.contextTokens.value, 0, kMaxLocalContextTokens));
        p.local.timeoutSeconds = std::clamp(d.timeoutSeconds.value, 1, kMaxLocalTimeoutSeconds);
        p.local.supportsTools = d.toolUse.value;
        p.local.supportsStructuredOutput = d.structuredOutput.value;
    }
    saveProviderSettings(*s, p);
    s->sync();
    if (s->status() != QSettings::NoError) return Status::fail("params.settings_write", "the provider parameters could not be saved");
    return okStatus();
}

Result<ProviderParameterStore::Outcome> ProviderParameterStore::deriveAndApply(const ModelMetadata& m) {
    Outcome out;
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

Result<mg::ai::DerivedParameters> ProviderParameterStore::reset(ProviderKind k) { return applyOverrides(k, {}); }

}  // namespace mg::qt
