# Optional offline smoke test from the Source directory, Windows PowerShell 5.1.
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.IO.Compression.FileSystem
Add-Type -AssemblyName System.IO.Compression
$work = [IO.Path]::Combine([IO.Path]::GetTempPath(),('dbc-test-' + [guid]::NewGuid().ToString('N')))
[void][IO.Directory]::CreateDirectory($work)
$oldMode = $env:DBC_ACTION
$oldSrc = $env:DBC_INPUT
$oldOut = $env:DBC_OUT
function Test-Archive([string[]]$names,[int]$expected) {
    $id = [guid]::NewGuid().ToString('N')
    $env:DBC_INPUT = [IO.Path]::Combine($work,($id + ' co-op & mods.zip'))
    $env:DBC_OUT = [IO.Path]::Combine($work,$id)
    $env:DBC_ACTION = 'import'
    $z = [IO.Compression.ZipFile]::Open($env:DBC_INPUT,[IO.Compression.ZipArchiveMode]::Create)
    try {
        foreach ($name in $names) {
            $item = $z.CreateEntry($name)
            $w = $item.Open()
            try {if (!$name.EndsWith('/')) {$w.WriteByte(65)}} finally {$w.Dispose()}
        }
    } finally {$z.Dispose()}
    $global:LASTEXITCODE = 99
    & (Join-Path $PSScriptRoot 'integrations.ps1')
    if ($LASTEXITCODE -ne $expected) {throw ('Unexpected exit code ' + $LASTEXITCODE)}
    if ($expected -eq 0) {
        if ([IO.File]::ReadAllText((Join-Path $env:DBC_OUT 'mod\regulation.bin')) -ne 'A') {throw 'Missing content'}
    } elseif ((Test-Path -LiteralPath $env:DBC_OUT) -or (Test-Path -LiteralPath (Join-Path $work 'escaped'))) {throw 'Unsafe file written'}
}
try {
    Test-Archive -names @('mod/','mod/regulation.bin','mod/a b/test.dat') -expected 0
    Test-Archive -names @('../escaped') -expected 15
    Test-Archive -names @('C:/escaped') -expected 15
    Test-Archive -names @('file.txt:other') -expected 15
    Test-Archive -names @('mod/NUL.txt') -expected 15
    Test-Archive -names @('duplicate','DUPLICATE') -expected 15
    Write-Output 'PASS  ZIP extraction and invalid path handling'
} finally {
    $env:DBC_ACTION = $oldMode
    $env:DBC_INPUT = $oldSrc
    $env:DBC_OUT = $oldOut
    [IO.Directory]::Delete($work,$true)
}
