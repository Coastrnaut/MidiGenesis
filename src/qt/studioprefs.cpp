// MG-292 provider studio preferences (settings group studio/, version 1, no secrets).
#include "midigenesis/qt/studioprefs.h"

#include <QRegularExpression>
#include <algorithm>
#include <cmath>
#include <type_traits>

#include "midigenesis/qt/providersettings.h"
#include "midigenesis/qt/usersettings.h"

namespace mg::qt {
namespace {
const char* kGroup = "studio";

bool validCurrency(const QString& c) {
    static const QRegularExpression re("^[A-Z]{1,8}$");
    return re.match(c).hasMatch();
}
bool validPrice(const std::optional<double>& v) { return !v || (std::isfinite(*v) && *v >= 0 && *v <= kMaxPricePerMTok); }
std::optional<double> storedPrice(QSettings& s, const char* key) {
    if (!s.contains(key)) return std::nullopt;
    auto r = parsePrice(s.value(key).toString());
    return r.ok() ? r.value() : std::nullopt;
}
// A whole number written as text (an INI file) or as a number (the registry); nothing else.
std::optional<int> wholeNumber(const QVariant& v) {
    bool ok = false;
    const QString t = v.toString().trimmed();
    const int n = t.toInt(&ok, 10);
    if (!ok || t.isEmpty()) return std::nullopt;
    return n;
}
// MG-4379: a number exactly as stored, or nothing: text that is no number, a list, or a value out of range.
template <class T>
std::optional<T> storedNumber(const QVariant& v, T highest) {
    bool ok = false;
    const QString t = v.toString().trimmed();
    if constexpr (std::is_same_v<T, double>) {
        const double n = t.toDouble(&ok);
        return ok && std::isfinite(n) && n >= 0 && n <= highest ? std::optional<T>(n) : std::nullopt;
    } else {
        const qint64 n = t.toLongLong(&ok, 10);
        return ok && n >= 0 && n <= highest ? std::optional<T>(static_cast<T>(n)) : std::nullopt;
    }
}
std::optional<bool> storedYesNo(const QVariant& v) {
    const QString t = v.toString().trimmed().toLower();
    if (t == "true" || t == "1") return true;
    if (t == "false" || t == "0") return false;
    return std::nullopt;
}
// Was the group ever stored? Every save since MG-292 wrote all of these lines together.
bool everStored(const QSettings& s) {
    for (const char* key : {"version", "mockMode", "priceModel", "currency", "budgetMaxRequests", "budgetMaxTotalTokens", "budgetMaxCost",
                            "shareTitle", "shareTrackNames", "inspectPayload", "allowUnpricedBillable"})
        if (s.contains(key)) return true;
    return false;
}
QStringList markedLost(const QSettings& s) {  // inside the group
    return s.value(QString::fromLatin1(kUnconfirmedKey).section('/', -1)).toString().split('+', Qt::SkipEmptyParts);
}
void lose(StudioProviderPrefs& p, QLatin1StringView name) {
    if (!p.unconfirmed.contains(name)) p.unconfirmed << QString(name);
}
void loseEveryLimit(StudioProviderPrefs& p) {
    for (const QLatin1StringView name : {kLostRequests, kLostTokens, kLostCost}) lose(p, name);
}
}  // namespace

Result<std::optional<double>> parsePrice(const QString& text) {
    const QString t = text.trimmed();
    if (t.isEmpty()) return std::optional<double>{};
    bool ok = false;
    const double v = t.toDouble(&ok);
    if (!ok || !std::isfinite(v)) return Result<std::optional<double>>::fail("price.invalid", "the price is not a number");
    if (v < 0 || v > kMaxPricePerMTok) return Result<std::optional<double>>::fail("price.range", "the price must be between 0 and 1000000 per million tokens");
    return std::optional<double>(v);
}

Result<bool> validateStudioProviderPrefs(const StudioProviderPrefs& p) {
    if (p.transcriptRetentionDays < 0 || p.transcriptRetentionDays > 365) return Result<bool>::fail("prefs.retention", "retention must be 0 (off) to 365 days");
    if (p.budgetMaxRequests < 0 || p.budgetMaxRequests > kMaxStudioRequests) return Result<bool>::fail("prefs.requests", "the request limit must be 0 to 10000");
    if (p.budgetMaxTotalTokens < 0 || p.budgetMaxTotalTokens > kMaxStudioTokens) return Result<bool>::fail("prefs.tokens", "the token limit must be 0 to 1000000000");
    if (!std::isfinite(p.budgetMaxCost) || p.budgetMaxCost < 0 || p.budgetMaxCost > kMaxStudioCost) return Result<bool>::fail("prefs.cost", "the cost limit must be 0 to 1000000");
    if (!validCurrency(p.currency)) return Result<bool>::fail("prefs.currency", "the currency label must be 1 to 8 capital letters");
    if (!validPrice(p.inputPerMTok) || !validPrice(p.outputPerMTok) || !validPrice(p.cacheWritePerMTok) || !validPrice(p.cacheReadPerMTok)) return Result<bool>::fail("prefs.price", "prices must be between 0 and 1000000 per million tokens");
    if (!p.priceModel.isEmpty() && !validateModelId(p.priceModel).ok()) return Result<bool>::fail("prefs.model", "the price row's model id is not valid");
    return true;
}

StudioProviderPrefs loadStudioProviderPrefs(QSettings& s) {
    StudioProviderPrefs p;
    const bool damaged = s.status() != QSettings::NoError || settingsTextDamaged(s);
    const QStringList record = storedRecord(s);
    s.beginGroup(kGroup);
    p.unconfirmed = markedLost(s);
    if (damaged) {
        loseEveryLimit(p);
        lose(p, kLostPayload);
    }
    const bool known = damaged || !p.unconfirmed.isEmpty() || everStored(s) || record.contains(kStoredLimits);
    const auto version = s.contains("version") ? wholeNumber(s.value("version")) : std::optional<int>(kStudioPrefsVersion);
    if (!version || *version != kStudioPrefsVersion) {
        s.endGroup();
        loseEveryLimit(p);  // MG-4379: unknown layout: defaults, but no limit of it is known, and nothing is written
        lose(p, kLostPayload);
        p.inspectPayload = true;
        return p;
    }
    StudioProviderPrefs d;  // per-field fallback to defaults
    auto field = [&](auto apply) {
        StudioProviderPrefs trial = p;
        apply(trial);
        if (validateStudioProviderPrefs(trial).ok()) p = trial;
    };
    field([&](StudioProviderPrefs& t) { t.mockMode = s.value("mockMode", d.mockMode).toBool(); });
    field([&](StudioProviderPrefs& t) { t.priceModel = s.value("priceModel").toString().trimmed(); });
    field([&](StudioProviderPrefs& t) { t.inputPerMTok = storedPrice(s, "inputPerMTok"); });
    field([&](StudioProviderPrefs& t) { t.outputPerMTok = storedPrice(s, "outputPerMTok"); });
    field([&](StudioProviderPrefs& t) { t.cacheWritePerMTok = storedPrice(s, "cacheWritePerMTok"); });
    field([&](StudioProviderPrefs& t) { t.cacheReadPerMTok = storedPrice(s, "cacheReadPerMTok"); });
    field([&](StudioProviderPrefs& t) { t.currency = s.value("currency", d.currency).toString().trimmed(); });
    // MG-4379: a limit that is not there, or is no number in range, is lost and not "no limit".
    if (const auto n = storedNumber<int>(s.value("budgetMaxRequests"), kMaxStudioRequests)) p.budgetMaxRequests = *n;
    else if (known) lose(p, kLostRequests);
    if (const auto n = storedNumber<qint64>(s.value("budgetMaxTotalTokens"), kMaxStudioTokens)) p.budgetMaxTotalTokens = *n;
    else if (known) lose(p, kLostTokens);
    if (const auto n = storedNumber<double>(s.value("budgetMaxCost"), kMaxStudioCost)) p.budgetMaxCost = *n;
    else if (known) lose(p, kLostCost);
    field([&](StudioProviderPrefs& t) { t.transcriptRetentionDays = s.value("transcriptRetentionDays", 0).toInt(); });
    field([&](StudioProviderPrefs& t) { t.shareTitle = storedYesNo(s.value("shareTitle")).value_or(false); });
    field([&](StudioProviderPrefs& t) { t.shareTrackNames = storedYesNo(s.value("shareTrackNames")).value_or(false); });
    field([&](StudioProviderPrefs& t) { t.allowUnpricedBillable = storedYesNo(s.value("allowUnpricedBillable")).value_or(false); });
    p.paceFromHeaders = storedYesNo(s.value("paceFromHeaders")).value_or(false);  // MG-1369
    // MG-4379: "show the payload" is lost when its value makes no sense, or when its line is gone although a line that was added
    // later is there. Without that later line the settings may be older than the choice (before MG-487): off, as before.
    if (const auto on = storedYesNo(s.value("inspectPayload"))) p.inspectPayload = *on;
    else if (s.contains("inspectPayload") || s.contains("allowUnpricedBillable") || record.contains(kStoredPayload)) lose(p, kLostPayload);
    if (p.unconfirmed.contains(kLostPayload)) p.inspectPayload = true;
    s.endGroup();
    return p;
}

void recordStoredPrefs(QSettings& s) {
    const StudioProviderPrefs p = loadStudioProviderPrefs(s);
    QStringList there;
    if (s.contains("studio/version") && !p.limitLost()) there << kStoredLimits;
    if (s.contains("studio/inspectPayload") && !p.unconfirmed.contains(kLostPayload)) there << kStoredPayload;
    const QStringList keys = s.allKeys();
    if (std::any_of(keys.begin(), keys.end(), [](const QString& k) { return k.startsWith("backup/"); })) there << kStoredBackup;
    if (!there.isEmpty()) recordStored(s, there);
}

void saveStudioProviderPrefs(QSettings& s, const StudioProviderPrefs& p, bool writeRetention) {
    recordStored(s, {kStoredLimits, kStoredPayload});  // before the values themselves: a stop between the two reads strictly
    s.beginGroup(kGroup);
    s.setValue("version", kStudioPrefsVersion);
    s.setValue("mockMode", p.mockMode);
    s.setValue("priceModel", p.priceModel);
    auto price = [&](const char* key, const std::optional<double>& v) {
        if (v) s.setValue(key, QString::number(*v, 'g', 12));
        else s.remove(key);
    };
    price("inputPerMTok", p.inputPerMTok);
    price("outputPerMTok", p.outputPerMTok);
    price("cacheWritePerMTok", p.cacheWritePerMTok);
    price("cacheReadPerMTok", p.cacheReadPerMTok);
    s.setValue("currency", p.currency);
    // MG-4379: a limit nobody confirmed is not written as if it were the person's; it stays marked.
    if (!p.unconfirmed.contains(kLostRequests)) s.setValue("budgetMaxRequests", p.budgetMaxRequests);
    if (!p.unconfirmed.contains(kLostTokens)) s.setValue("budgetMaxTotalTokens", p.budgetMaxTotalTokens);
    if (!p.unconfirmed.contains(kLostCost)) s.setValue("budgetMaxCost", p.budgetMaxCost);
    QStringList lost = p.unconfirmed;
    lost.removeAll(kLostRetention);  // decided by what is stored: another window may have set the retention meanwhile (MG-4173)
    if (!writeRetention && markedLost(s).contains(kLostRetention)) lost << QString(kLostRetention);
    const QString mark = QString::fromLatin1(kUnconfirmedKey).section('/', -1);
    if (lost.isEmpty()) s.remove(mark);
    else s.setValue(mark, lost.join('+'));
    if (writeRetention) s.setValue("transcriptRetentionDays", p.transcriptRetentionDays);
    s.setValue("shareTitle", p.shareTitle);
    s.setValue("shareTrackNames", p.shareTrackNames);
    s.setValue("inspectPayload", p.inspectPayload);
    s.setValue("allowUnpricedBillable", p.allowUnpricedBillable);
    if (p.paceFromHeaders) s.setValue("paceFromHeaders", true);
    else s.remove("paceFromHeaders");
    s.endGroup();
    s.sync();
}

namespace {
std::optional<int> storedAnswer(QSettings& s, const char* key) {
    if (!s.contains(key)) return std::nullopt;
    const auto n = wholeNumber(s.value(key));
    return n && *n >= 0 && *n <= 365 ? n : std::nullopt;  // a damaged answer confirms or declines nothing
}
}  // namespace

QString StoredRetention::reason() const {
    switch (state) {
        case RetentionState::Stored: return {};
        case RetentionState::NotStored: return QStringLiteral("no retention is stored");
        case RetentionState::UnknownVersion: return QStringLiteral("the settings carry no known version");
        case RetentionState::Damaged: return QStringLiteral("the stored value is not a whole number of days");
        case RetentionState::OutOfRange: return QStringLiteral("the stored value is outside 0 to 365 days");
        case RetentionState::Unreadable: return QStringLiteral("the settings file cannot be read");
        case RetentionState::AfterDamage: return QStringLiteral("the settings file was damaged; set the retention again");
    }
    return {};
}

StoredRetention readStoredRetention(QSettings& s) {
    StoredRetention r;
    if (s.status() != QSettings::NoError) {
        r.state = RetentionState::Unreadable;
        return r;
    }
    if (settingsTextDamaged(s)) {
        r.state = RetentionState::Unreadable;
        return r;
    }
    s.beginGroup(kGroup);
    auto finish = [&](RetentionState st) {
        r.state = st;
        s.endGroup();
        return r;
    };
    if (markedLost(s).contains(kLostRetention)) return finish(RetentionState::AfterDamage);  // MG-4379
    if (!s.contains("transcriptRetentionDays") && !s.contains("version")) return finish(RetentionState::NotStored);
    const auto version = s.contains("version") ? wholeNumber(s.value("version")) : std::nullopt;
    if (!version || *version != kStudioPrefsVersion) return finish(RetentionState::UnknownVersion);
    if (!s.contains("transcriptRetentionDays")) return finish(RetentionState::NotStored);
    const auto days = wholeNumber(s.value("transcriptRetentionDays"));
    if (!days) return finish(RetentionState::Damaged);
    if (*days < 0 || *days > 365) return finish(RetentionState::OutOfRange);
    r.days = *days;
    r.confirmedDays = storedAnswer(s, "transcriptRetentionConfirmedDays");
    r.declinedDays = storedAnswer(s, "transcriptRetentionDeclinedDays");
    if (r.declinedDays) {
        const QDateTime at = QDateTime::fromString(s.value("transcriptRetentionDeclinedAt").toString().trimmed(), Qt::ISODateWithMs);
        if (at.isValid()) r.declinedAt = at.toUTC();
    }
    return finish(RetentionState::Stored);
}

void saveRetentionAnswer(QSettings& s, int days, bool agreed, const QDateTime& at) {
    s.beginGroup(kGroup);
    if (agreed) {
        s.setValue("transcriptRetentionConfirmedDays", days);
        s.remove("transcriptRetentionDeclinedDays");
        s.remove("transcriptRetentionDeclinedAt");
    } else {
        s.setValue("transcriptRetentionDeclinedDays", days);
        s.setValue("transcriptRetentionDeclinedAt", at.toUTC().toString(Qt::ISODateWithMs));
    }
    s.endGroup();
    s.sync();
}

mg::ai::PriceTable priceTableFor(const StudioProviderPrefs& p) {
    mg::ai::PriceTable t;
    if (p.priceModel.isEmpty() || (!p.inputPerMTok && !p.outputPerMTok)) return t;
    mg::ai::ModelPrice mp;
    mp.model = p.priceModel.toStdString();
    mp.inputPerMTok = p.inputPerMTok;
    mp.outputPerMTok = p.outputPerMTok;
    mp.cacheWritePerMTok = p.cacheWritePerMTok;
    mp.cacheReadPerMTok = p.cacheReadPerMTok;
    mp.currency = p.currency.toStdString();
    (void)t.set(mp);
    return t;
}

mg::ai::BudgetLimits budgetLimitsFor(const StudioProviderPrefs& p) {
    mg::ai::BudgetLimits l;
    l.maxRequests = p.budgetMaxRequests;
    l.maxTotalTokens = p.budgetMaxTotalTokens;
    l.maxCost = p.budgetMaxCost;
    l.paceFromHeaders = p.paceFromHeaders;  // MG-1369
    l.unconfirmed = lostLimitsText(p).toStdString();  // MG-4379
    return l;
}

bool StudioProviderPrefs::limitLost() const {
    return unconfirmed.contains(kLostRequests) || unconfirmed.contains(kLostTokens) || unconfirmed.contains(kLostCost);
}

QString lostLimitsText(const StudioProviderPrefs& p) {
    QStringList names;
    if (p.unconfirmed.contains(kLostRequests)) names << QStringLiteral("the request limit");
    if (p.unconfirmed.contains(kLostTokens)) names << QStringLiteral("the token limit");
    if (p.unconfirmed.contains(kLostCost)) names << QStringLiteral("the cost limit");
    return names.join(QStringLiteral(", "));
}

mg::ai::BudgetLimits studioChainLimits(const StudioProviderPrefs& p, const std::optional<mg::ai::BudgetLimits>& derived) {
    mg::ai::BudgetLimits l = budgetLimitsFor(p);
    if (derived) l = mg::ai::stricterLimits(l, *derived);
    // MG-4735: which of the two pages set the limit that holds.
    const std::string studio = "the Provider studio (Cost and budget)", page = "AI settings (Provider parameters)";
    l.requestsPlace = l.maxRequests == p.budgetMaxRequests ? studio : page;
    l.totalTokensPlace = l.maxTotalTokens == p.budgetMaxTotalTokens ? studio : page;
    l.costPlace = studio;
    l.maxRateLimitRetries = 0;  // a request that left the computer is never sent again by itself (MG-585)
    return l;
}

QString worstCaseCostText(const StudioProviderPrefs& p, const QString& model, int maxOutputTokens) {
    mg::ai::CostEstimate c;
    if (model.trimmed().isEmpty()) c.reason = "no model selected";
    else if (p.priceModel != model.trimmed()) c.reason = "no price entered for model " + model.trimmed().toStdString();
    else if (!p.outputPerMTok) c.reason = "no output price entered";
    else {
        c.known = true;
        c.amount = static_cast<double>(std::max(0, maxOutputTokens)) * *p.outputPerMTok / 1e6;
        c.currency = p.currency.toStdString();
        c.reason = "preflight estimate of the output side from your prices and max_tokens, not a provider count";
    }
    return QString::fromStdString(mg::ai::formatCost(c));
}

}  // namespace mg::qt
