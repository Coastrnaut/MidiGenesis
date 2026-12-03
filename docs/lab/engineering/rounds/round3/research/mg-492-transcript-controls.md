# MG-492 Transcript controls: research notes

Round 3 research note. Reused sources registered in docs/lab/engineering/research/sources.json and source-register.md (S454, S337).
The CryptProtectData remarks were re-read live on 2026-11-30 as a read-only page fetch. Claims are paraphrased.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S454 | Microsoft, CryptProtectData | Remarks | Only a user with matching logon credentials can normally decrypt, and normally only on the computer that encrypted. A user with a roaming profile can decrypt on other computers of the network. | The dialog says transcripts open "normally only for you, on this computer", names the roaming-profile exception, and says they do not move with the project. This avoids both overclaiming ("never portable") and underclaiming. | "Never portable" (rejected: contradicts the roaming remark). No explanation (rejected: section 5 requires stating the portability limits). | `test_transcript_controls` explanation check. |
| S337 | Qt, Accessibility for QWidget applications | Accessible names and descriptions; keyboard focus | Widgets need accessible names and descriptions for assistive technology, and keyboard operation through focus. | Every control has an object name, an accessible name and description, and mnemonics or buddy labels. The tab order runs keep, retention, apply, list, then the delete buttons. | Mouse-only controls (rejected: section 4 accessibility). | `defaultsApplyAndAccessibility` names and tab chain. |

Limitations: these are automated offscreen checks, not a Narrator walkthrough and not user research. The studio does
not open workspace projects yet (MG-327), so the Tools action reports that no workspace is open until a port is set.
The export exclusion is a core rule for the future MG-353 archive. No export code exists yet to apply it.
