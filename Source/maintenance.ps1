# Embedded removal preview. Never use wildcards or recurse through links.
$ErrorActionPreference = 'Stop'
function Assert-Local([string]$path) {
    if ($path -notmatch '^[A-Za-z]:\\' -or $path.Substring(2).Contains(':') -or $path -match '[. ](\\|$)' -or [IO.Path]::GetFullPath($path) -cne $path) {throw 'Unsafe path'}
    if ($path -match '(?i)\\AppData\\Roaming\\Nightreign(\\|$)') {throw 'Active save directory protected'}
    $cursor = $path
    while ($cursor) {
        if (([IO.File]::GetAttributes($cursor) -band 1024) -ne 0) {throw ('Linked path: ' + $cursor)}
        $cursor = [IO.Path]::GetDirectoryName($cursor)
    }
}
function Test-Generated([string]$path) {
    if ([IO.Path]::GetFileName($path) -cnotmatch '^DB-Companion-(Full|MMV)-([0-9A-F]{8})[.]me3$') {return $false}
    $expected = $Matches[2]
    if ([IO.FileInfo]::new($path).Length -gt 1MB) {return $false}
    $body = [IO.File]::ReadAllText($path)
    if ($body -notmatch 'nrsc[.]dll|\[\[packages\]\]' -or $body -notmatch 'start_online\s*=\s*false') {return $false}
    $finger = 2166136261L
    foreach ($b in [Text.Encoding]::Unicode.GetBytes($body)) {$finger = (($finger -bxor $b) * 16777619L) -band 4294967295L}
    return ($finger.ToString('X8') -ceq $expected)
}
function Get-Owned([string]$base,[string]$exe,[string]$desktop,[bool]$all) {
    Assert-Local $exe
    $dir = [IO.Path]::GetDirectoryName($exe)
    if ([Diagnostics.FileVersionInfo]::GetVersionInfo($exe).ProductName -cne 'Daybreak Companion') {throw 'Missing Companion version information'}
    $exe
    $link = [IO.Path]::Combine($desktop,'Daybreak Companion.lnk')
    if ([IO.File]::Exists($link)) {
        Assert-Local $link
        $shell = New-Object -ComObject WScript.Shell
        if ($shell.CreateShortcut($link).TargetPath -eq $exe) {$link}
    }
    $bundle = @{
        # BUNDLE_DIGESTS
    }
    foreach ($file in $bundle.Keys) {
        $p = [IO.Path]::Combine($dir,$file)
        if ([IO.File]::Exists($p)) {
            Assert-Local $p
            if ((Get-FileHash -LiteralPath $p -Algorithm SHA256).Hash -eq $bundle[$file]) {$p}
        }
    }
    $sum = [IO.Path]::Combine($dir,'SHA256.txt')
    if ([IO.File]::Exists($sum)) {
        Assert-Local $sum
        if ([IO.File]::ReadAllText($sum).Trim() -eq ((Get-FileHash -LiteralPath $exe).Hash + '  DaybreakCompanion.exe')) {$sum}
    }
    if (!$all -or ![IO.Directory]::Exists($base)) {return}
    Assert-Local $base
    if ([IO.Path]::GetFileName($base) -cne 'DaybreakCompanion') {throw 'Unexpected app data location'}
    $roots = @{}
    foreach ($f in [IO.Directory]::GetFiles($base)) {
        $n = [IO.Path]::GetFileName($f)
        if ($n -notmatch '^(options-v2|seen-version|fps-[1-5]|paths|mode|releases|last-launch|history|working-[1-5]|v2-[1-5]-(mode|paths)|\d{8}-\d{6}-\d{3}-Report)[.]txt$') {continue}
        Assert-Local $f
        $f
        if ($n -match 'paths|working-' -and [IO.FileInfo]::new($f).Length -lt 64KB) {
            $lines = [IO.File]::ReadAllLines($f)
            $index = if ($n.StartsWith('working-')) {2} else {1}
            if ($lines.Length -le $index) {continue}
            $day = $lines[$index]
            if ($day -notmatch '^[A-Za-z]:\\' -or !(Test-Path -LiteralPath $day)) {continue}
            Assert-Local $day
            $root = [IO.Path]::GetDirectoryName($day)
            if ($root) {$roots[$root]=1}
            if ([IO.Directory]::Exists($day)) {$roots[$day]=1}
            if ($root -and [IO.Path]::GetFileName($day) -eq 'regulation.bin') {
                $outer = [IO.Path]::GetDirectoryName($root)
                if ($outer) {$roots[$outer]=1}
            }
        }
    }
    $packages = [IO.Path]::Combine($base,'Packages')
    foreach ($dirPath in $roots.Keys) {
        if ($dirPath.StartsWith(($packages + '\'),[StringComparison]::OrdinalIgnoreCase)) {continue}
        foreach ($p in [IO.Directory]::GetFiles($dirPath,'DB-Companion-*.me3')) {
            Assert-Local $p
            if (Test-Generated $p) {$p}
        }
    }
    foreach ($type in @('Backups','SettingsBackups','Packages')) {
        $store = [IO.Path]::Combine($base,$type)
        if (![IO.Directory]::Exists($store)) {continue}
        Assert-Local $store
        foreach ($item in [IO.Directory]::GetFileSystemEntries($store)) {
            $name = [IO.Path]::GetFileName($item)
            if ($type -eq 'Backups' -and $name -match '^\d{8}-\d{6}-\d{3}(-(Auto|Manual)-[1-5])?([.]partial)?$' -and [IO.Directory]::Exists($item)) {$item}
            if ($type -eq 'SettingsBackups' -and $name -match '^\d{8}-\d{6}-\d{3}-nrsc_settings[.]ini$' -and [IO.File]::Exists($item)) {$item}
            if ($type -eq 'Packages' -and $name -match '^(Import|Query|ME3)-\d{8}-\d{6}-\d{3}([.](partial|zip|version))?$') {$item}
        }
    }
}
function Assert-Tree([string]$p,[int]$depth=0) {
    if ($depth -gt 60) {throw 'Unexpected directory depth'}
    Assert-Local $p
    if ([IO.Path]::GetFileName($p) -eq 'nightreign.exe') {throw 'Found a game installation inside the selection'}
    if ([IO.Directory]::Exists($p)) {
        foreach ($entry in [IO.Directory]::GetFileSystemEntries($p)) {Assert-Tree $entry ($depth+1)}
    }
}
function Remove-Listed([string[]]$items) {
    foreach ($p in $items) {Assert-Tree $p}
    foreach ($p in $items) {
        Assert-Local $p
        if ([IO.Directory]::Exists($p)) {
            [Microsoft.VisualBasic.FileIO.FileSystem]::DeleteDirectory($p,'OnlyErrorDialogs','SendToRecycleBin','ThrowException')
        } else {
            [Microsoft.VisualBasic.FileIO.FileSystem]::DeleteFile($p,'OnlyErrorDialogs','SendToRecycleBin','ThrowException')
        }
    }
}
function Remove-Empty([string]$dir) {
    if ([IO.Directory]::Exists($dir)) {
        Assert-Local $dir
        if ([IO.Directory]::GetFileSystemEntries($dir).Length -eq 0) {[IO.Directory]::Delete($dir,$false)}
    }
}
# Interactive entry
Add-Type -AssemblyName System.Windows.Forms
Add-Type -AssemblyName Microsoft.VisualBasic
try {
    $exe = $env:DBC_EXE
    $owner = Get-Process -Id ([int]$env:DBC_PARENT) -ErrorAction SilentlyContinue
    if ($owner -and !$owner.WaitForExit(15000)) {throw 'Companion still running'}
    $fresh = $false
    $mutex = [Threading.Mutex]::new($false,'Local\DaybreakCompanion_1_0',[ref]$fresh)
    if (!$fresh) {throw 'Close all copies of Companion first'}
    $base = [IO.Path]::Combine([Environment]::GetFolderPath('LocalApplicationData'),'DaybreakCompanion')
    $desktop = [Environment]::GetFolderPath('DesktopDirectory')
    $choice = [Windows.Forms.MessageBox]::Show('Include all recognized Companion data for every profile, including manual and automatic backups, INI backups, imported packages and generated profiles? Choose No for just this portable app and matching shortcut. Active saves and original external files stay in place.','Uninstall Companion - scope','YesNoCancel','Warning','Button2')
    if ($choice -eq 'Cancel') {exit 0}
    $full = $choice -eq 'Yes'
    $items = @(Get-Owned $base $exe $desktop $full | Sort-Object -Unique)
    $form = New-Object Windows.Forms.Form
    $form.Text = 'Daybreak Companion - review removal'
    $form.ClientSize = [Drawing.Size]::new(740,440)
    $form.StartPosition = 'CenterScreen'
    $box = New-Object Windows.Forms.TextBox
    $box.Multiline = $true
    $box.ReadOnly = $true
    $box.WordWrap = $false
    $box.ScrollBars = 'Both'
    $box.SetBounds(14,14,712,360)
    $box.Anchor = 'Top,Bottom,Left,Right'
    $box.Lines = [string[]](@('These files and WHOLE listed folders will be removed.','Make an independent copy first. Recovery is not guaranteed.','') + $items)
    $go = New-Object Windows.Forms.Button
    $go.SetBounds(502,390,105,34)
    $go.Text = 'Uninstall'
    $go.Anchor = 'Bottom,Right'
    $go.DialogResult = 'OK'
    $cancel = New-Object Windows.Forms.Button
    $cancel.SetBounds(616,390,105,34)
    $cancel.Text = 'Cancel'
    $cancel.Anchor = 'Bottom,Right'
    $cancel.DialogResult = 'Cancel'
    $form.Controls.AddRange([Windows.Forms.Control[]]@($box,$go,$cancel))
    $form.CancelButton = $cancel
    $form.ActiveControl = $cancel
    if ($form.ShowDialog() -ne 'OK') {exit 0}
    if ($full -and [Windows.Forms.MessageBox]::Show('Remove all listed data including save backups and imported mods across all profiles? This may be permanent.','Confirm full cleanup','YesNo','Warning','Button2') -ne 'Yes') {exit 0}
    if (Get-Process -Name nightreign -ErrorAction SilentlyContinue) {throw 'Close Nightreign before uninstalling'}
    $check = @(Get-Owned $base $exe $desktop $full | Sort-Object -Unique)
    if (Compare-Object $items $check) {throw 'Selection changed. Please start again.'}
    Remove-Listed $items
    $sourceDir = [IO.Path]::Combine([IO.Path]::GetDirectoryName($exe),'Source')
    if ($items.Where({$_.StartsWith(($sourceDir + '\'),[StringComparison]::OrdinalIgnoreCase)}).Count) {Remove-Empty $sourceDir}
    if ($full) {
        foreach ($name in @('Backups','Packages','SettingsBackups')) {Remove-Empty ([IO.Path]::Combine($base,$name))}
        Remove-Empty $base
    }
    [void][Windows.Forms.MessageBox]::Show('Listed items removed. Other copies, external settings, active saves and unrelated files were left alone.','Daybreak Companion')
} catch {
    [void][Windows.Forms.MessageBox]::Show(('Removal stopped. Check remaining files. ' + $_.Exception.Message),'Daybreak Companion')
    exit 1
}
