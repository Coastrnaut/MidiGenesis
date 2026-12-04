# MG-449 Prompt templates: research notes

Round 3 research note. Two new sources (S802, S803) and three registered sources (S439, S441, S800) inform MG-449; all
are recorded in docs/lab/engineering/research/sources.json and docs/lab/engineering/research/source-register.md.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S802 | Boucher and Anderson, Trojan Source: Invisible Vulnerabilities (arXiv 2111.00169) | Abstract | Encoding subtleties can make the stored order of characters differ from the displayed order, so reviewers and programs see different text. | Templates must not contain characters whose effect differs from what the preview shows. | Display them; strip them silently. | `core.composer_templates` hidden-character table |
| S803 | Unicode Consortium, UTS #55 Unicode Source Code Handling | 1.2.3, 1.3.2, 4.1, 4.2, 5.2 | Directional formatting and default-ignorable characters can spoof or hide text; tools should reveal them or convert to an unambiguous form. | Refuse default-ignorable, directional, tag and private-use characters in shipped templates and typed values. | Reveal with markers. | `core.composer_templates` code point list |
| S439 | OWASP, LLM01:2025 Prompt Injection | Description and mitigations | Instructions hidden in content can change a model's behaviour; separate and constrain untrusted input. | Templates add no hidden or model-directed instructions; instruction-override phrases are refused as a content rule. | Rely on the provider's own safeguards. | `core.composer_templates` override table |
| S441 | Anthropic, Mitigate jailbreaks and prompt injections | Harmlessness screens; input validation | Screening and validating inputs reduces injection risk; no single measure is complete. | The scan is defence in depth for shipped text, not a guarantee; the preview is exactly what is placed in the brief. | Claim the templates make prompts injection-proof (rejected). | `test_template_panel` preview equals brief |
| S800 | Anthropic, Prompting best practices: structure prompts with XML tags | General techniques | Separate instructions, context and inputs. | Templates fill the brief's separate fields rather than concatenating everything into one text. | One combined text. | `core.composer_templates` render oracle |

Decisions without an external source:

- Templates are original text written for MidiGenesis in genre and arrangement terms; the existing no-imitation detector
  (MG-249) refuses artist or work references in templates and typed values.
- Built-in templates are JSON text parsed by the production parser, so shipped and future templates share one tested schema.

Limitations:

- The override phrase list cannot catch every possible injection; it prevents obvious instructions in shipped text.
- S802 was read at abstract level only. No listening, user or provider evidence is claimed.
