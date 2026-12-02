#pragma once
// Automatic provider parameters, service layer (MG-588). Persists, per provider kind (claude | local), the person's
// overrides, the derived snapshot and the model metadata in the per-user settings under providers/parameters/<kind>/
// (JSON text, version 1; never a secret), and writes the derived values into the provider settings (MG-172/178): output
// limit per request, timeout, requests per session, the Claude effort and, for local models, the context length and
// capability flags. Used by the one-step Claude connect (MG-587) and by local model detection (MG-589). Nothing here
// contacts a provider; parameters are re-derived from the saved metadata.
#include <QString>
#include <QStringList>
#include <memory>
#include <optional>

#include "midigenesis/ai/model_parameters.h"
#include "midigenesis/core/result.h"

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
    Result<mg::ai::DerivedParameters> reset(mg::ai::ProviderKind k);  // clear overrides, derive again, apply
    mg::ai::ParameterOverrides overrides(mg::ai::ProviderKind k) const;  // malformed -> none
    std::optional<mg::ai::ModelMetadata> metadata(mg::ai::ProviderKind k) const;
    std::optional<mg::ai::DerivedParameters> current(mg::ai::ProviderKind k) const;  // re-derived from saved metadata + overrides
    QString settingsFile() const { return settingsFile_; }

private:
    std::unique_ptr<QSettings> open() const;
    Status save(const mg::ai::ModelMetadata& m, const mg::ai::ParameterOverrides& o, const mg::ai::DerivedParameters& p);
    QString settingsFile_;
};

}  // namespace mg::qt
