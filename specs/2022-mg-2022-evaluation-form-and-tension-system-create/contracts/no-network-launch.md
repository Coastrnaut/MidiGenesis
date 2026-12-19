# Contract: no-network launch (MG-2022)

```text
namespace mg::platform {
struct NoNetworkLaunch { bool required, supported, childHook; std::string mechanism, program, why; std::vector<std::string> args; };
NoNetworkLaunch noNetworkLaunch(const std::string& program, const std::vector<std::string>& args);
bool denyNetworkInThisProcess();   // async-signal-safe; Linux only does work, others return false
}
```

WorkerHost::start with limits.noNetwork:
- supported: start L.program with L.args (child hook on Linux); info.networkIsolated = true.
- !supported && required: fail `worker.isolation` ("extension refused: network isolation unavailable: <why>").
- !supported && !required (Windows): start unchanged; networkIsolated = false.

ExtensionHost: enable() passes noNetwork; `bool networkIsolated(const QString& id) const`.
Test `platform.extension_isolation` prints `extension_isolation_check: OK`.
