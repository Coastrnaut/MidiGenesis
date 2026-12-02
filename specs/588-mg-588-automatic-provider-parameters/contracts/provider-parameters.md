# Contract: shared parameter derivation (for MG-589/590)

## Core (`midigenesis/ai/model_parameters.h`, `mg::ai`, Qt-free)

```cpp
ModelMetadata metadataFromListedModel(const ListedClaudeModel& m);
ModelMetadata metadataFromLocalModel(std::string_view id, std::int64_t contextTokens,
                                     std::optional<bool> toolUse = {}, std::optional<bool> structuredOutput = {});
Result<DerivedParameters> deriveParameters(const ModelMetadata& m, const ParameterOverrides& o = {});
BudgetLimits budgetLimitsFrom(const DerivedParameters& p);
std::vector<ParameterRow> describeParameters(const DerivedParameters& p);
Json overridesToJson(const ParameterOverrides&); Result<ParameterOverrides> overridesFromJson(const Json&);
Json derivedToJson(const DerivedParameters&); Json metadataToJson(const ModelMetadata&); Result<ModelMetadata> metadataFromJson(const Json&);
```

## Service (`midigenesis/qt/provider_parameters.h`, `mg::qt`)

```cpp
class ProviderParameterStore {
  explicit ProviderParameterStore(QString settingsFile = {});             // empty: per-user QSettings
  struct Outcome { mg::ai::DerivedParameters params; QStringList notices; };
  Result<Outcome> deriveAndApply(const mg::ai::ModelMetadata& m);           // connect / detect
  Result<mg::ai::DerivedParameters> applyOverrides(mg::ai::ProviderKind k, const mg::ai::ParameterOverrides& o);
  Result<mg::ai::DerivedParameters> reset(mg::ai::ProviderKind k);
  mg::ai::ParameterOverrides overrides(mg::ai::ProviderKind k) const;
  std::optional<mg::ai::ModelMetadata> metadata(mg::ai::ProviderKind k) const;
  std::optional<mg::ai::DerivedParameters> current(mg::ai::ProviderKind k) const;  // re-derived from saved metadata
};
```

## GUI (`src/gui/provider_parameters_panel.h`, `mg::gui`)

```cpp
class ProviderParametersPanel : public QWidget {
  ProviderParametersPanel(std::shared_ptr<qt::ProviderParameterStore> store, mg::ai::ProviderKind kind, QWidget* parent = nullptr);
  void refresh();                 // reload from the store
  bool apply();                   // = Apply button; false + message on an invalid override
  void resetToAutomatic();        // = Reset button
  QString message() const;
signals: void applied();
};
```

Object names: `paramsRow_<key>` (value label), `paramsSource_<key>`, editors `paramsEdit_<key>`, `paramsApply`,
`paramsReset`, `paramsMessage`.
