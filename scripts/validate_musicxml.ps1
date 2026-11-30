# MG-102: validate MusicXML files against the vendored MusicXML 4.0 XSD with MSXML 6 (part of Windows; offline).
# Usage: validate_musicxml.ps1 -Xsd <dir with musicxml.xsd, xml.xsd, xlink.xsd> -Files "<file>;<file>;..."
# Prints "VALID <file>" or "INVALID <file> line N: reason" per file; exits 0 only if every file is valid.
param([Parameter(Mandatory = $true)][string]$Xsd, [Parameter(Mandatory = $true)][string]$Files)
$ErrorActionPreference = 'Stop'
$cache = New-Object -ComObject MSXML2.XMLSchemaCache.6.0
$cache.add('http://www.w3.org/XML/1998/namespace', (Join-Path $Xsd 'xml.xsd'))
$cache.add('http://www.w3.org/1999/xlink', (Join-Path $Xsd 'xlink.xsd'))
$cache.add('', (Join-Path $Xsd 'musicxml.xsd'))
$bad = 0
foreach ($f in ($Files -split ';' | Where-Object { $_ })) {
    $doc = New-Object -ComObject MSXML2.DOMDocument.6.0
    $doc.async = $false
    $doc.validateOnParse = $true
    $doc.resolveExternals = $false
    $doc.setProperty('ProhibitDTD', $false)
    $doc.schemas = $cache
    if ($doc.load($f)) { "VALID $f" } else { $bad++; "INVALID $f line $($doc.parseError.line): $($doc.parseError.reason.Trim())" }
}
if ($bad -gt 0) { exit 1 }
exit 0
