# Read-only by default. -Sync creates or renames this checkout's desktop link.
[CmdletBinding(SupportsShouldProcess)]
param([switch]$Sync)

$ErrorActionPreference = 'Stop'
$project = Split-Path -Parent $PSScriptRoot
$launcher = Join-Path $project 'Play-VectraReal.cmd'
$icon = Join-Path $project 'Build\Windows\Application.ico'
$versionLine = @(Select-String -LiteralPath (Join-Path $project 'Config\DefaultGame.ini') -Pattern '^ProjectVersion=(.+)$')
if ($versionLine.Count -ne 1) { throw 'Expected a single ProjectVersion in DefaultGame.ini.' }
$version = $versionLine[0].Matches[0].Groups[1].Value.Trim()
if ($version -notmatch '^\d+\.\d+\.\d+$') { throw 'Invalid project version.' }
$number = $version
$revision = @(Select-String -LiteralPath (Join-Path $project 'Config\DefaultGame.ini') -Pattern '^Revision=(.+)$')
if ($revision.Count) {
    if ($revision.Count -ne 1 -or $revision[0].Matches[0].Groups[1].Value.Trim() -notmatch '^R[1-9][0-9]*$') { throw 'Invalid project revision.' }
    $version += ' ' + $revision[0].Matches[0].Groups[1].Value.Trim()
}
$name = "Silicon Envy $version - GPU Tycoon.lnk"
$caption = "Play Silicon Envy $version - GPU Tycoon"

$desktop = [Environment]::GetFolderPath('DesktopDirectory')
$publicDesktop = [Environment]::GetFolderPath('CommonDesktopDirectory')
if (!$desktop -or !(Test-Path -LiteralPath $desktop -PathType Container)) { throw 'Desktop unavailable.' }
$destination = Join-Path $desktop $name
$shell = New-Object -ComObject WScript.Shell
function Get-StudioLinks {
    foreach ($folder in @($desktop, $publicDesktop) | Select-Object -Unique) {
        if ($folder -and (Test-Path -LiteralPath $folder -PathType Container)) {
            Get-ChildItem -LiteralPath $folder -File -Force -Filter '*.lnk' |
                Where-Object { $_.Name -match '^Silicon Envy(?:[ .-]|$)' }
        }
    }
}
$commands = Get-Content -LiteralPath $launcher
if ($commands -notcontains "title Silicon Envy - GPU Tycoon $number" -or
    $commands -notcontains 'python "%~dp0Tools\Vectra.py" play' -or
    !(Test-Path -LiteralPath (Join-Path $PSScriptRoot 'Vectra.py') -PathType Leaf)) {
    throw 'The desktop launcher must use the current project version and normal play mode.'
}
if ((Get-FileHash -LiteralPath $icon -Algorithm SHA256).Hash -ne 'F29164719082255F73FB6ABBE8D4D3226F7C694B5AAC17A4FED9028C698BFBDC') {
    throw 'Check the approved Logo 03 Windows icon.'
}
$links = @(Get-StudioLinks)
if ($links.Count -gt 1) { throw 'More than one Silicon Envy shortcut exists. Resolve the duplicate first.' }
if ($links.Count -eq 1) {
    $existing = $links[0]
    if ($existing.DirectoryName -ine $desktop -or ($existing.Attributes -band [IO.FileAttributes]::ReparsePoint)) {
        throw 'The existing link is shared or redirected. It was left untouched.'
    }
    $link = $shell.CreateShortcut($existing.FullName)
    if ($link.TargetPath -ine $launcher -or $link.Arguments -or $link.WorkingDirectory -ine $project) {
        throw 'Existing link targets another checkout or has custom arguments. It was left untouched.'
    }
}
if ($Sync -and (!$links.Count -or $existing.FullName -ine $destination -or
    $link.Description -cne $caption -or $link.IconLocation -ine "$icon,0")) {
    if (!$PSCmdlet.ShouldProcess($destination, 'Sync versioned desktop launcher')) { return }
    if (!$links.Count -and (Test-Path -LiteralPath $destination)) {
        throw 'The destination is already in use.'
    }
    if ($links.Count -and $existing.FullName -ine $destination) {
        Rename-Item -LiteralPath $existing.FullName -NewName $name
    }
    $link = $shell.CreateShortcut($destination)
    if (!$links.Count) { $link.WindowStyle = 7 }
    $link.TargetPath = $launcher
    $link.WorkingDirectory = $project
    $link.IconLocation = "$icon,0"
    $link.Description = $caption
    $link.Save()
    $links = @(Get-StudioLinks)
}
if ($links.Count -ne 1 -or $links[0].FullName -ine $destination) {
    throw "Expected $name. Run .\Tools\CheckLauncher.ps1 -Sync from the current checkout."
}
$link = $shell.CreateShortcut($destination)
if ($link.TargetPath -ine $launcher -or $link.Arguments -or $link.WorkingDirectory -ine $project -or
    $link.Description -cne $caption -or $link.IconLocation -ine "$icon,0") {
    throw 'Desktop target, version, arguments, working directory or logo did not match.'
}
Write-Output "OK  $name | one desktop shortcut | Logo 03 | $launcher"
