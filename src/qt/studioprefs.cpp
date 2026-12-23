// MG-292 provider studio preferences (settings group studio/, version 1, no secrets).
#include "midigenesis/qt/studioprefs.h"

#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <cmath>

#include "midigenesis/qt/providersettings.h"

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
    s.beginGroup(kGroup);
    const int version = s.value("version", kStudioPrefsVersion).toInt();
    if (version > kStudioPrefsVersion || version < 1) {
        s.endGroup();
        return p;  // unknown layout: defaults, nothing written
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
    field([&](StudioProviderPrefs& t) { t.budgetMaxRequests = s.value("budgetMaxRequests", 0).toInt(); });
    field([&](StudioProviderPrefs& t) { t.budgetMaxTotalTokens = s.value("budgetMaxTotalTokens", 0).toLongLong(); });
    field([&](StudioProviderPrefs& t) {
        bool ok = false;
        const double v = s.value("budgetMaxCost", 0).toDouble(&ok);
        t.budgetMaxCost = ok ? v : -1;
    });
    field([&](StudioProviderPrefs& t) { t.transcriptRetentionDays = s.value("transcriptRetentionDays", 0).toInt(); });
    field([&](StudioProviderPrefs& t) { t.shareTitle = s.value("shareTitle", false).toBool(); });
    field([&](StudioProviderPrefs& t) { t.shareTrackNames = s.value("shareTrackNames", false).toBool(); });
    field([&](StudioProviderPrefs& t) { t.inspectPayload = s.value("inspectPayload", false).toBool(); });
    field([&](StudioProviderPrefs& t) { t.allowUnpricedBillable = s.value("allowUnpricedBillable", false).toBool(); });
    s.endGroup();
    return p;
}

void saveStudioProviderPrefs(QSettings& s, const StudioProviderPrefs& p, bool writeRetention) {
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
    s.setValue("budgetMaxRequests", p.budgetMaxRequests);
    s.setValue("budgetMaxTotalTokens", p.budgetMaxTotalTokens);
    s.setValue("budgetMaxCost", p.budgetMaxCost);
    if (writeRetention) s.setValue("transcriptRetentionDays", p.transcriptRetentionDays);
    s.setValue("shareTitle", p.shareTitle);
    s.setValue("shareTrackNames", p.shareTrackNames);
    s.setValue("inspectPayload", p.inspectPayload);
    s.setValue("allowUnpricedBillable", p.allowUnpricedBillable);
    s.endGroup();
    s.sync();
}

namespace {
// A whole number written as text (an INI file) or as a number (the registry); nothing else.
std::optional<int> wholeNumber(const QVariant& v) {
    bool ok = false;
    const QString t = v.toString().trimmed();
    const int n = t.toInt(&ok, 10);
    if (!ok || t.isEmpty()) return std::nullopt;
    return n;
}
std::optional<int> storedAnswer(QSettings& s, const char* key) {
    if (!s.contains(key)) return std::nullopt;
    const auto n = wholeNumber(s.value(key));
    return n && *n >= 0 && *n <= 365 ? n : std::nullopt;  // a damaged answer confirms or declines nothing
}
// Are the settings a text file (an INI file; on Linux also the per-user settings)? Not the registry and not a property list.
bool keptAsText(const QSettings& s) {
#if defined(Q_OS_UNIX) && !defined(Q_OS_DARWIN)
    return s.format() == QSettings::IniFormat || s.format() == QSettings::NativeFormat;
#else
    return s.format() == QSettings::IniFormat;
#endif
}
// Qt tells only the first QSettings that reads a damaged file. Every later one in the program gets the entries Qt kept from
// it and the status NoError. So the lines are looked at here, by Qt's rule: a section has its "]", an entry has its "=".
bool everyLineReads(const QString& fileName) {
    QFile f(fileName);
    if (!f.open(QIODevice::ReadOnly)) return false;
    QByteArray text = f.readAll();
    if (text.startsWith("\xEF\xBB\xBF")) text.remove(0, 3);
    const auto lines = text.split('\n');
    for (const QByteArray& raw : lines) {
        const QByteArray line = raw.trimmed();
        if (line.isEmpty() || line.startsWith(';')) continue;
        if (!line.contains(line.startsWith('[') ? ']' : '=')) return false;
    }
    return true;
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
    }
    return {};
}

StoredRetention readStoredRetention(QSettings& s) {
    StoredRetention r;
    if (s.status() != QSettings::NoError) {
        r.state = RetentionState::Unreadable;
        return r;
    }
    const QFileInfo file(s.fileName());
    if (keptAsText(s) && file.exists() && (!file.isFile() || !everyLineReads(s.fileName()))) {
        r.state = RetentionState::Unreadable;  // a folder, a file that cannot be opened, or a damaged file in place of the settings
        return r;
    }
    s.beginGroup(kGroup);
    auto finish = [&](RetentionState st) {
        r.state = st;
        s.endGroup();
        return r;
    };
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
    return l;
}

mg::ai::BudgetLimits studioChainLimits(const StudioProviderPrefs& p, const std::optional<mg::ai::BudgetLimits>& derived) {
    mg::ai::BudgetLimits l = budgetLimitsFor(p);
    if (derived) l = mg::ai::stricterLimits(l, *derived);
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
