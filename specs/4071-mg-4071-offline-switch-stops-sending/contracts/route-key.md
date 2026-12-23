# Contract: route key and network change (MG-4071)

- `QString mg::gui::networkSettingsKey(const qt::NetworkSettings&)`: equal for equal settings; differs when the mode, any
  approved host or port, or any approved LAN server or port differs.
- `StudioAiConnection::build()` reuses a kept chain only when the whole route key, network key included, is equal.
- `StudioAiConnection::networkSettingsChanged()` (slot, connected to `ModelManager::providerChanged`): stored network key
  equal to the last seen -> nothing; otherwise cancel `chain_`, `verbChain_`, `verbApiRoute_`, then `configurationChanged()`.
- `verbApiRoute()` returns null for a session built with another network key; `buildVerbApiRoute()` replaces it.
- Refusal seen by the person after Offline: the adapter's `net.offline` ("networking is off (offline mode) ...").
