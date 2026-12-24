#pragma once
// Automatic provider parameters, service layer (MG-588). Persists, per provider kind (claude | local), the person's
// overrides, the derived snapshot and the model metadata in the per-user settings under providers/parameters/<kind>/
// (JSON text, version 1; never a secret), and writes the derived values into the provider settings (MG-172/178): output
// limit per request, timeout, requests per session, the Claude effort and, for local models, the context length and
// capability flags. Used by the one-step Claude connect (MG-587) and by local model detection (MG-589). Nothing here
// contacts a provider; parameters are re-derived from the saved metadata.
#include <QString>
#include <QStringList>
#include <cstdint>
#include <memory>
#include <optional>

#include "midigenesis/ai/model_parameters.h"
#include "midigenesis/core/result.h"

class QSettings;

namespace mg::qt {

QString parameterKindKey(mg::ai::ProviderKind k);  // claude | local

// MG-4354: the limits of the AI that is chosen; a negative number is not known. `known`: a model was connected before, so that
// also a value as the program is delivered counts as a limit that held.
struct LimitsInUse {
    std::int64_t output = -1, timeout = -1, requests = -1, tokens = -1;
    bool known = false;
};
QStringList changedLimitLines(const LimitsInUse& before, const LimitsInUse& now);  // "Requests per session: 3 before, 50 now."

class ProviderParameterStore {
public:
    explicit ProviderParameterStore(QString settingsFile = {});  // empty: the per-user default settings (as the studio)
    struct Outcome {
        mg::ai::DerivedParameters params;
        QStringList notices;  // overrides dropped because they are invalid for this model
        QStringList changedLimits;  // MG-4354: one line for each limit that is another one now, with the old and the new value
    };
    // Derive for this model with the saved overrides of its kind (invalid ones dropped with a notice), save metadata,
    // overrides and snapshot, and write the values into the provider settings.
    // MG-4354: `earlier`, the limits before the connection, where the caller has already written the model's own over them.
    Result<Outcome> deriveAndApply(const mg::ai::ModelMetadata& m, const LimitsInUse* earlier = nullptr);
    LimitsInUse limitsInUse(mg::ai::ProviderKind tokensOf) const;  // MG-4354
    // Validate against the saved metadata of the kind; on success save and apply. On failure nothing changes.
    Result<mg::ai::DerivedParameters> applyOverrides(mg::ai::ProviderKind k, const mg::ai::ParameterOverrides& o);
    // MG-4318: as above for the parameters in `edited` only (one set to its automatic value becomes automatic). The other saved
    // parameters stay, and so does a provider limit that was changed elsewhere, unless it does not fit a context length set now.
    Result<mg::ai::DerivedParameters> applyChanges(mg::ai::ProviderKind k, const mg::ai::ParameterOverrides& edited);
    Result<mg::ai::DerivedParameters> reset(mg::ai::ProviderKind k);  // clear overrides, derive again, apply
    mg::ai::ParameterOverrides overrides(mg::ai::ProviderKind k) const;  // malformed -> none
    std::optional<mg::ai::ModelMetadata> metadata(mg::ai::ProviderKind k) const;
    std::optional<mg::ai::DerivedParameters> current(mg::ai::ProviderKind k) const;  // re-derived from saved metadata + overrides
    // MG-4354: the output limit that requests of this kind use now; 0 = no model is known.
    int outputLimitInUse(mg::ai::ProviderKind k) const;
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

// MG-4354: every limit that holds now for requests to this kind of AI: the stricter of the Provider studio, the parameters page
// and, while this kind is the chosen one, the Models panel. Read from the settings file by each call, on any thread.
mg::ai::LiveLimits storedLimits(mg::ai::ProviderKind k, const QString& settingsFile);
mg::ai::LiveLimitsSource storedLimitsSource(mg::ai::ProviderKind k, const QString& settingsFile);

}  // namespace mg::qt
