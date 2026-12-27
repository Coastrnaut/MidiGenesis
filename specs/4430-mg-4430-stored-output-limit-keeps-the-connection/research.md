# Research: MG-4430

## R1 Where the values are lost

- Decision: repair the save, the read and the request's connection together.
- Rationale: `src/qt/providersettings.cpp` replaces the whole group in `saveProviderSettings`, in `loadProviderSettings` and in
  `localConfigFrom`. Repairing only the save would still show the first values, and the next save would store them.
- Alternatives: guard each caller as `ModelManager::readStored` does. Rejected: a second program has no such guard; that is this fault.

## R2 What happens to a request

- Decision: nothing new. `OpenAiCompatibleProvider::send` (src/qt/llm.cpp) refuses before sending when the estimated input and the output limit
  are larger than the context length, and names the numbers. It needs the stored context length, which it now gets.
- Alternatives: stop every request while the numbers do not fit. Rejected: many requests ask for less than the limit.

## R3 Who relied on the reset

| Place | Today | With this feature |
|---|---|---|
| `AiAccountService::updateLocalConnection` | the reset made the check pass | checks only a context length that changes |
| `ProviderParameterStore::save` | lowers a limit that does not fit at every Apply | only when this Apply changed the context length |
| `AiSettingsPage::useDetectedModel` | takes the limit of the detected model when the stored one does not fit | the same |
| `ModelManager::readStored` | brings the values back while a number is typed | not needed any more; removed |
| `applyLocalOffer`, `removeLocalConnection` | set all values | the same |

## R4 The note in the panel

- Decision: the status line of the Models panel, instead of "Ready", and only when nothing else stops requests.
- Rationale: the line is read there today, by a screen reader too. The line "Declared capabilities" is about the model, not about a problem.

## R5 The parallel branch integ/gate-2

It adds two switches (MG-1254) beside the changed lines in the read and the save. Taking both sides joins them: the new switches are part of the
same group and are kept in the same way.
