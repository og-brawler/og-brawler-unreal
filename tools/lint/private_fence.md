<!-- SPDX-License-Identifier: MPL-2.0 -->
# Private fence (`private_fence.ps1`)

This repository is public. Some work built on it is not: private plugins mounted from an `Extensions` folder next to
the clone, and private repositories beside it. Public text must never name a private repository, file, identifier or
console variable. `private_fence.ps1` checks that, against a deny list that the private side keeps. The script itself
names nothing private and holds no default list.

```pwsh
pwsh -NoProfile -File tools/lint/private_fence.ps1                                   # a public clone: nothing to check
pwsh -NoProfile -File tools/lint/private_fence.ps1 -DenyList <list.psd1>            # this tree
pwsh -NoProfile -File tools/lint/private_fence.ps1 -RepoRoot <tree> -DenyList <list.psd1> [-PrivateRepoList <psd1>] [-ListFiles]
pwsh -NoProfile -Command "Invoke-Pester tools/lint/tests/private_fence.Tests.ps1 -Output Detailed"
```

| Parameter | Default | Purpose |
|---|---|---|
| `-RepoRoot` | two levels above the script | the public tree to scan |
| `-DenyList` | none | the deny list (below); without it nothing is checked |
| `-PrivateRepoList` | `~/.og-tools/private-repos.psd1` | the og-tools private-repo list: submodules whose remote it names are skipped |
| `-ListFiles` | off | print the scanned files (paths relative to `-RepoRoot`) and exit 0 |

## Exit codes and output

| Exit | When | Output |
|---|---|---|
| 0 | no `-DenyList` | exactly one line: `PRIVATE FENCE: no deny list given; nothing checked` |
| 0 | no entry found | the two summary lines, then `PRIVATE FENCE: CLEAN` |
| 1 | an entry found | one line per hit, the summary lines, then `PRIVATE FENCE: FAIL (<n> hit(s))` |
| 2 | usage | `PRIVATE FENCE: usage: <reason>`: a missing `-RepoRoot`, a missing or unreadable deny list or private-repo list, a list with another key, an empty, padded or repeated entry, a `.gitmodules` section without a path or url, or a relative submodule url |

A hit is `<file>:<line>: [PrivateFence] '<entry>'`, the file relative to `-RepoRoot` with `/`. An entry found in a
file's path prints line `0` and ` (in the path)`. A line that holds two entries prints two hits, and so does a line
where one entry contains another.

The summary lines name the number of repositories scanned, the private submodules skipped, any submodule that is
declared but not checked out, the number of entries, the text files read and the binary files checked by path only.

## The deny list

A PowerShell data file with one key:

```pwsh
@{
    Entries = @(
        'some-private-repo'
        'SomePrivateType'
        'some.Cvar.Prefix.'
    )
}
```

- Every entry is a **literal**, never a pattern, and matches **anywhere** in a line or a path: a repository name, a
  file name, an identifier, a console-variable prefix or a path fragment.
- Every entry matches **case-insensitively** (ordinal), so `SomePrivateType` also catches `someprivatetype`. Two
  entries that differ only in case are a usage error.
- The list lives in a private repository, with the reason for each entry. It must not hold words that public text
  uses for other things: a hit has to mean a leak.

## What it scans

- **Repositories.** `-RepoRoot` and, recursively, every submodule each repository's `.gitmodules` declares, except the
  private ones (G-02). A submodule is private when its url, after normalising, is on the private-repo list, or its
  folder is. Urls are normalised as og-tools does: `https://host/owner/repo`, `ssh://git@host/owner/repo` and
  `git@host:owner/repo` are equal, and case and a trailing `.git` do not matter.
- **Files of a repository.** With a `.git` folder or file at its root: `git ls-files --cached --others
  --exclude-standard` (read-only), so tracked files and new files git does not ignore. Without one (a copy, a
  fixture): every file below it, skipping folders named `.git`, `Binaries`, `Intermediate`, `Saved`,
  `DerivedDataCache`, `.vs` and `.claude` (agent memory, ignored by git here, as in the doc anchor lint), links, and
  the folders of its submodules. The walk does not read `.gitignore`: other ignored files in a copy are read too.
