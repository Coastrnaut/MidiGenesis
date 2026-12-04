# MG-399 Dock consolidation: research notes

Round 3 research note (one file per feature). New source S723 is registered in docs/lab/engineering/research/sources.json and
docs/lab/engineering/research/source-register.md (read live on 2026-12-01, read-only page fetch). S383 (Qt layout state identified by
object name) was registered earlier. Claims are paraphrased. Nothing was downloaded or committed.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S723 | NN/g, Maintain Consistency and Adhere to Standards (Krause, 2021) | Internal Consistency; The Impact of Consistency | The same task should be done the same way throughout a product; consistency meets expectations and lowers learning cost. | One provider panel and one AI composer panel, reusing the existing widgets, remove two ways of doing the same account and key-file tasks without removing a capability. | Keep four overlapping docks; rewrite one new provider panel. | `core.shell_consolidation`, `test_dock_consolidation` |

## Source review of the duplicates (2026-12-01)

The MG-309 capability map flagged 7 Models controls as aliases of Provider studio controls. Reading the code:

| Models control | Provider studio control | Finding | Decision |
|---|---|---|---|
| `claudeAccounts`, `switchAccount` | `studioAccounts`, `studioSwitchAccount` | `ProviderStudio::switchAccount` calls `ModelManager::switchAccount`; both lists show the ModelManager's account pool | hidden in studio2 (parity test) |
| `keyFilePath`, `loadKeyFile` | `studioKeyFilePath`, `studioLoadKeyFile` | `ProviderStudio::loadKeyFile` calls `ModelManager::loadKeyFile`; both show `ProviderSettings::keyFilePath` | hidden in studio2 (parity test) |
| `providerMaxRequests` | `studioMaxRequests` | provider request limit per session (used by the consent check of Compose with provider) vs the Provider studio session budget | kept, distinct names |
| `providerMaxTokens` | `studioMaxTokens` | maximum output tokens per request vs session token budget | kept, distinct names |
| `providerStatus` | `studioStatus` | configured provider gate status vs mode summary | kept |

## Design summary

In the Studio 2.0 shell the existing Models and Provider studio widgets move into one "AI providers" dock (tabs Setup
and Provider studio) and the Composer session and Composer workbench widgets into one "AI composer" dock (tabs Session
and Workbench). The old docks stay as objects with a placeholder label naming the new place and are never shown in
that shell; View > Panels commands, View > Composer workbench and `MainWindow::showPanel` requests for them open the
merged dock on the matching tab. The studio2 layout catalog lists the merged docks instead of the four old ones and its
version changes (saved studio2 arrangements fall back to the defaults). The classic window is unchanged.

## Limits

Automated evidence only. Moving widgets keeps their state and connections (Qt reparenting); no usability claim.
