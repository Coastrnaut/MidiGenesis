# Data model: MG-2022

| Entity | Fields |
|--------|--------|
| NoNetworkLaunch | required (Linux/macOS true), supported, mechanism ("seccomp", "sandbox-exec", "none"), program, args, childHook, why |
| WorkerLimits | + noNetwork (default false) |
| WorkerInfo | + networkIsolated (default false) |