- **Text.** A file with a NUL byte in its first 8000 bytes is binary: only its path is checked. Every other file is
  read as UTF-8 and checked line by line, and its path too.
- A public repository's `.gitmodules` is ordinary text. A declaration of a private submodule whose name is on the
  deny list is a hit, even though that submodule's files are skipped: declaring it names it.

## Other lints and private folders

A private plugin sits in `../Extensions/<plugin>/` (mounted through `AdditionalPluginDirectories` in
`OGBrawlerUnreal.uproject`), and a private repository sits beside the clone; after the move to a parent folder, the
old paths are junctions. Every lint in this folder resolves its scan roots below `-RepoRoot`, reads no file above it
and never reads `OGBrawlerUnreal.uproject`. So no lint can reach a private folder, and none has an exclusion for one.
Each lint's output was measured equal with and without a private plugin and a private repository next to a frozen
copy of this tree, and with the tree reached through a junction (timings aside). The one public script that does
reach `Extensions` is `measure_bandwidth.ps1`, which is not a lint: it launches the editor, which mounts the plugins
there.

Links inside the tree are another matter: `configurability_lint.ps1`, `engine_lane_fence.ps1` and the source index of
`doc_anchor_lint.ps1` follow a junction placed inside a scan root (measured), and this fence does not. Neither layout
puts a link inside the tree, so none is excluded; do not link a private folder into this tree.

A private submodule that is part of this tree (one is declared today) is read by the lints that scan `Plugins/`, as
every public file is; this fence skips it, because its own text may name private things. In a clone where that
submodule is empty, `doc_anchor_lint.ps1` (its anchors and its docs tier), `module_tier_lint.ps1` (its node) and
`clang_header_probe.ps1` (its include root) fail (measured).

## Guards

### G-01 — No deny list is a clean run

**Tag site:** `private_fence.ps1`, on the `if (-not $DenyList)` branch.

⛔ Do not make a run without `-DenyList` fail, warn or look for a default list. A public clone has no list, and its
lints must pass there; a default path would also name a private location in public code. The branch prints one line
and exits 0. **If it moves** below the parameter checks, a public clone with an unusual layout exits 2 instead.

### G-02 — Private submodules are skipped

**Tag site:** `private_fence.ps1`, on the line that skips a submodule on the private-repo list.

⛔ Do not remove or narrow the skip. A private submodule is free to name private things, so scanning it would report
its own text as leaks and the fence could never pass on this tree. **If it moves** after the queueing of submodules,
the private submodule is scanned.

### G-03 — Entries match case-insensitively

**Tag site:** `private_fence.ps1`, on the comparison in `Find-Entries`.

⛔ Do not make the comparison case-sensitive or a regex. A leak in another case (`someprivatetype` in a log string, a
path on a case-insensitive file system) is still a leak, and an entry with `.` or `\` in it must mean itself.

## Tests

`tests/private_fence.Tests.ps1` builds small trees in `TestDrive:` from `tests/fixtures/private_fence/clean.tree.txt`
(sections `>>> <path>`, as in the module tier fixtures) and runs the script against the made-up deny list
`deny.psd1` and the made-up private-repo lists `private-repos.psd1` and `no-private-repos.psd1`. The fixtures use
invented names only. The cases: no deny list prints the one line and exits 0; the clean tree passes and its private
submodule is skipped; the same tree fails when the private-repo list does not name that submodule; a planted entry
fails in a public doc, in another case, in a file name, in a public submodule and in a `.gitmodules` declaration; a
binary file is checked by path only; and the usage errors exit 2. The fixtures have no `.git`, so the tests exercise
the walk; the `git ls-files` path is exercised by every run on a clone.
