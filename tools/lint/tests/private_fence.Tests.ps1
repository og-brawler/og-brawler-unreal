# SPDX-License-Identifier: MPL-2.0
#Requires -Modules Pester
# tools/lint/private_fence.md "Tests"

BeforeAll {
    $script:Lint = Join-Path (Split-Path -Parent $PSScriptRoot) 'private_fence.ps1'
    $script:Fx = Join-Path $PSScriptRoot 'fixtures' 'private_fence'
    if (-not (Test-Path $script:Lint)) { throw "lint not found at $script:Lint" }
    $script:Pwsh = (Get-Process -Id $PID).Path
    $script:Deny = Join-Path $script:Fx 'deny.psd1'
    $script:Private = Join-Path $script:Fx 'private-repos.psd1'

    function script:Invoke-Fence {
        param([string[]]$FenceArgs)
        $out = & $script:Pwsh -NoProfile -File $script:Lint @FenceArgs 2>&1
        return [pscustomobject]@{ Exit = $LASTEXITCODE; Lines = @($out | ForEach-Object { "$_" }); Text = ($out -join "`n") }
    }

    function script:New-Tree {
        param([string]$Name = 'clean', [hashtable]$Extra = @{})
        $dir = Join-Path $TestDrive ([guid]::NewGuid().ToString('N'))
        $path = $null
        $body = [Collections.Generic.List[string]]::new()
        $flush = {
            if ($null -ne $path) {
                $full = Join-Path $dir $path
                New-Item -ItemType Directory -Force (Split-Path -Parent $full) | Out-Null
                [IO.File]::WriteAllText($full, ($body -join "`n") + "`n")
            }
        }
        foreach ($line in [IO.File]::ReadAllLines((Join-Path $script:Fx "$Name.tree.txt"))) {
            if ($line.StartsWith('>>> ')) { & $flush; $path = $line.Substring(4).Trim(); $body.Clear(); continue }
            if ($null -ne $path) { $body.Add($line) }
        }
        & $flush
        foreach ($k in $Extra.Keys) {
            $full = Join-Path $dir $k
            New-Item -ItemType Directory -Force (Split-Path -Parent $full) | Out-Null
            [IO.File]::WriteAllText($full, $Extra[$k])
        }
        return $dir
    }

    function script:Invoke-OnTree {
        param([hashtable]$Extra = @{}, [string]$PrivateList = $script:Private)
        $dir = New-Tree -Extra $Extra
        return Invoke-Fence @('-RepoRoot', $dir, '-DenyList', $script:Deny, '-PrivateRepoList', $PrivateList)
    }
}

Describe 'private_fence: without a deny list' {
    It 'prints the one line and exits 0' {
        $r = Invoke-Fence @('-RepoRoot', (New-Tree))
        $r.Exit | Should -Be 0
        $r.Lines.Count | Should -Be 1
        $r.Lines[0] | Should -Be 'PRIVATE FENCE: no deny list given; nothing checked'
    }

    It 'exits 0 the same way on a tree full of planted names' {
        $r = Invoke-Fence @('-RepoRoot', (New-Tree -Extra @{ 'docs/Notes.md' = "QuuxFlourish and zorbex-vault`n" }))
        $r.Exit | Should -Be 0
        $r.Text | Should -Not -Match '\[PrivateFence\]'
    }
}

Describe 'private_fence: the clean tree' {
    It 'passes, with the private submodule skipped and its public parent scanned' {
        $r = Invoke-OnTree
        $r.Exit | Should -Be 0 -Because $r.Text
        $r.Text | Should -Match 'PRIVATE FENCE: CLEAN'
        $r.Text | Should -Match 'repos scanned 2; private submodules skipped: Plugins/PubLib/extern/hidden;'
        $r.Text | Should -Not -Match '\[PrivateFence\]'
    }

    It 'lists the public files and none of the private submodule' {
        $r = Invoke-Fence @('-RepoRoot', (New-Tree), '-DenyList', $script:Deny, '-PrivateRepoList', $script:Private, '-ListFiles')
        $r.Exit | Should -Be 0
        $r.Lines | Should -Contain 'Plugins/PubLib/PubLib.h'
        $r.Lines | Should -Contain 'Source/Game/Game.h'
        $r.Text | Should -Not -Match 'extern/hidden'
    }
}

Describe 'private_fence: a private submodule' {
    It 'is skipped: its files name every entry, yet the tree is clean' {
        (Invoke-OnTree).Exit | Should -Be 0
    }

    It 'is scanned when the private-repo list does not name it, so the skip is what keeps the tree clean' {
        $r = Invoke-OnTree -PrivateList (Join-Path $script:Fx 'no-private-repos.psd1')
        $r.Exit | Should -Be 1
        $r.Lines | Should -Contain "Plugins/PubLib/extern/hidden/README.md:1: [PrivateFence] 'zorbex-vault'"
        $r.Lines | Should -Contain "Plugins/PubLib/extern/hidden/QuuxFlourish.h:0: [PrivateFence] 'QuuxFlourish' (in the path)"
        $r.Text | Should -Match 'private submodules skipped: none'
    }
}

