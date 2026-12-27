# Embedded at build time. File names are read from environment variables.
# No execution policy changes, downloaded scripts or elevated actions.
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
$mode = $env:DBC_ACTION
$target = $env:DBC_OUT
$source = $env:DBC_INPUT
$utf8 = New-Object System.Text.UTF8Encoding($false)
function Get-PublicRelease([string]$repo) {
    if ($repo -notmatch '^[a-zA-Z0-9_-]+/[a-zA-Z0-9_.-]+$' -or $repo.Contains('..')) {throw 'Bad repository'}
    $uri = 'https://api.github.com/repos/' + $repo + '/releases/latest'
    return Invoke-RestMethod -Method Get -Uri $uri -UserAgent 'DaybreakCompanion/2.3' -TimeoutSec 16
}
function Get-PublicMod([string]$query) {
    $payload = @{query=$query} | ConvertTo-Json -Compress
    $result = Invoke-RestMethod -Uri 'https://api.nexusmods.com/v2/graphql' -Method Post -ContentType 'application/json' -UserAgent 'DaybreakCompanion/2.3' -Body $payload -TimeoutSec 14
    return $result.data
}
function Expand-LocalZip([string]$inputZip,[string]$dest) {
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    if ([IO.Directory]::Exists($dest) -or [IO.File]::Exists($dest)) {throw 'Destination exists'}
    $prefix = [IO.Path]::GetFullPath($dest) + '\'
    $z = [IO.Compression.ZipFile]::OpenRead($inputZip)
    try {
        if ($z.Entries.Count -gt 150000 -or $z.Entries.Count -eq 0) {throw 'Archive size'}
        $sum = 0L
        $known = @{}
        foreach ($item in $z.Entries) {
            $name = $item.FullName.Replace('/','\')
            if (!$name -or $name -match '(^\\|:|[\x00-\x1f<>|*?]|(^|\\)(\.{1,2}|[^\\]*[. ])(\\|$)|(^|\\)(con|prn|aux|nul|com[0-9]|lpt[0-9])(\.|\\|$))' -or $name.Contains('\\')) {throw 'Unsafe path'}
            $path = [IO.Path]::GetFullPath($prefix + $name)
            if (!$path.StartsWith($prefix,[StringComparison]::OrdinalIgnoreCase) -or $known.ContainsKey($path) -or $path.Length -gt 247) {throw 'Unsafe or long path'}
            $known[$path] = $true
            $sum += $item.Length
            if ($sum -gt 32GB -or $item.Length -gt 16GB) {throw 'Archive too large'}
        }
        $drive = [IO.DriveInfo]::new([IO.Path]::GetPathRoot($prefix))
        if ($sum + 512MB -gt $drive.AvailableFreeSpace) {throw 'Space'}
        $buffer = New-Object byte[] 262144
        [void][IO.Directory]::CreateDirectory($dest)
        foreach ($item in $z.Entries) {
            $name = $item.FullName.Replace('/','\')
            $path = [IO.Path]::GetFullPath($prefix + $name)
            if ($name.EndsWith('\')) {[void][IO.Directory]::CreateDirectory($path);continue}
            [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($path))
            $stream = $item.Open()
            try {
                $file = [IO.File]::Open($path,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
                try {
                    $remaining = $item.Length
                    while ($remaining -gt 0) {
                        $n = $stream.Read($buffer,0,[int][Math]::Min([long]$buffer.Length,[long]$remaining))
                        if ($n -le 0) {throw 'Incomplete file'}
                        $file.Write($buffer,0,$n)
                        $remaining -= $n
                    }
                    if ($stream.ReadByte() -ne -1) {throw 'Archive too large'}
                    if ($file.Length -ne $item.Length) {throw 'Incomplete file'}
                } finally {$file.Dispose()}
            } finally {$stream.Dispose()}
        }
    } finally {$z.Dispose()}
}
try {
    if ($mode -eq 'shortcut') {
        $shell = New-Object -ComObject WScript.Shell
        $link = [IO.Path]::Combine([Environment]::GetFolderPath('DesktopDirectory'),'Daybreak Companion.lnk')
        if ([IO.File]::Exists($link)) {exit 17}
        $lnk = $shell.CreateShortcut($link)
        $lnk.TargetPath = $source
        $lnk.WorkingDirectory = [IO.Path]::GetDirectoryName($source)
        $lnk.IconLocation = $source + ',0'
        $lnk.Save()
        exit 0
    }
    if ($mode -eq 'updates' -or $mode -eq 'install') {
        [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
    }
    if ($mode -eq 'updates') {
        $me = '-';$day = '-';$app = '-'
        try {$me = (Get-PublicRelease 'garyttierney/me3').tag_name} catch {}
        if ($source) {try {$app = (Get-PublicRelease $source).tag_name} catch {}}
        try {
            $quote = [char]34
            $gid = (Get-PublicMod ('{ game(domainName: ' + $quote + 'eldenringnightreign' + $quote + ') { id } }')).game.id
            if ($gid -match '^[0-9]+$') {
                $mod = (Get-PublicMod ('{ mod(gameId: '+$gid+', modId: 578) { name version } }')).mod
                if ($mod.name -match 'Daybreak|More Map Variations') {$day=$mod.version}
            }
        } catch {}
        $data = @($me,$day,$app) | ForEach-Object {if ($_ -match '^v?[0-9.]{3,34}([ -]?Hotfix[ -]?[0-9]+)?$') {$_} else {'-'}}
        [IO.File]::WriteAllLines($target,[string[]]$data,$utf8)
        exit 0
    }
    if ($mode -eq 'install') {
        $rel = Get-PublicRelease 'garyttierney/me3'
        $asset = $rel.assets | Where-Object {$_.name -eq 'me3-windows-amd64.zip'} | Select-Object -First 1
        if (!$asset -or $asset.browser_download_url -cnotmatch '^https://github[.]com/garyttierney/me3/releases/download/v[0-9.]+/me3-windows-amd64[.]zip$' -or $asset.digest -notmatch '^sha256:[0-9a-f]{64}$' -or $asset.size -gt 512MB) {exit 11}
        $source = $target + '.zip'
        if ([IO.File]::Exists($source)) {exit 12}
        $client = New-Object Net.WebClient
        $client.Headers['User-Agent']='DaybreakCompanion/2.3'
        try {$client.DownloadFile([string]$asset.browser_download_url,$source)} finally {$client.Dispose()}
        if (('sha256:' + (Get-FileHash -LiteralPath $source -Algorithm SHA256).Hash) -ne $asset.digest) {exit 13}
    }
    if ($mode -eq 'install' -or $mode -eq 'import') {
        $staging = $target + '.partial'
        Expand-LocalZip $source $staging
        [IO.Directory]::Move($staging,$target)
        if ($mode -eq 'install') {
            [IO.File]::WriteAllText(($target + '.version'),[string]$rel.tag_name,$utf8)
            [IO.File]::Delete($source)
        }
        exit 0
    }
    exit 19
} catch {
    if ($_.Exception.Message -eq 'Space') {exit 14}
    if ($_.Exception.Message -match 'Unsafe|Archive too large') {exit 15}
    exit 16
}
