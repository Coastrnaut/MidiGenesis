# MG-102: validate MusicXML files against the vendored MusicXML 4.0 XSD, offline, with a validator that ships with
# Windows: MSXML 6 (default) or .NET System.Xml.Schema (-Engine dotnet, an independent second implementation; MG-142).
# Usage: validate_musicxml.ps1 -Xsd <dir with musicxml.xsd, xml.xsd, xlink.xsd> -Files "<file>;<file>;..." [-Engine msxml|dotnet]
# Prints "VALID <file>" or "INVALID <file> line N: reason" per file; exits 0 only if every file is valid.
# Neither engine fetches anything: the schema imports (http://www.musicxml.org/xsd/...) are satisfied by the local
# xml.xsd and xlink.xsd, the document DTD is not processed and no resolver is set.
param([Parameter(Mandatory = $true)][string]$Xsd, [Parameter(Mandatory = $true)][string]$Files,
      [ValidateSet('msxml', 'dotnet')][string]$Engine = 'msxml')
$ErrorActionPreference = 'Stop'
$bad = 0
$list = @($Files -split ';' | Where-Object { $_ })
if ($Engine -eq 'msxml') {
    $cache = New-Object -ComObject MSXML2.XMLSchemaCache.6.0
    $cache.add('http://www.w3.org/XML/1998/namespace', (Join-Path $Xsd 'xml.xsd'))
    $cache.add('http://www.w3.org/1999/xlink', (Join-Path $Xsd 'xlink.xsd'))
    $cache.add('', (Join-Path $Xsd 'musicxml.xsd'))
    foreach ($f in $list) {
        $doc = New-Object -ComObject MSXML2.DOMDocument.6.0
        $doc.async = $false
        $doc.validateOnParse = $true
        $doc.resolveExternals = $false
        $doc.setProperty('ProhibitDTD', $false)
        $doc.schemas = $cache
        if ($doc.load($f)) { "VALID $f" } else { $bad++; "INVALID $f line $($doc.parseError.line): $($doc.parseError.reason.Trim())" }
    }
} else {
    $set = New-Object System.Xml.Schema.XmlSchemaSet
    $set.XmlResolver = $null  # no fetching of the http schemaLocation imports
    foreach ($pair in @(@('http://www.w3.org/XML/1998/namespace', 'xml.xsd'), @('http://www.w3.org/1999/xlink', 'xlink.xsd'), @('', 'musicxml.xsd'))) {
        $rs = New-Object System.Xml.XmlReaderSettings
        $rs.DtdProcessing = [System.Xml.DtdProcessing]::Parse  # xml.xsd carries an internal DTD subset
        $rs.XmlResolver = $null
        $r = [System.Xml.XmlReader]::Create((Join-Path $Xsd $pair[1]), $rs)
        try { [void]$set.Add($pair[0], $r) } finally { $r.Close() }
    }
    $set.Compile()
    foreach ($f in $list) {
        $errors = New-Object System.Collections.Generic.List[string]
        $s = New-Object System.Xml.XmlReaderSettings
        $s.ValidationType = [System.Xml.ValidationType]::Schema
        $s.Schemas = $set
        $s.DtdProcessing = [System.Xml.DtdProcessing]::Ignore
        $s.XmlResolver = $null
        $s.ValidationFlags = $s.ValidationFlags -bor [System.Xml.Schema.XmlSchemaValidationFlags]::ReportValidationWarnings
        $s.add_ValidationEventHandler({ param($sender, $e) $errors.Add("line $($e.Exception.LineNumber): [$($e.Severity)] $($e.Message)") })
        $reader = [System.Xml.XmlReader]::Create($f, $s)
        try { while ($reader.Read()) { } } catch { $errors.Add("parse: $($_.Exception.Message)") } finally { $reader.Close() }
        if ($errors.Count -eq 0) { "VALID $f" } else { $bad++; "INVALID $f $($errors[0])" + $(if ($errors.Count -gt 1) { " (+$($errors.Count - 1) more)" } else { '' }) }
    }
}
if ($bad -gt 0) { exit 1 }
exit 0
