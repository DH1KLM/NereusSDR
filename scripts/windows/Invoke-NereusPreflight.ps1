# SPDX-License-Identifier: GPL-3.0-or-later
<#
.SYNOPSIS
    Push a committed revision to the NereusSDR fork and start preflight CI.
.DESCRIPTION
    Run from the feature worktree. The revision is pushed to a dedicated
    branch named codex/preflight/<SHA>, so an open PR is not updated.
    Git Credential Manager supplies the GitHub authorization.
#>
[CmdletBinding()]
param(
    [string]$Repository = (Get-Location).Path,
    [string]$Commit = 'HEAD',
    [switch]$Traversal
)

$ErrorActionPreference = 'Stop'
$fork = 'DH1KLM/NereusSDR'
$forkUrl = "https://github.com/$fork.git"
$api = "https://api.github.com/repos/$fork"

$origin = git -C $Repository remote get-url origin
if ($LASTEXITCODE -ne 0 -or $origin -ne $forkUrl) {
    throw "Select a worktree whose origin is $forkUrl."
}
$sha = git -C $Repository rev-parse --verify --end-of-options "$Commit^{commit}"
if ($LASTEXITCODE -ne 0 -or $sha -notmatch '^[0-9a-f]{40}$') {
    throw "Could not resolve '$Commit' to a commit. Only committed changes are tested."
}

$credential = "protocol=https`nhost=github.com`npath=$fork.git`n`n" |
    git -C $Repository -c credential.helper= -c credential.helper=manager -c credential.interactive=false credential fill
if ($LASTEXITCODE -ne 0) { throw 'No GitHub credential is available in Git Credential Manager.' }
$passwordLine = $credential | Where-Object { $_.StartsWith('password=') } | Select-Object -First 1
if (!$passwordLine -or $passwordLine.Length -le 9) { throw 'Git Credential Manager returned no GitHub token.' }

$branch = "codex/preflight/$sha"
$headers = @{
    Authorization = 'Bearer ' + $passwordLine.Substring(9)
    Accept = 'application/vnd.github+json'
    'X-GitHub-Api-Version' = '2026-03-10'
}
Remove-Variable credential, passwordLine

try {
    $account = Invoke-RestMethod 'https://api.github.com/user' -Headers $headers -TimeoutSec 30
    if ($account.login -ne 'DH1KLM') { throw 'Git Credential Manager did not authenticate as DH1KLM.' }

    git -C $Repository -c credential.helper= -c credential.helper=manager push $forkUrl "${sha}:refs/heads/$branch"
    if ($LASTEXITCODE -ne 0) { throw "Push to $fork/$branch failed. CI has not been started." }

    $body = @{
        ref = 'codex/fork-preflight'
        inputs = @{
            preflight_sha = $sha
            linux_runners = 'github-hosted'
            traversal = $Traversal.IsPresent
        }
    } | ConvertTo-Json -Compress
    try {
        $run = Invoke-RestMethod "$api/actions/workflows/ci.yml/dispatches" -Method Post -Headers $headers -ContentType 'application/json' -Body $body -TimeoutSec 30
    } catch {
        throw "Pushed $fork/$branch, but GitHub did not confirm the workflow dispatch. Check Actions before retrying. $($_.ErrorDetails.Message)"
    }

    [pscustomobject]@{
        Commit = $sha
        Branch = $branch
        Run = $run.html_url
    }
} finally {
    Remove-Variable headers
}
