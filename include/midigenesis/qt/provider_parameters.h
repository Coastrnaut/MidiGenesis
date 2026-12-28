#pragma once
// Automatic provider parameters, service layer (MG-588). Persists, per provider kind (claude | local), the person's
// overrides, the derived snapshot and the model metadata in the per-user settings under providers/parameters/<kind>/
// (JSON text, version 1; never a secret), and writes the derived values into the provider settings (MG-172/178): output
// limit per request, timeout, requests per session, the Claude effort and, for local models, the context length and
// capability flags. Used by the one-step Claude connect (MG-587) and by local model detection (MG-589). Nothing here
// contacts a provider; parameters are re-derived from the saved metadata.
#include <QString>
#include <QStringList>
#include <functional>
#include <memory>
#include <optional>

#include "midigenesis/ai/model_parameters.h"
#include "midigenesis/core/result.h"
#include "midigenesis/workspace/utc_time.h"

class QSettings;

namespace mg::qt {

QString parameterKindKey(mg::ai::ProviderKind k);  // claude | local

class ProviderParameterStore {
public:
    explicit ProviderParameterStore(QString settingsFile = {});  // empty: the per-user default settings (as the studio)
    struct Outcome {
        mg::ai::DerivedParameters params;
        QStringList notices;  // overrides dropped because they are invalid for this model
    };
    // Derive for this model with the saved overrides of its kind (invalid ones dropped with a notice), save metadata,
    // overrides and snapshot, and write the values into the provider settings.
    Result<Outcome> deriveAndApply(const mg::ai::ModelMetadata& m);
    // Validate against the saved metadata of the kind; on success save and apply. On failure nothing changes.
    Result<mg::ai::DerivedParameters> applyOverrides(mg::ai::ProviderKind k, const mg::ai::ParameterOverrides& o);
    // MG-4318: as above for the parameters in `edited` only (one set to its automatic value becomes automatic). The other saved
    // parameters stay, and so does a provider limit that was changed elsewhere, unless it does not fit a context length set now.
    Result<mg::ai::DerivedParameters> applyChanges(mg::ai::ProviderKind k, const mg::ai::ParameterOverrides& edited);
    Result<mg::ai::DerivedParameters> reset(mg::ai::ProviderKind k);  // clear overrides, derive again, apply
    mg::ai::ParameterOverrides overrides(mg::ai::ProviderKind k) const;  // malformed -> none
    std::optional<mg::ai::ModelMetadata> metadata(mg::ai::ProviderKind k) const;
    std::optional<mg::ai::DerivedParameters> current(mg::ai::ProviderKind k) const;  // re-derived from saved metadata + overrides
    QString settingsFile() const { return settingsFile_; }

private:
    std::unique_ptr<QSettings> open() const;
    struct Change {  // MG-4318: what was in effect before, and the parameters the person edited
        mg::ai::DerivedParameters before;
        mg::ai::ParameterOverrides edited;
    };
    Status save(const mg::ai::ModelMetadata& m, const mg::ai::ParameterOverrides& o, const mg::ai::DerivedParameters& p,
                const Change* change = nullptr);  // null: every limit is written
    QString settingsFile_;
};

// MG-4735: said beside the limits on both pages. MG-4650 (ruling 480): with the settings file, it names the start of the song's
// count for a model paid per request.
QString limitScopeText(const QString& settingsFile);

// MG-4650 (FR-014, ruling 480): the start of the song's count for one way, kept in a small text file beside the person's settings
// (songCountFile) with the limits it belongs to ("<limits>": requests, tokens and cost that hold). Read at every check:
// - no file, no line for the way, or other limits on the line: now is written and returned (a deleted file makes room once);
// - a line written by Start a new count ("-" for the limits) is taken with its own moment;
// - a file that can't be read or a line that can't be parsed: the cause, never "now".
QString songCountFile(const QString& settingsFile);
QString songCountLimits(const mg::ai::BudgetLimits& l, std::int64_t costMicros);
Result<std::optional<mg::ws::UtcTime>> songCountFrom(const QString& settingsFile, mg::ai::ProviderKind k, const QString& limits);
// Start a new count (the person's button beside the limits): both ways count from now, and every listener of this program (the
// windows' own counts) starts again too. Opening or closing a page never calls it.
Status startNewSongCount(const QString& settingsFile);
// Held while the listener should hear Start a new count; dropping the handle stops it. Called on the button's thread.
std::shared_ptr<void> listenForNewSongCount(std::function<void()> listener);
// "28 Dec 2026 09:00 UTC" for the way's kept moment; empty when none is kept yet; the cause when it can't be read.
QString songCountSinceText(const QString& settingsFile, mg::ai::ProviderKind k);
// MG-4735: the requests and tokens per session of the parameters page for this kind, for studioChainLimits (none: no model).
std::optional<mg::ai::BudgetLimits> parameterLimits(const QString& settingsFile, mg::ai::ProviderKind k);
// MG-4735: those of both kinds as one text; a connection that was built with another text is not used again.
QString parameterLimitsKey(const QString& settingsFile);

}  // namespace mg::qt
