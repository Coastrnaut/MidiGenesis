# Security

MidiGenesis is a local desktop tool. It makes no outbound connection by default; providers are contacted only after
the person enables a network mode and accepts the provider's consent. Credentials are stored in Windows
Credential Manager, never in projects, exports or logs.

- What the program trusts, its defaults and the tests that enforce each rule:
  [docs/lab/engineering/security/security.md](docs/lab/engineering/security/security.md)
- Threat model (generated from the threat register, checked by CTest `governance.threat_model`):
  [docs/lab/engineering/security/threat-model.md](docs/lab/engineering/security/threat-model.md)
- User-facing privacy and security guide: [docs/guides/privacy-security.md](docs/guides/privacy-security.md)

## Reporting a vulnerability

Please do not put exploit details in a public issue. Use the repository's private vulnerability report (GitHub
Security tab, "Report a vulnerability") if it is available; otherwise open an issue that only asks for a private
contact. Include the version (`midigenesis --version`), the steps and what an attacker gains.
