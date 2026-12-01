# MG-142 MusicXML 4.0 XSD validation: evidence notes

Run on 2026-12-01 by the owner-validation automation agent, from a Release build at commit 5a4e4701 plus the
uncommitted `-Engine dotnet` change to `scripts/validate_musicxml.ps1`, which is committed together with these notes.

## Owner approval (verbatim, given in chat on 2026-12-01)

- Downloads approved: "MusicXML 4.0 XSDs" (also approved at the same time: "Axe.Windows CLI" and "loopMIDI";
  REAPER was declined).

## Schema files (official W3C Music Notation Community Group repository, tag v4.0)

A fresh copy was downloaded into an empty folder outside the repository (`%LOCALAPPDATA%\Temp\mg-owner-tools\musicxml-xsd\4.0\`).
It is byte-identical to the copy vendored in `tests/fixtures/musicxml/xsd-4.0/` (see its SOURCE.md). The new
download was not committed.

| File | URL | Size | SHA-256 |
|---|---|---|---|
| musicxml.xsd | https://raw.githubusercontent.com/w3c/musicxml/v4.0/schema/musicxml.xsd | 379505 | bfe37ed25a9ec00e6f2591d53df260b84efe12aed209ba3ac0a76f9287665a99 |
| xlink.xsd | https://raw.githubusercontent.com/w3c/musicxml/v4.0/schema/xlink.xsd | 2280 | 6e601f8eeb41618b50e4c7f944dff754e57ea43b602755470dda24c9c2f6df92 |
| xml.xsd | https://raw.githubusercontent.com/w3c/musicxml/v4.0/schema/xml.xsd | 5695 | 616a3077df5cfc954ac74a75abe9697b95eef7a85dbe09367d995a483e840eb5 |

Licence: W3C Community Final Specification Agreement (see the notice in each file).

## Validators

lxml and xmlschema are not installed, and none was downloaded. Two validators that ship with Windows were used:

1. MSXML 6 (`MSXML2.XMLSchemaCache.6.0`), the existing `scripts/validate_musicxml.ps1` engine.
2. .NET Framework `System.Xml.Schema` (XmlSchemaSet + validating XmlReader, warnings reported as failures),
   added as `-Engine dotnet`. It is an independent implementation.

Both run offline. musicxml.xsd imports `http://www.musicxml.org/xsd/xml.xsd` and `xlink.xsd`. Those imports are
satisfied from the local files; no resolver is set, and the document DTD is not processed.

## Files and results (all exports the MG-102/MG-195 tests use, plus three more presets)

Made with `midigenesis generate --preset <p> --seed 7` + `midigenesis export --no-audio` (presets classical,
synthwave, jazz, ambient, progressive_trance, jazz_waltz, celtic_jig), plus the three documents returned by the
`export.musicxml` MCP tool (`mcp_export_dump`). The repository tracks no MusicXML sample files.

| File | Bytes | SHA-256 | MSXML 6 | .NET |
|---|---|---|---|---|
| ambient/score.musicxml | 194707 | 8226b5efb7c07f876aadd9c24826027169f263088aef6c73617ead4b65e6594c | VALID | VALID |
| celtic_jig/score.musicxml | 159192 | a01d19dc85da5156fc3baaed6292020061f387cc5e5761b7b81bb1a387bf3e66 | VALID | VALID |
| classical/score.musicxml | 121934 | 709cac55d63347b3942e03cb47d42467dc09eef4f3225424f591b95fece86bed | VALID | VALID |
| jazz/score.musicxml | 150722 | c4dd3afe2842feaf386a3411947ee8c5579465a05687d02bac33811a30335569 | VALID | VALID |
| jazz_waltz/score.musicxml | 161765 | 58179a079edd118259d319ba213e792b10cefbfd7a3874cc693944dda778a61c | VALID | VALID |
| mcp/bass.musicxml | 5006 | a362a03eec5235de0181353ec4ec2ccb7095ddaf76af168f01f6327b731f8e6b | VALID | VALID |
| mcp/trio.musicxml | 8987 | d3b32fb1a750f6b31524d8deb9d33910b8c01b36e4b53ac23554f1fe686517a0 | VALID | VALID |
| mcp/waltz.musicxml | 13944 | 971e20ab535756cc7fbfefa7d70748b0888a8712bf1b99a0e5b275dc678d092b | VALID | VALID |
| progressive_trance/score.musicxml | 895179 | dc743a656655be1d065c45e5d42e98cffa9a4dc888c7cf5cef6ad29fc5042695 | VALID | VALID |
| synthwave/score.musicxml | 765314 | 1902487ea59d530ab08f080b5772bf1da06328fa78daf7c0ec5609bdc5c12bc5 | VALID | VALID |

10 of 10 files passed both validators. Negative control: an element the schema does not allow
(`<bogus/>` inside `<attributes>`) is rejected by both engines with the expected content-model error. CTest
`export.musicxml_xsd`, `export.musicxml_xsd_dotnet` (new) and `mcp.export_musicxml_xsd` pass. Each one
includes its own negative control.

## Scope

This shows schema validity of these exports against MusicXML 4.0. It makes no claim about notation quality or
about how a given notation program renders the files. The exporter needed no change.
