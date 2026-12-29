# Tests operate only on fixtures under a new temp directory, without network access.
$ErrorActionPreference = 'Stop'
$work = Join-Path ([IO.Path]::GetTempPath()) ('dbc-check-' + [guid]::NewGuid().ToString('N'))
$base = Join-Path $work DaybreakCompanion
$exe = Join-Path $work DaybreakCompanion.exe
$sample = Join-Path $base 'Backups\20261227-194449-891-Auto-1'
$other = Join-Path $base 'Backups\unrelated'
$parentExe = Join-Path $PSScriptRoot 'DaybreakCompanion.exe'
if (!(Test-Path $parentExe)) {$parentExe = Join-Path (Split-Path $PSScriptRoot) DaybreakCompanion.exe}
try {
    [void][IO.Directory]::CreateDirectory($sample)
    [void][IO.Directory]::CreateDirectory($other)
    Copy-Item -LiteralPath $parentExe -Destination $exe
    [IO.File]::WriteAllText((Join-Path $base 'options-v2.txt'),'settings')
    [IO.File]::WriteAllText((Join-Path $sample 'sample.co2'),'sample')
    $code = [IO.File]::ReadAllText((Join-Path $PSScriptRoot 'maintenance.ps1'))
    [void][scriptblock]::Create($code)
    . ([scriptblock]::Create($code.Substring(0,$code.IndexOf('# Interactive entry'))))
    $basic = @(Get-Owned $base $exe $work $false)
    $full = @(Get-Owned $base $exe $work $true)
    if ($basic.Count -ne 1 -or $basic[0] -ne $exe -or $full.Count -ne 3 -or $full -notcontains $sample -or $full -contains $other) {throw 'Scope failure'}
    $game = Join-Path $sample 'nightreign.exe'
    [IO.File]::WriteAllText($game,'sample')
    $blocked = $false
    try {Assert-Tree $sample} catch {$blocked = $true}
    if (!$blocked) {throw 'Game directory guard failed'}
    [IO.File]::Delete($game)
    Assert-Tree $sample
    $bad = Join-Path $work 'DB-Companion-Full-00000000.me3'
    [IO.File]::WriteAllText($bad,'edited')
    if (Test-Generated $bad) {throw 'Edited profile selected'}
    $helper = [IO.File]::ReadAllText((Join-Path $PSScriptRoot 'integrations.ps1'))
    [void][scriptblock]::Create($helper)
    $asset = @([pscustomobject]@{ name='DaybreakCompanion-v2.4.1-win64.zip';browser_download_url='https://example.invalid/blocked';digest='sha256:bad';size=20 })
    function Invoke-RestMethod {return [pscustomobject]@{tag_name='v2.4.1';assets=$asset}}
    $env:DBC_ACTION = 'companion'
    $env:DBC_OUT = Join-Path $work 'DaybreakCompanion-v2.4.1'
    foreach ($case in @('2.4.0','2.4.1','2.5.0','../bad')) {
        $env:DBC_INPUT = $case
        $global:LASTEXITCODE = 99
        & (Join-Path $PSScriptRoot 'integrations.ps1')
        if ($LASTEXITCODE -ne 21 -or (Test-Path $env:DBC_OUT)) {throw ('Bad release accepted: ' + $case)}
    }
    Write-Output 'PASS Removal preview boundaries, game guard and update refusals'
} finally {
    if (Test-Path -LiteralPath $work) {[IO.Directory]::Delete($work,$true)}
}
