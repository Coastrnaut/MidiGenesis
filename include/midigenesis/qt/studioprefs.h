#pragma once
// Provider studio preferences (MG-292): the user's price row (blank = unknown; no prices are shipped, S074), the
// session budget limits (MG-176), transcript retention (off by default, MG-179), what may be shared with a provider
// and the studio-only mock mode. Stored per user in QSettings group studio/ with a version marker. Never stores keys,
// tokens, prompts or e-mail addresses. Invalid stored values load as defaults; a future version loads all defaults.
#include <QDateTime>
#include <QLatin1StringView>
#include <QSettings>
#include <QString>
#include <QStringList>
#include <optional>

#include "midigenesis/ai/budget.h"
#include "midigenesis/core/result.h"

namespace mg::qt {

inline constexpr int kStudioPrefsVersion = 1;
inline constexpr double kMaxPricePerMTok = 1e6;
inline constexpr int kMaxStudioRequests = 10000;
inline constexpr qint64 kMaxStudioTokens = 1000000000;
inline constexpr double kMaxStudioCost = 1e6;

struct StudioProviderPrefs {
    int version = kStudioPrefsVersion;
    bool mockMode = false;                 // studio demo mode; the persisted provider choice stays Offline
    QString priceModel;                    // model id the price row applies to ("" = none)
    std::optional<double> inputPerMTok;    // per million tokens; unset = unknown
    std::optional<double> outputPerMTok;
    std::optional<double> cacheWritePerMTok;  // MG-1330: needed only with prompt caching; unset = unknown, never 0
    std::optional<double> cacheReadPerMTok;
    QString currency = "USD";              // label only, 1..8 characters A-Z
    int budgetMaxRequests = 0;             // 0 = unlimited, 0..10000
    qint64 budgetMaxTotalTokens = 0;       // 0 = unlimited, 0..1e9
    double budgetMaxCost = 0;              // 0 = unlimited, 0..1e6 in `currency` (needs known prices)
    int transcriptRetentionDays = 0;       // 0 = off (default), 1..365
    bool shareTitle = false;
    bool shareTrackNames = false;
    bool inspectPayload = false;           // MG-487: show the exact payload and approve it before each studio request
    // RP-179 C12-R1: the person's explicit, recorded approval to send to a billable model that has no price (cost then
    // unknown, never zero). Off by default: without a price such a request is refused with budget.price_missing.
    bool allowUnpricedBillable = false;
    bool paceFromHeaders = false;  // MG-1369: "Wait as long as the provider asks"; stored only when on
    // MG-4379: what was stored and is lost or makes no sense: names of kLost... below. A limit in this list is unknown, not "no
    // limit"; the payload choice in it is shown as on. The person's confirmation takes a name out.
    QStringList unconfirmed;
    bool limitLost() const;
};
inline constexpr QLatin1StringView kLostRequests{"requests"};
inline constexpr QLatin1StringView kLostTokens{"tokens"};
inline constexpr QLatin1StringView kLostCost{"cost"};
inline constexpr QLatin1StringView kLostPayload{"payload"};
inline constexpr QLatin1StringView kLostRetention{"retention"};
// "the request limit, the token limit"; empty when every limit is known.
QString lostLimitsText(const StudioProviderPrefs& p);

// Blank -> unknown (nullopt). Codes: price.invalid (not a finite number), price.range (< 0 or > 1e6).
Result<std::optional<double>> parsePrice(const QString& text);
// Codes: prefs.retention, prefs.requests, prefs.tokens, prefs.cost, prefs.currency, prefs.price, prefs.model.
Result<bool> validateStudioProviderPrefs(const StudioProviderPrefs& p);

// MG-4379: when anything of the group was ever stored (its version, one of its other lines, or a damaged file), a limit whose
// line is gone, or holds no number in range, is lost (`unconfirmed`), and so are all three when the version makes no sense or
// is newer. Settings of an earlier build need no mark: they are complete when the lines of their version are there. Nothing
// stored at all is a new installation: no limit, as before.
StudioProviderPrefs loadStudioProviderPrefs(QSettings& s);
// A limit that is still in `unconfirmed` is not written, and stays marked as lost.
// Never writes secrets. MG-4173: writeRetention false keeps the stored transcript retention as it is (another window may
// have changed it); the person's confirm and decline answers (saveRetentionAnswer) are never touched here.
void saveStudioProviderPrefs(QSettings& s, const StudioProviderPrefs& p, bool writeRetention = true);
// MG-4379: at a normal close, records that the limits, the payload choice and the backup settings that are there were stored
// (usersettings.h, storedRecord), for settings of an earlier version.
void recordStoredPrefs(QSettings& s);

// MG-4173: the transcript retention exactly as stored, for deleting. loadStudioProviderPrefs falls back to 0 ("off") for
// anything it cannot use, and 0 deletes every transcript; expiry therefore reads with readStoredRetention and deletes
// only when stored() is true: the file was read without error, a known version is stored, and the retention key holds
// a whole number of days in 0..365.
// MG-4379: AfterDamage = the settings file was damaged and written anew; the person has not set the retention again.
enum class RetentionState { Stored, NotStored, UnknownVersion, Damaged, OutOfRange, Unreadable, AfterDamage };
struct StoredRetention {
    RetentionState state = RetentionState::NotStored;
    int days = 0;                      // only when stored()
    std::optional<int> confirmedDays;  // the setting under which the person agreed that transcripts are deleted
    std::optional<int> declinedDays;   // the setting for which the person said no; not asked again for it
    // When the person said no (UTC). Only the entries the question named are held back: those dated at or before
    // declinedAt minus declinedDays. nullopt while declinedDays is set = the time cannot be read: delete nothing.
    std::optional<QDateTime> declinedAt;
    bool stored() const { return state == RetentionState::Stored; }
    QString reason() const;            // person-facing; empty when stored()
};
StoredRetention readStoredRetention(QSettings& s);
// Records the person's answer for `days`: yes confirms it and clears an earlier no; no is kept for that setting only,
// with its time `at`.
void saveRetentionAnswer(QSettings& s, int days, bool agreed, const QDateTime& at = {});

mg::ai::PriceTable priceTableFor(const StudioProviderPrefs& p);   // empty unless a model and a price are set
mg::ai::BudgetLimits budgetLimitsFor(const StudioProviderPrefs& p);
// MG-833 (RP-178 F5-04): the limits of a studio AI chain (composer session, AI song flow): the stricter of each Provider
// Studio limit and the optional derived limit (0 = unlimited), with no automatic rate-limit retry (no resend).
mg::ai::BudgetLimits studioChainLimits(const StudioProviderPrefs& p, const std::optional<mg::ai::BudgetLimits>& derived = std::nullopt);
// Preflight estimate of the output cost of one request (maxOutputTokens at the output price), e.g.
// "0.015000 USD (preflight estimate of the output side from your prices and max_tokens, not a provider count)", or
// "unknown (<reason>)". Input cost is not included because the input size is only known when a request is built. An
// estimate (RP-179 C12-R1): recorded spend uses the usage the provider reports.
QString worstCaseCostText(const StudioProviderPrefs& p, const QString& model, int maxOutputTokens);

}  // namespace mg::qt