Describe 'private_fence: a planted private name' {
    It 'fails in a public doc, with the file, the line and the entry' {
        $r = Invoke-OnTree -Extra @{ 'docs/Notes.md' = "# Notes`n`nThe styled look comes from QuuxFlourish.`n" }
        $r.Exit | Should -Be 1
        $r.Lines | Should -Contain "docs/Notes.md:3: [PrivateFence] 'QuuxFlourish'"
        $r.Text | Should -Match 'PRIVATE FENCE: FAIL \(1 hit\(s\)\)'
    }

    It 'fails in another case: every entry matches case-insensitively' {
        $r = Invoke-OnTree -Extra @{ 'Source/Game/Tuning.h' = "#pragma once`n// ZZ.TUNE.Amount and quuxflourish`n" }
        $r.Exit | Should -Be 1
        $r.Lines | Should -Contain "Source/Game/Tuning.h:2: [PrivateFence] 'zz.Tune.'"
        $r.Lines | Should -Contain "Source/Game/Tuning.h:2: [PrivateFence] 'QuuxFlourish'"
    }

    It 'fails in a file name' {
        $r = Invoke-OnTree -Extra @{ 'Source/Game/zorbex-vault-notes.txt' = "nothing here`n" }
        $r.Exit | Should -Be 1
        $r.Lines | Should -Contain "Source/Game/zorbex-vault-notes.txt:0: [PrivateFence] 'zorbex-vault' (in the path)"
    }

    It 'fails in a public submodule' {
        $r = Invoke-OnTree -Extra @{ 'Plugins/PubLib/docs/PubLib.md' = "Uses zz.Tune.Speed.`n" }
        $r.Exit | Should -Be 1
        $r.Lines | Should -Contain "Plugins/PubLib/docs/PubLib.md:1: [PrivateFence] 'zz.Tune.'"
    }

    It 'fails in a public .gitmodules that declares a denied repo, even though that submodule is skipped' {
        $decl = "[submodule `"extern/hidden`"]`n`tpath = extern/hidden`n`turl = https://example.invalid/acme/zorbex-vault.git`n"
        $r = Invoke-OnTree -Extra @{ 'Plugins/PubLib/.gitmodules' = $decl }
        $r.Exit | Should -Be 1
        $r.Lines | Should -Contain "Plugins/PubLib/.gitmodules:3: [PrivateFence] 'zorbex-vault'"
        $r.Text | Should -Match 'private submodules skipped: Plugins/PubLib/extern/hidden;'
    }

    It 'is not looked for in a .claude folder of a tree without .git (agent memory, which git ignores)' {
        $r = Invoke-OnTree -Extra @{ '.claude/agent-memory/notes.md' = "QuuxFlourish`n" }
        $r.Exit | Should -Be 0 -Because $r.Text
    }

    It 'is not looked for in a binary file, only in its path' {
        $r = Invoke-OnTree -Extra @{ 'Content/Asset.uasset' = "AB`0CD QuuxFlourish" }
        $r.Exit | Should -Be 0 -Because $r.Text
        $r.Text | Should -Match '1 binary files checked by path only'
    }
}

Describe 'private_fence: usage errors exit 2' {
    It 'refuses a deny list that does not exist' {
        $r = Invoke-Fence @('-RepoRoot', (New-Tree), '-DenyList', (Join-Path $TestDrive 'missing.psd1'), '-PrivateRepoList', $script:Private)
        $r.Exit | Should -Be 2
        $r.Text | Should -Match 'deny list not found'
    }

    It 'refuses a private-repo list that does not exist' {
        $r = Invoke-Fence @('-RepoRoot', (New-Tree), '-DenyList', $script:Deny, '-PrivateRepoList', (Join-Path $TestDrive 'missing.psd1'))
        $r.Exit | Should -Be 2
        $r.Text | Should -Match 'private-repo list not found'
    }

    It 'refuses an entry named twice in different cases' {
        $p = Join-Path $TestDrive 'dup.psd1'
        [IO.File]::WriteAllText($p, "@{ Entries = @('QuuxFlourish', 'quuxflourish') }")
        $r = Invoke-Fence @('-RepoRoot', (New-Tree), '-DenyList', $p, '-PrivateRepoList', $script:Private)
        $r.Exit | Should -Be 2
        $r.Text | Should -Match 'names .quuxflourish. twice'
    }

    It 'refuses a missing RepoRoot' {
        $r = Invoke-Fence @('-RepoRoot', (Join-Path $TestDrive 'nowhere'), '-DenyList', $script:Deny, '-PrivateRepoList', $script:Private)
        $r.Exit | Should -Be 2
    }
}
