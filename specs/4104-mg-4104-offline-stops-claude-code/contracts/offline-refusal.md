# Contract: Claude Code offline refusal (MG-4104)

- `std::optional<Error> mg::qt::offlineRefusal(const std::function<bool()>& offline)`: empty when `offline` is unset or false;
  otherwise `{"net.offline", "networking is off (offline mode), so Claude Code was not started and nothing was sent; to use it
  again choose Local only or Approved remote in Models > Network mode (changing a host or LAN server there also stores the
  mode shown)"}`.
- `CliStudioRoute::prepare` returns it before any other check; `CliStudioRoute::send` returns it as the decision before any
  program starts; the factory arm and resolvers fail with it.
- `CliStudioRoute::setOfflineCheck(f)`, `offlineCheck()`, `offlineChosen()`.
