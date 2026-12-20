#Requires -Version 7.0
# SPDX-License-Identifier: MPL-2.0
# tools/lint/private_fence.md
[CmdletBinding(PositionalBinding = $false)]
param(
    [string]$RepoRoot = (Resolve-Path (Join-Path $PSScriptRoot '..' '..')).Path,
    [string]$DenyList = '',
    [string]$PrivateRepoList = (Join-Path $HOME '.og-tools' 'private-repos.psd1'),
    [switch]$ListFiles
)

$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest

function Exit-Usage([string]$Message) {
    Write-Host "PRIVATE FENCE: usage: $Message"
    exit 2
}

# ⛔G-01  tools/lint/private_fence.md
if (-not $DenyList) {
    Write-Host 'PRIVATE FENCE: no deny list given; nothing checked'
    exit 0
}

if (-not [IO.Directory]::Exists($RepoRoot)) { Exit-Usage "RepoRoot not found: $RepoRoot" }
$RepoRoot = [IO.Path]::GetFullPath($RepoRoot).TrimEnd('\', '/')

function Read-DataFile([string]$Path, [string]$What, [string]$Key) {
    if (-not [IO.File]::Exists($Path)) { Exit-Usage "$What not found: $Path" }
    try { $data = Import-PowerShellDataFile -LiteralPath $Path } catch { Exit-Usage "$What cannot be read: $Path ($($_.Exception.Message))" }
    $keys = @($data.Keys)
    if ($keys.Count -ne 1 -or $keys[0] -cne $Key) { Exit-Usage "$What must hold exactly one key, $Key`: $Path" }
    $items = @($data[$Key])
    foreach ($i in $items) {
        if ($i -isnot [string] -or [string]::IsNullOrWhiteSpace($i) -or $i -cne $i.Trim()) { Exit-Usage "$What has an empty, padded or non-string entry: $Path" }
    }
    return , $items
}

$entries = Read-DataFile $DenyList 'deny list' 'Entries'
if ($entries.Count -eq 0) { Exit-Usage "deny list has no entries: $DenyList" }
$seen = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
foreach ($e in $entries) { if (-not $seen.Add($e)) { Exit-Usage "deny list names '$e' twice (case does not matter)" } }

function Get-RepoKey([string]$Url) {
    $u = $Url.Trim().ToLowerInvariant().Replace('\', '/').TrimEnd('/')
    if ($u.EndsWith('.git')) { $u = $u.Substring(0, $u.Length - 4) }
    if ($u -match '^[a-z][a-z0-9+.-]*://(?:[^@/]*@)?([^/:]+)(?::\d+)?/(.+)$') { return "$($Matches[1])/$($Matches[2])" }
    if ($u -match '^(?:[^@/]+@)?([^/:]+):(?!/)(.+)$' -and $u -notmatch '^[a-z]:/') { return "$($Matches[1])/$($Matches[2])" }
    return $u
}

$privateKeys = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
foreach ($p in (Read-DataFile $PrivateRepoList 'private-repo list' 'PrivateRepos')) {
    [void]$privateKeys.Add((Get-RepoKey $p))
    if ([IO.Path]::IsPathRooted($p)) { [void]$privateKeys.Add((Get-RepoKey ([IO.Path]::GetFullPath($p)))) }
}

function Get-Submodules([string]$Repo) {
    $file = Join-Path $Repo '.gitmodules'
    $subs = [ordered]@{}
    if (-not [IO.File]::Exists($file)) { return $subs }
    $name = $null
    foreach ($line in [IO.File]::ReadAllLines($file)) {
        $t = $line.Trim()
        if ($t -match '^\[submodule\s+"(.+)"\]$') { $name = $Matches[1]; $subs[$name] = @{ Path = $null; Url = $null }; continue }
        if ($null -ne $name -and $t -match '^(path|url)\s*=\s*(.+)$') { $subs[$name][$Matches[1]] = $Matches[2].Trim() }
    }
    foreach ($k in @($subs.Keys)) {
        if (-not $subs[$k].Path -or -not $subs[$k].Url) { Exit-Usage "$file`: submodule '$k' lacks a path or a url" }
        if ($subs[$k].Url -match '^\.\.?/') { Exit-Usage "$file`: submodule '$k' has a relative url, which this fence cannot classify" }
    }
    return $subs
}

$SkipDirs = @('.git', 'Binaries', 'Intermediate', 'Saved', 'DerivedDataCache', '.vs', '.claude')

function Get-WalkFiles([string]$Repo, [Collections.Generic.HashSet[string]]$Exclude) {
    $found = [Collections.Generic.List[string]]::new()
    $pending = [Collections.Generic.Stack[IO.DirectoryInfo]]::new()
    $pending.Push([IO.DirectoryInfo]::new($Repo))
    while ($pending.Count -gt 0) {
        $dir = $pending.Pop()
        foreach ($f in $dir.EnumerateFiles()) {
            if ($f.Attributes -band [IO.FileAttributes]::ReparsePoint) { continue }
            if ($f.Name -eq '.git') { continue }
            $found.Add([IO.Path]::GetRelativePath($Repo, $f.FullName).Replace('\', '/'))
        }
        foreach ($d in $dir.EnumerateDirectories()) {
            if ($d.Attributes -band [IO.FileAttributes]::ReparsePoint) { continue }
            if ($SkipDirs -contains $d.Name) { continue }
            if ($Exclude.Contains($d.FullName)) { continue }
            $pending.Push($d)
        }
    }
    return , $found
}

function Get-GitFiles([string]$Repo) {
    $was = [Console]::OutputEncoding
    [Console]::OutputEncoding = [Text.UTF8Encoding]::new($false)
    try { $raw = & git -C $Repo -c core.quotepath=off ls-files -z --cached --others --exclude-standard } finally { [Console]::OutputEncoding = $was }
    if ($LASTEXITCODE -ne 0) { Exit-Usage "git ls-files failed in $Repo" }
    $found = [Collections.Generic.List[string]]::new()
    foreach ($p in (($raw -join "`n") -split "`0")) {
        $p = $p.Trim("`n")
        if ($p -and -not $p.EndsWith('/')) { $found.Add($p) }
    }
    return , $found
}

$repos = [Collections.Generic.List[object]]::new()
$skipped = [Collections.Generic.List[string]]::new()
$absent = [Collections.Generic.List[string]]::new()
$queue = [Collections.Generic.Queue[string]]::new()
$queue.Enqueue($RepoRoot)
while ($queue.Count -gt 0) {
    $repo = $queue.Dequeue()
    $subs = Get-Submodules $repo
    $subFull = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
    foreach ($s in $subs.Values) {
        $full = [IO.Path]::GetFullPath((Join-Path $repo $s.Path)).TrimEnd('\', '/')
        [void]$subFull.Add($full)
        $rel = [IO.Path]::GetRelativePath($RepoRoot, $full).Replace('\', '/')
        # ⛔G-02  tools/lint/private_fence.md
        if ($privateKeys.Contains((Get-RepoKey $s.Url)) -or $privateKeys.Contains((Get-RepoKey $full))) { $skipped.Add($rel); continue }
        if (-not [IO.Directory]::Exists($full) -or -not [IO.Directory]::EnumerateFileSystemEntries($full).GetEnumerator().MoveNext()) { $absent.Add($rel); continue }
        $queue.Enqueue($full)
    }
    $isGit = [IO.Directory]::Exists((Join-Path $repo '.git')) -or [IO.File]::Exists((Join-Path $repo '.git'))
    $files = if ($isGit) { Get-GitFiles $repo } else { Get-WalkFiles $repo $subFull }
    $repos.Add([pscustomobject]@{ Root = $repo; Git = $isGit; Files = $files; SubFull = $subFull })
}

$utf8 = [Text.UTF8Encoding]::new($false, $false)
$hits = [Collections.Generic.List[string]]::new()
$scanned = 0
$binary = 0

function Find-Entries([string]$Text) {
    $out = [Collections.Generic.List[string]]::new()
    foreach ($e in $entries) {
        # ⛔G-03  tools/lint/private_fence.md
        if ($Text.IndexOf($e, [StringComparison]::OrdinalIgnoreCase) -ge 0) { $out.Add($e) }
    }
    return , $out
}

foreach ($r in $repos) {
    foreach ($relInRepo in $r.Files) {
        $full = [IO.Path]::GetFullPath((Join-Path $r.Root $relInRepo))
        if (-not [IO.File]::Exists($full)) { continue }
        $inSub = $false
        foreach ($s in $r.SubFull) { if ($full.StartsWith($s + [IO.Path]::DirectorySeparatorChar, [StringComparison]::OrdinalIgnoreCase)) { $inSub = $true; break } }
        if ($inSub) { continue }
        $rel = [IO.Path]::GetRelativePath($RepoRoot, $full).Replace('\', '/')
        if ($ListFiles) { Write-Host $rel; continue }
        foreach ($e in (Find-Entries $rel)) { $hits.Add("${rel}:0: [PrivateFence] '$e' (in the path)") }
        $bytes = [IO.File]::ReadAllBytes($full)
        $head = [Math]::Min($bytes.Length, 8000)
        if ([Array]::IndexOf($bytes, [byte]0, 0, $head) -ge 0) { $binary++; continue }
        $scanned++
        $text = $utf8.GetString($bytes)
        if ((Find-Entries $text).Count -eq 0) { continue }
        $lineNo = 0
        foreach ($line in $text.Split("`n")) {
            $lineNo++
            foreach ($e in (Find-Entries $line)) { $hits.Add("${rel}:${lineNo}: [PrivateFence] '$e'") }
        }
    }
}

if ($ListFiles) { exit 0 }

foreach ($h in $hits) { Write-Host $h }
$repoCount = $repos.Count
$skipText = if ($skipped.Count) { $skipped -join ', ' } else { 'none' }
$absentText = if ($absent.Count) { $absent -join ', ' } else { 'none' }
Write-Host "PRIVATE FENCE: repos scanned $repoCount; private submodules skipped: $skipText; submodules not checked out: $absentText"
Write-Host "PRIVATE FENCE: $($entries.Count) entries; $scanned text files read, $binary binary files checked by path only"
if ($hits.Count -gt 0) {
    Write-Host "PRIVATE FENCE: FAIL ($($hits.Count) hit(s))"
    exit 1
}
Write-Host 'PRIVATE FENCE: CLEAN'
exit 0
