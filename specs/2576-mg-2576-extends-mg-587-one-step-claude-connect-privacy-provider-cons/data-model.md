# Data model: MG-2576

## SavedConnection (input)
- `model` (string): saved model id; empty = no saved model.
- `pinned` (bool): the person pinned it.
- `keptModels` (list of MG-587 `ListedClaudeModel`): kept with the settings at the last connect; `hasKeptList` false when
  absent (settings from before this feature). Each entry also keeps `retires_at` as given (at most 64 characters).

## ReopenCheck (output)
- `state`: `old_route` | `current` | `retired_offer` | `retired_no_offer`.
- `announcement` (string): empty unless retired (clarified wording).
- `requestsSent` (int): always 0.
- `offeredModel` (string): newest non-retired Opus of the kept list, or empty.

## ReopenAnswer → SavedConnection
- accept: `model` = offered, `pinned` kept as it was (a pinned model stays pinned to the new choice).
- decline: unchanged.

## NextStepModel
- `allowed` (bool), `model` (string), `reason` (`connect.saved_model_retired` when held).

## ConnectFlow
- `entry`: `file_connect_ai` | `settings_ai_section`.
- `steps`: ordered names: `consent_statement`, [`local_offer`], `connect`.
- `localOffer`: model and host, only when the detected host is loopback.
