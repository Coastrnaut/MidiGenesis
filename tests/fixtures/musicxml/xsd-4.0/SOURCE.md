# MusicXML 4.0 XSD (vendored for MG-102 schema validation)

Obtained 2026-11-30 with owner approval from the W3C Music Notation Community Group repository,
tag `v4.0` (final MusicXML 4.0 release):

| File | URL | SHA-256 |
|---|---|---|
| musicxml.xsd | https://raw.githubusercontent.com/w3c/musicxml/v4.0/schema/musicxml.xsd | bfe37ed25a9ec00e6f2591d53df260b84efe12aed209ba3ac0a76f9287665a99 |
| xml.xsd | https://raw.githubusercontent.com/w3c/musicxml/v4.0/schema/xml.xsd | 616a3077df5cfc954ac74a75abe9697b95eef7a85dbe09367d995a483e840eb5 |
| xlink.xsd | https://raw.githubusercontent.com/w3c/musicxml/v4.0/schema/xlink.xsd | 6e601f8eeb41618b50e4c7f944dff754e57ea43b602755470dda24c9c2f6df92 |

Licence: `musicxml.xsd` and `xlink.xsd` are published by the W3C Music Notation Community Group under the
W3C Community Final Specification Agreement (FSA), https://www.w3.org/community/about/agreements/final/
(see the copyright notice inside each file). `xml.xsd` is the W3C schema for the XML namespace
(http://www.w3.org/XML/1998/namespace). The files are unmodified; they are used only to validate exported
MusicXML in tests (`export.musicxml_xsd`, `mcp.export_musicxml_xsd`; validator `mg_musicxml_xsd` on libxml2, offline,
MG-860; the earlier MSXML 6 / .NET script was retired by MG-860).
