# Data model: MG-4105

- Run network key: `networkSettingsKey()` of the Models panel settings when a run took its provider; empty when the run is offline or
  uses the AI song flow's provider. Cleared at the next choice of provider and after one cancel.
- Retired route: a flag on one ApiVerbRoute; final. Refusal `route.api.retired`, outcome `refused`, providerCalled false.
