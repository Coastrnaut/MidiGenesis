// MG-588 automatic provider parameters, service layer: settings persistence and application to the provider settings.
#include "midigenesis/qt/provider_parameters.h"

#include <QSettings>
#include <algorithm>

#include "midigenesis/qt/providersettings.h"
#include "midigenesis/qt/studioprefs.h"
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

bool chosen(const ProviderSettings& p, ProviderKind k) {
    return p.provider == (k == ProviderKind::Claude ? ProviderChoice::Claude : ProviderChoice::LocalCompatible);
}

LimitsInUse ofParameters(const std::optional<mg::ai::DerivedParameters>& d) {
    if (!d) return {};
    return {d->requestOutputTokens.value, d->timeoutSeconds.value, d->maxRequestsPerSession.value, d->sessionTokenBudget.value, true};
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
    const bool selected = chosen(p, m.kind);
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

// MG-4354
LimitsInUse ProviderParameterStore::limitsInUse(ProviderKind tokensOf) const {
    const ProviderSettings p = loadProviderSettings(*open());
    const bool local = !chosen(p, ProviderKind::Claude);
    const bool known = current(local ? ProviderKind::LocalCompatible : ProviderKind::Claude).has_value();
    const int timeout = local && p.local.timeoutSeconds > 0 ? p.local.timeoutSeconds : p.limits.timeoutSeconds;
    return {p.limits.maxOutputTokens, timeout, p.limits.maxRequestsPerSession, ofParameters(current(tokensOf)).tokens, known};
}

QStringList changedLimitLines(const LimitsInUse& before, const LimitsInUse& now) {
    const auto text = [](std::int64_t v, const char* unit) {
        return v > 0 ? QString::fromStdString(mg::ai::withThousands(v)) + QLatin1String(unit) : QStringLiteral("no limit");
    };
    QStringList lines;
    const auto line = [&](const char* name, std::int64_t was, std::int64_t is, const char* unit, std::int64_t untouched) {
        if (was >= 0 && is >= 0 && was != is && (before.known || was != untouched)) lines << QStringLiteral("%1: %2 before, %3 now.").arg(QLatin1String(name), text(was, unit), text(is, unit));
    };
    const ProviderLimits first;
    line("Requests per session", before.requests, now.requests, "", first.maxRequestsPerSession);
    line("Output limit per request", before.output, now.output, " tokens", first.maxOutputTokens);
    line("Tokens per session", before.tokens, now.tokens, " tokens", -1);
    line("Timeout", before.timeout, now.timeout, " seconds", first.timeoutSeconds);
    return lines;
}

Result<ProviderParameterStore::Outcome> ProviderParameterStore::deriveAndApply(const ModelMetadata& m, const LimitsInUse* earlier) {
    Outcome out;
    const bool used = chosen(loadProviderSettings(*open()), m.kind);
    const auto limits = [&] { return used ? limitsInUse(m.kind) : ofParameters(current(m.kind)); };  // MG-4354
    const LimitsInUse before = earlier && used ? *earlier : limits();
    const ParameterOverrides o = dropInvalid(m, overrides(m.kind), out.notices);
    auto r = mg::ai::deriveParameters(m, o);
    if (!r.ok()) return Error{r.error().code, r.error().message};
    out.params = r.value();
    if (auto s = save(m, o, out.params); !s.ok()) return s.error();
    out.changedLimits = changedLimitLines(before, limits());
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
    if (edited.contextTokens && *edited.contextTokens > 0 && !edited.requestOutputTokens) {
        // MG-4354: an output limit that the person chose, here or in the Models panel, never gives way to a smaller context.
        const int output = outputLimitInUse(k);
        const bool byPerson = o.requestOutputTokens.has_value() || output != before->requestOutputTokens.value;
        if (byPerson && *edited.contextTokens <= output)
            return Error{"params.context", "the output limit you set (" + mg::ai::withThousands(output) + " tokens) does not fit a context of " +
                                               mg::ai::withThousands(*edited.contextTokens) + " tokens. Lower the output limit or keep a larger context."};
    }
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

int ProviderParameterStore::outputLimitInUse(ProviderKind k) const {
    const ProviderSettings p = loadProviderSettings(*open());
    if (chosen(p, k)) return p.limits.maxOutputTokens;
    const auto params = current(k);
    return params ? params->requestOutputTokens.value : 0;
}

mg::ai::LiveLimits storedLimits(ProviderKind k, const QString& settingsFile) {
    const auto s = openUserSettings(settingsFile);
    const ProviderSettings p = loadProviderSettings(*s);
    mg::ai::BudgetLimits set;
    if (const auto params = ProviderParameterStore(settingsFile).current(k)) set = mg::ai::budgetLimitsFrom(*params);
    mg::ai::LiveLimits now;
    if (chosen(p, k)) {
        mg::ai::BudgetLimits panel;
        panel.maxRequests = p.limits.maxRequestsPerSession;
        set = mg::ai::stricterLimits(set, panel);
        now.outputTokensPerRequest = p.limits.maxOutputTokens;
    }
    now.session = studioChainLimits(loadStudioProviderPrefs(*s), set);
    return now;
}

mg::ai::LiveLimitsSource storedLimitsSource(ProviderKind k, const QString& settingsFile) {
    return [k, settingsFile] { return storedLimits(k, settingsFile); };
}

Result<mg::ai::DerivedParameters> ProviderParameterStore::reset(ProviderKind k) { return applyOverrides(k, {}); }

}  // namespace mg::qt
