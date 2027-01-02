// MG-172 provider settings: versioned per-user selection, validators, secure migration and adapter converters.
// No network objects are created here.
#include "midigenesis/qt/providersettings.h"

#include <QDateTime>
#include <QHostAddress>
#include <QRegularExpression>
#include <QUrl>
#include <algorithm>
#include <atomic>

#include "midigenesis/ai/grammar_decoding.h"
#include "midigenesis/ai/key_ring.h"
#include "midigenesis/ai/keyfile.h"
#include "midigenesis/ai/outbound_summary.h"
#include "midigenesis/ai/privacy.h"
#include "midigenesis/orchestration/role_tools.h"
#include "midigenesis/qt/lmstudio_log.h"

namespace mg::qt {

namespace {
constexpr const char* kVersionKey = "providers/version";
constexpr const char* kKindKey = "providers/kind";
constexpr const char* kClaudeModel = "providers/claude/model";
constexpr const char* kClaudeEndpoint = "providers/claude/endpoint";
constexpr const char* kClaudeWorkspace = "providers/claude/workspaceId";
constexpr const char* kLocalModel = "providers/local/model";
constexpr const char* kLocalEndpoint = "providers/local/endpoint";
constexpr const char* kLimitTokens = "providers/limits/maxOutputTokens";
constexpr const char* kLimitTimeout = "providers/limits/timeoutSeconds";
constexpr const char* kLimitRequests = "providers/limits/maxRequestsPerSession";
constexpr const char* kClaudeStream = "providers/claude/stream";
constexpr const char* kClaudeCache = "providers/claude/cachePrompts";  // MG-1330
constexpr const char* kClaudeBatch = "providers/claude/batchOptIn";    // MG-1330
constexpr const char* kClaudeEffort = "providers/claude/effort";  // MG-588
constexpr const char* kClaudePinned = "providers/claude/pinnedModel";  // fix 2026-12-03: empty = newest Opus
constexpr const char* kClaudeRingLabel = "providers/claude/keyRingLabel";  // MG-1329: a label, never a key
constexpr const char* kClaudeKeptList = "providers/claude/keptModelList";  // MG-2576: the model list of the last connect
// MG-178 local model settings
constexpr const char* kLocalContext = "providers/local/contextTokens";
constexpr const char* kLocalTimeout = "providers/local/timeoutSeconds";
constexpr const char* kLocalTools = "providers/local/supportsTools";
constexpr const char* kLocalStructured = "providers/local/supportsStructuredOutput";
constexpr const char* kLocalGrammar = "providers/local/supportsGrammar";        // MG-1254
constexpr const char* kLocalConstrainPlans = "providers/local/constrainPlans";  // MG-1254
// MG-169/MG-172 amendment: key-file path and selected account (e-mail); never a key.
constexpr const char* kClaudeKeyFile = "providers/claude/keyFile";
constexpr const char* kClaudeAccount = "providers/claude/account";
// MG-486: explicit loopback consent policy ("exempt" | "require"); absent = exempt (MG-171), anything else = require.
constexpr const char* kLoopbackConsent = "providers/consent/loopback";

bool inRange(int v, int lo, int hi) { return v >= lo && v <= hi; }

int intOr(const QSettings& s, const char* key, int def, int lo, int hi) {
    bool ok = false;
    const int v = s.value(key).toInt(&ok);
    return ok && inRange(v, lo, hi) ? v : def;
}

// MG-4962: a key that stayed in the settings file is no model id and no address, whatever field it stands in.
bool holdsKey(const QString& text) { return redactSecrets(text) != text; }

QString modelOrEmpty(const QVariant& v) {
    auto m = validateModelId(v.toString());
    return m && !holdsKey(m.value()) ? m.value() : QString();
}

QString endpointText(const QVariant& v) {
    const QString e = v.toString().trimmed();
    return e.size() <= kMaxEndpointUrlLength && !holdsKey(e) ? e : QString();
}

// MG-4962: an empty field never replaces a key that stayed there; the next start takes the key over.
void saveField(QSettings& s, const char* name, const QString& text) {
    if (!text.isEmpty() || !holdsKey(s.value(name).toString())) s.setValue(name, text);
}

bool hostIsLoopback(const QString& url) {
    const QString h = QUrl(url).host().toLower();
    if (h == "localhost") return true;
    QHostAddress a;
    return a.setAddress(h) && a.isLoopback();
}

QString origin(const QString& url) {
    const QUrl u(url);
    const QString scheme = u.scheme().toLower();
    return QString("%1://%2:%3").arg(scheme, u.host().toLower()).arg(u.port(scheme == "https" ? 443 : 80));
}

QString claudeBase(const ProviderSettings& p) {
    const QString e = p.claudeEndpoint.trimmed();
    return e.isEmpty() ? QString(kAnthropicApiBase) : e;
}

bool secretKeyName(const QString& key) {
    // Known schema keys are never secrets by name (e.g. maxOutputTokens); their values are still checked.
    for (const char* known : {kVersionKey, kKindKey, kClaudeModel, kClaudeEndpoint, kClaudeWorkspace, kLocalModel, kLocalEndpoint,
                              kLimitTokens, kLimitTimeout, kLimitRequests, kClaudeStream, kClaudeCache, kClaudeBatch, kLocalContext, kLocalTimeout, kLocalTools,
                              kLocalStructured, kClaudeKeyFile, kClaudeAccount, kLoopbackConsent, kClaudePinned, kClaudeRingLabel,
                              kLocalGrammar, kLocalConstrainPlans})
        if (key == QLatin1String(known)) return false;
    const QString leaf = key.section('/', -1).toLower();
    return leaf.contains("key") || leaf.contains("token") || leaf.contains("secret") || leaf.contains("password");
}
}  // namespace

QString sanitizeKeyFilePath(const QString& path) {
    const QString p = path.trimmed();
    if (p.size() > kMaxKeyFilePathLength || redactSecrets(p) != p) return QString();
    return p;
}

QString sanitizeAccountSelection(const QString& selection) {
    const QString t = selection.trimmed();
    if (t == QLatin1String(mg::ai::kCredentialManagerAccount)) return t;
    if (!mg::ai::looksLikeEmail(t.toStdString()) || redactSecrets(t) != t) return QString();
    return t;
}

QString providerChoiceName(ProviderChoice c) {
    switch (c) {
        case ProviderChoice::LocalCompatible: return "local-compatible";
        case ProviderChoice::Claude: return "claude";
        case ProviderChoice::Offline: break;
    }
    return "offline";
}

Result<QString> validateModelId(const QString& id) {
    const QString t = id.trimmed();
    if (t.isEmpty()) return Result<QString>::fail("model.empty", "enter a model id");
    if (t.size() > kMaxModelIdLength) return Result<QString>::fail("model.too_long", "model ids are at most 128 characters");
    static const QRegularExpression re(QStringLiteral(R"(\A[A-Za-z0-9][A-Za-z0-9._:/@-]*\z)"));
    if (!re.match(t).hasMatch() || t.contains("://"))
        return Result<QString>::fail("model.bad_chars", "model ids use letters, digits and . _ : / @ - and start with a letter or digit");
    return t;
}

Result<ProviderLimits> validateLimits(const ProviderLimits& l) {
    if (!inRange(l.maxOutputTokens, 1, 64000)) return Result<ProviderLimits>::fail("limits.tokens", "maximum output tokens must be 1..64000");
    if (!inRange(l.timeoutSeconds, 1, 600)) return Result<ProviderLimits>::fail("limits.timeout", "timeout must be 1..600 seconds");
    if (!inRange(l.maxRequestsPerSession, 0, 10000))
        return Result<ProviderLimits>::fail("limits.requests", "requests per session must be 0..10000 (0 = no limit)");
    return l;
}

Result<LocalModelSettings> validateLocalModelSettings(const LocalModelSettings& l, int maxOutputTokens) {
    if (!inRange(l.contextTokens, 0, kMaxLocalContextTokens) || (l.contextTokens > 0 && l.contextTokens <= maxOutputTokens))
        return Result<LocalModelSettings>::fail("local.context", "context length must be 0 (unknown) or larger than the output limit, at most 4194304");
    if (!inRange(l.timeoutSeconds, 0, kMaxLocalTimeoutSeconds))
        return Result<LocalModelSettings>::fail("local.timeout", "local timeout must be 0 (use the general limit) or 1..900 seconds");
    return l;
}

// MG-4430: each value on its own; an output limit that does not fit the context length changes none of them.
static LocalModelSettings withinRanges(LocalModelSettings l) {
    if (!inRange(l.contextTokens, 0, kMaxLocalContextTokens)) l.contextTokens = 0;
    if (!inRange(l.timeoutSeconds, 0, kMaxLocalTimeoutSeconds)) l.timeoutSeconds = 0;
    return l;
}

QString localLimitProblem(const ProviderSettings& p) {
    const int context = p.local.contextTokens, limit = p.limits.maxOutputTokens;
    if (p.provider != ProviderChoice::LocalCompatible || context == 0 || limit < context) return QString();
    return QStringLiteral("The output limit (%1 tokens) does not fit the local model's context length (%2). A request that needs more than the context "
                          "length is not sent. Set a lower limit here, or a larger context length in AI settings.")
        .arg(limit)
        .arg(context);
}

ProviderSettings loadProviderSettings(QSettings& s) {
    ProviderSettings p;
    bool ok = false;
    const int version = s.value(kVersionKey).toInt(&ok);
    if (ok && version > kProviderSettingsVersion) return p;  // unknown future layout: stay offline, read nothing
    const QString kind = s.value(kKindKey).toString();
    p.provider = kind == "claude" ? ProviderChoice::Claude : kind == "local-compatible" ? ProviderChoice::LocalCompatible : ProviderChoice::Offline;
    p.claudeModel = modelOrEmpty(s.value(kClaudeModel));
    p.claudeEndpoint = endpointText(s.value(kClaudeEndpoint));
    if (auto w = validateWorkspaceId(s.value(kClaudeWorkspace).toString())) p.workspaceId = w.value();
    p.localModel = modelOrEmpty(s.value(kLocalModel));
    p.localEndpoint = endpointText(s.value(kLocalEndpoint));
    const ProviderLimits def;
    p.limits.maxOutputTokens = intOr(s, kLimitTokens, def.maxOutputTokens, 1, 64000);
    p.limits.timeoutSeconds = intOr(s, kLimitTimeout, def.timeoutSeconds, 1, 600);
    p.limits.maxRequestsPerSession = intOr(s, kLimitRequests, def.maxRequestsPerSession, 0, 10000);
    p.streaming = s.value(kClaudeStream).toString() == "true";
    p.cachePrompts = s.value(kClaudeCache).toString() == "true";  // MG-1330: anything else is off
    p.batchOptIn = s.value(kClaudeBatch).toString() == "true";
    if (auto e = validateEffort(s.value(kClaudeEffort).toString()); e.ok()) p.claudeEffort = e.value();  // MG-588: invalid -> empty
    p.claudePinnedModel = modelOrEmpty(s.value(kClaudePinned));  // invalid -> no pin
    p.keyRingLabel = s.value(kClaudeRingLabel).toString();  // MG-1329
    if (s.contains(kClaudeKeptList)) {  // MG-2576: unreadable text is no kept list (the old route)
        if (auto j = Json::parse(s.value(kClaudeKeptList).toString().toStdString()); j.ok() && j.value().isArray()) {
            p.claudeHasKeptList = true;
            p.claudeKeptModels = mg::ai::keptModelsFromJson(j.value());
        }
    }
    LocalModelSettings local;
    local.contextTokens = intOr(s, kLocalContext, 0, 0, kMaxLocalContextTokens);
    local.timeoutSeconds = intOr(s, kLocalTimeout, 0, 0, kMaxLocalTimeoutSeconds);
    local.supportsTools = s.value(kLocalTools).toString() != "false";
    local.supportsStructuredOutput = s.value(kLocalStructured).toString() != "false";
    local.supportsGrammar = s.value(kLocalGrammar).toString() == "true";
    local.constrainPlans = s.value(kLocalConstrainPlans).toString() == "true";
    p.local = local;
    p.keyFilePath = sanitizeKeyFilePath(s.value(kClaudeKeyFile).toString());
    p.selectedAccount = sanitizeAccountSelection(s.value(kClaudeAccount).toString());
    if (s.contains(kLoopbackConsent)) p.loopbackConsent = mg::ai::parseLoopbackConsent(s.value(kLoopbackConsent).toString().toStdString());
    return p;
}

void saveProviderSettings(QSettings& s, const ProviderSettings& p) {
    s.setValue(kVersionKey, kProviderSettingsVersion);
    s.setValue(kKindKey, providerChoiceName(p.provider));
    saveField(s, kClaudeModel, modelOrEmpty(p.claudeModel));
    saveField(s, kClaudeEndpoint, endpointText(p.claudeEndpoint));
    auto w = validateWorkspaceId(p.workspaceId);
    s.setValue(kClaudeWorkspace, w ? w.value() : QString());
    saveField(s, kLocalModel, modelOrEmpty(p.localModel));
    saveField(s, kLocalEndpoint, endpointText(p.localEndpoint));
    const auto l = validateLimits(p.limits);
    const ProviderLimits v = l ? l.value() : ProviderLimits{};
    s.setValue(kLimitTokens, v.maxOutputTokens);
    s.setValue(kLimitTimeout, v.timeoutSeconds);
    s.setValue(kLimitRequests, v.maxRequestsPerSession);
    s.setValue(kClaudeStream, p.streaming ? "true" : "false");
    s.setValue(kClaudeCache, p.cachePrompts ? "true" : "false");
    s.setValue(kClaudeBatch, p.batchOptIn ? "true" : "false");
    if (validateEffort(p.claudeEffort).ok()) s.setValue(kClaudeEffort, p.claudeEffort);  // MG-588
    else s.remove(kClaudeEffort);
    if (const QString pin = modelOrEmpty(p.claudePinnedModel); !pin.isEmpty()) s.setValue(kClaudePinned, pin);
    else if (!holdsKey(s.value(kClaudePinned).toString())) s.remove(kClaudePinned);
    if (mg::ai::validateKeyLabel(p.keyRingLabel.toStdString()).ok()) s.setValue(kClaudeRingLabel, p.keyRingLabel);  // MG-1329
    else if (p.keyRingLabel.isEmpty()) s.remove(kClaudeRingLabel);  // any other text is never written; a stored one stays
    if (p.claudeHasKeptList) s.setValue(kClaudeKeptList, QString::fromStdString(mg::ai::keptModelsToJson(p.claudeKeptModels).dump()));
    else s.remove(kClaudeKeptList);  // MG-2576
    const LocalModelSettings lv = withinRanges(p.local);
    s.setValue(kLocalContext, lv.contextTokens);
    s.setValue(kLocalTimeout, lv.timeoutSeconds);
    s.setValue(kLocalTools, lv.supportsTools ? "true" : "false");
    s.setValue(kLocalStructured, lv.supportsStructuredOutput ? "true" : "false");
    for (const auto& [key, on] : {std::pair{kLocalGrammar, lv.supportsGrammar}, std::pair{kLocalConstrainPlans, lv.constrainPlans}}) {
        if (on) s.setValue(key, "true");
        else s.remove(key);
    }
    s.setValue(kClaudeKeyFile, sanitizeKeyFilePath(p.keyFilePath));
    s.setValue(kClaudeAccount, sanitizeAccountSelection(p.selectedAccount));
    s.setValue(kLoopbackConsent, QString::fromStdString(mg::ai::loopbackConsentName(p.loopbackConsent)));
    s.sync();
}

ProviderMigrationReport migrateProviderSettings(QSettings& s, CredentialStore* store, const QString& target) {
    ProviderMigrationReport rep;
    QStringList relevant;
    for (const auto& k : s.allKeys())
        if (k.startsWith("llm/") || k.startsWith("claude/") || k.startsWith("providers/")) relevant << k;
    bool ok = false;
    const int version = s.value(kVersionKey).toInt(&ok);
    rep.fromVersion = ok ? version : relevant.isEmpty() ? -1 : 0;
    if (ok && version > kProviderSettingsVersion) {
        rep.unsupported = true;
        rep.actions << QString("settings version %1 is newer than this build (%2); left unchanged, provider stays offline")
                           .arg(version)
                           .arg(kProviderSettingsVersion);
        return rep;
    }
    // Secrets first, whatever the version. MG-4962: a usable key leaves the file only when the store has a usable one or took
    // this one, and nothing is written over a value that can't be read out or isn't a usable key.
    QStringList& kept = rep.keptNames;
    for (const auto& k : relevant) {
        const QString v = s.value(k).toString();
        if (!secretKeyName(k) && redactSecrets(v) == v) continue;
        const std::optional<QString> stored = store ? store->read(target) : std::nullopt;
        if (store && !v.trimmed().isEmpty() && !(stored && validateClaudeApiKey(*stored).ok())) {
            if (const auto usable = validateClaudeApiKey(v); !usable) {
                rep.actions << QString("did not move the secret in %1: %2").arg(k, QString::fromStdString(usable.error().message));
            } else {
                mg::ai::registerSessionSecret(usable.value().toStdString());  // also a key that stays in the file is redacted
                const auto held = stored ? Result<bool>(true) : store->holds(target);
                Result<bool> moved = stored         ? Result<bool>::fail("cred.unusable", "the stored value is not a usable Claude key; it was not overwritten")
                                     : !held        ? held
                                     : held.value() ? Result<bool>::fail(kKeyStoreUnreadableCode, "a stored value is there, but it can't be read")
                                                    : writeClaudeKey(*store, target, v);
                if (!moved) {
                    ++rep.secretsKept;
                    kept << k;
                    rep.storeRefused |= !stored && held.ok() && !held.value();
                    rep.actions << QString("left the secret in %1 in the settings file: %2")
                                       .arg(k, redactSecrets(QString::fromStdString(moved.error().message), {v}));
                    continue;
                }
                ++rep.secretsMoved;
                rep.actions << QString("moved the secret in %1 to the credential store").arg(k);
            }
        }
        s.remove(k);
        ++rep.secretsErased;
        rep.actions << QString("erased %1 from the settings file").arg(k);
        rep.changed = true;
    }
    if (rep.fromVersion == 0) {
        const struct { const char* from; const char* to; } legacy[] = {
            {"llm/endpoint", kLocalEndpoint}, {"llm/model", kLocalModel}, {"claude/model", kClaudeModel}};
        for (const auto& m : legacy) {
            if (!s.contains(m.from) || kept.contains(m.from)) continue;  // a key that stays keeps its name; it is no model id or address
            if (!s.contains(m.to)) s.setValue(m.to, s.value(m.from).toString());
            s.remove(m.from);
            rep.actions << QString("mapped %1 to %2").arg(m.from, m.to);
        }
        s.setValue(kVersionKey, kProviderSettingsVersion);
        rep.actions << QString("wrote settings version %1").arg(kProviderSettingsVersion);
        rep.changed = true;
    }
    if (rep.changed) s.sync();
    return rep;
}

bool keptKeyInFile(const QSettings& s, const ProviderMigrationReport& rep) {
    return std::any_of(rep.keptNames.begin(), rep.keptNames.end(), [&s](const QString& name) { return holdsKey(s.value(name).toString()); });
}

mg::ai::SavedConnection savedConnectionOf(const ProviderSettings& p) {
    mg::ai::SavedConnection c;
    c.model = p.claudeModel.trimmed().toStdString();
    c.pinned = !p.claudePinnedModel.isEmpty() && p.claudePinnedModel == p.claudeModel.trimmed();
    c.hasKeptList = p.claudeHasKeptList;
    c.keptModels = p.claudeKeptModels;
    return c;
}

namespace {
std::atomic<std::int64_t> g_savedModelClock{0};  // 0 = the real time
}
std::int64_t savedModelClock() {
    const std::int64_t t = g_savedModelClock.load();
    return t > 0 ? t : QDateTime::currentSecsSinceEpoch();
}
void setSavedModelClockForTests(std::optional<std::int64_t> epochSeconds) { g_savedModelClock = epochSeconds.value_or(0); }

void saveKeptModelList(QSettings& s, const std::vector<mg::ai::ListedClaudeModel>& models) {
    s.setValue(kClaudeKeptList, QString::fromStdString(mg::ai::keptModelsToJson(models).dump()));
}

std::optional<mg::Error> savedModelRefusal(const ProviderSettings& p) {
    if (p.provider != ProviderChoice::Claude) return std::nullopt;
    const mg::ai::NextStepModel n = mg::ai::nextStepModel(savedConnectionOf(p), savedModelClock());
    return n.allowed ? std::nullopt : std::optional<mg::Error>(mg::Error{n.reason, n.message});
}

QString savedModelHold(const ProviderSettings& p) {
    const auto held = savedModelRefusal(p);
    return held ? QStringLiteral("%1 (%2)").arg(QString::fromStdString(held->message), QString::fromStdString(held->code)) : QString();
}

mg::ai::ProviderCapabilities capabilitiesFor(const ProviderSettings& p) {
    mg::ai::ProviderCapabilities c;
    switch (p.provider) {
        case ProviderChoice::Claude: c = mg::ai::claudeCapabilities(); break;
        case ProviderChoice::LocalCompatible:  // MG-486: requiresConsent follows the explicit loopback policy
            c = mg::ai::applyConsentPolicy(mg::ai::localCompatibleCapabilities(!hostIsLoopback(p.localEndpoint)), {p.loopbackConsent});
            break;
        case ProviderChoice::Offline: return mg::ai::offlineCapabilities();
    }
    c.maxOutputTokens = p.limits.maxOutputTokens;
    if (p.provider == ProviderChoice::LocalCompatible) {  // MG-178: what the user says the loaded model supports
        c.toolUse = c.toolUse && p.local.supportsTools;
        c.structuredOutput = c.structuredOutput && p.local.supportsStructuredOutput;
        c.grammarConstrained = p.local.supportsGrammar && hostIsLoopback(p.localEndpoint);  // MG-1254 FR-007: only on this computer
        if (c.grammarConstrained) c.grammarFormat = mg::ai::kGrammarFormatGbnf;
    }
    return c;
}

QString describeCapabilities(const mg::ai::ProviderCapabilities& c) {
    if (c.kind == mg::ai::ProviderKind::Offline) return QStringLiteral("Offline: algorithmic planning only; nothing is sent anywhere.");
    QStringList parts;
    parts << (c.remote ? QStringLiteral("remote (data leaves this computer)") : QStringLiteral("this computer only"));
    if (c.toolUse) parts << QStringLiteral("tool use");
    if (c.structuredOutput) parts << QStringLiteral("structured output");
    if (c.grammarConstrained) parts << QStringLiteral("accepts a grammar");
    if (c.streaming) parts << QStringLiteral("streaming");
    if (c.requiresCredential) parts << QStringLiteral("needs an API key");
    if (c.requiresConsent) parts << QStringLiteral("asks for your consent before sending");
    if (c.maxOutputTokens > 0) parts << QStringLiteral("up to %1 output tokens per request").arg(c.maxOutputTokens);
    return QString::fromStdString(mg::ai::providerKindName(c.kind)) + " (declared, not probed): " + parts.join(", ");
}

ClaudeConfig claudeConfigFrom(const ProviderSettings& p, const NetworkSettings& net, CredentialSource credential, ConsentCheck consent) {
    ClaudeConfig c;
    c.baseUrl = claudeBase(p);
    c.model = modelOrEmpty(p.claudeModel);
    c.pinnedModel = modelOrEmpty(p.claudePinnedModel);  // MG-1329
    c.maxTokens = p.limits.maxOutputTokens;
    c.timeoutMs = p.limits.timeoutSeconds * 1000;
    c.network = net;
    c.credential = std::move(credential);
    c.consent = std::move(consent);
    c.workspaceId = p.workspaceId;
    c.stream = p.streaming;
    c.cachePrefix = p.cachePrompts;  // MG-1330
    if (validateEffort(p.claudeEffort).ok()) c.effort = p.claudeEffort;  // MG-588: derived or overridden effort; empty = not sent
    return c;
}

LlmEndpointConfig localConfigFrom(const ProviderSettings& p, const NetworkSettings& net, ConsentCheck consent, SecretSource apiToken) {
    LlmEndpointConfig c;
    c.baseUrl = p.localEndpoint.trimmed();
    c.model = modelOrEmpty(p.localModel);
    c.maxTokens = p.limits.maxOutputTokens;
    c.timeoutMs = p.limits.timeoutSeconds * 1000;
    c.network = net;
    c.consent = std::move(consent);
    // MG-178, MG-4430: with an output limit that does not fit, the context length refuses each request that is too long.
    const LocalModelSettings l = withinRanges(p.local);
    if (l.timeoutSeconds > 0) c.timeoutMs = l.timeoutSeconds * 1000;
    c.contextTokens = l.contextTokens;
    c.supportsTools = l.supportsTools;
    c.supportsStructuredOutput = l.supportsStructuredOutput;
    c.supportsGrammar = l.supportsGrammar;
    c.apiToken = std::move(apiToken);
    c.consentPolicy.loopback = p.loopbackConsent;  // MG-486
    return c;
}

namespace {
const QString kBatchAccounts = QStringLiteral("batches/accounts");  // <record key> = "<time> <account>"
bool isBatchRecordKey(const QString& key) {
    static const QRegularExpression form(QStringLiteral("^[0-9a-f]{32}$"));
    return form.match(key).hasMatch();
}
}  // namespace

bool rememberBatchAccount(QSettings& s, const QString& recordKey, const QString& created, const QString& account) {
    static const QRegularExpression time(QStringLiteral("^\\d{4}-\\d\\d-\\d\\dT\\d\\d:\\d\\d:\\d\\dZ$"));
    const QString who = sanitizeAccountSelection(account);
    if (who.isEmpty() || !isBatchRecordKey(recordKey) || !time.match(created).hasMatch()) return false;
    s.beginGroup(kBatchAccounts);
    s.setValue(recordKey, created + QLatin1Char(' ') + who);
    QStringList others;  // time first, so that the oldest comes first
    for (const QString& key : s.childKeys())
        if (key != recordKey) others << s.value(key).toString() + QLatin1Char(' ') + key;
    std::sort(others.begin(), others.end());
    while (others.size() >= kMaxBatchAccounts) s.remove(others.takeFirst().section(QLatin1Char(' '), -1));
    s.endGroup();
    s.sync();
    return s.status() == QSettings::NoError;
}

QString batchAccount(QSettings& s, const QString& recordKey) {
    if (!isBatchRecordKey(recordKey)) return QString();
    return sanitizeAccountSelection(s.value(kBatchAccounts + QLatin1Char('/') + recordKey).toString().section(QLatin1Char(' '), 1));
}

void forgetBatchAccount(QSettings& s, const QString& recordKey) {
    if (!isBatchRecordKey(recordKey)) return;
    s.remove(kBatchAccounts + QLatin1Char('/') + recordKey);
    s.sync();
}

ConsentRequest consentRequestFor(const ProviderSettings& p) {
    ConsentRequest r;
    const bool claude = p.provider != ProviderChoice::LocalCompatible;
    const QString base = claude ? claudeBase(p) : p.localEndpoint.trimmed();
    r.providerName = (claude ? QStringLiteral("claude@") : QStringLiteral("openai-compatible@")) + hostAndPort(base);
    r.destination = origin(base);
    // MG-1196: a server on this computer may also get the whole plan from `studio critique s5a`; its text says so and a
    // grant given under the earlier text is asked for again.
    const bool onThisComputer = !claude && hostIsLoopback(base);
    r.dataCategories = onThisComputer ? localServerDataCategories() : defaultDataCategories();
    if (onThisComputer) r.textVersion = mg::ws::kLocalConsentTextVersion;
    // MG-2528: a grant covers every later job for this destination and model, so the dialog names every part and tool.
    QStringList tools;
    for (const auto& t : mg::orch::everyRoleToolName()) tools << QString::fromStdString(t);
    r.outboundFields = {QStringLiteral("Parts a request can have: ") + QString::fromStdString(mg::ai::outboundEveryPartText()),
                        QStringLiteral("Tools the model can be offered (many jobs offer none): ") + tools.join(QStringLiteral(", "))};
    r.model = claude ? modelOrEmpty(p.claudeModel) : modelOrEmpty(p.localModel);
    r.maxOutputTokensPerRequest = p.limits.maxOutputTokens;
    r.maxRequestsPerSession = p.limits.maxRequestsPerSession;
    r.costNote = claude ? QStringLiteral("Billed by the provider per token to your account; MidiGenesis does not estimate the cost")
                        : QStringLiteral("Runs on a server you operate; any cost is yours");
    if (!claude && !isPrivateLanHost(base)) r.localServerLogNote = localServerLogNoticeText();  // read-only probe of LM Studio's server settings
    // MG-2334: a server on another computer of the local network: its own text and version; that computer is never probed.
    if (!claude && isPrivateLanHost(base)) {
        r.otherComputer = true;
        r.unencrypted = QUrl(base).scheme().compare(QStringLiteral("http"), Qt::CaseInsensitive) == 0;
        r.dataCategories = localServerDataCategories();
        r.textVersion = mg::ws::kLanConsentTextVersion;
        r.localServerLogNote = lanServerLogNoteText();
    }
    return r;
}

}  // namespace mg::qt
