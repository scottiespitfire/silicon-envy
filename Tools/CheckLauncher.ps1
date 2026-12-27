# Read-only, local workstation check. No shortcuts or game profiles are changed.
$ErrorActionPreference = 'Stop'
$project = Split-Path -Parent $PSScriptRoot
$launcher = Join-Path $project 'Play-VectraReal.cmd'
$icon = Join-Path $project 'Build\Windows\Application.ico'
$name = 'Silicon Envy - GPU Tycoon.lnk'
$desktop = [Environment]::GetFolderPath('DesktopDirectory')
$publicDesktop = [Environment]::GetFolderPath('CommonDesktopDirectory')
$shell = New-Object -ComObject WScript.Shell
$links = @(foreach ($folder in @($desktop, $publicDesktop) | Select-Object -Unique) {
    if ($folder -and (Test-Path -LiteralPath $folder -PathType Container)) {
        Get-ChildItem -LiteralPath $folder -File -Force -Filter '*.lnk' |
            Where-Object { $_.Name -match '^Silicon Envy(?:[ .-]|$)' }
    }
})
if ($links.Count -ne 1 -or $links[0].FullName -ine (Join-Path $desktop $name)) {
    throw "Expected one desktop shortcut named $name. Found $($links.Count) Silicon Envy links."
}
$link = $shell.CreateShortcut($links[0].FullName)
if ($link.TargetPath -ine $launcher -or $link.Arguments -or $link.WorkingDirectory -ine $project) {
    throw 'Desktop target, arguments or working directory do not match this project.'
}
if ($link.IconLocation -ine "$icon,0" -or
    (Get-FileHash -LiteralPath $icon -Algorithm SHA256).Hash -ne 'F29164719082255F73FB6ABBE8D4D3226F7C694B5AAC17A4FED9028C698BFBDC') {
    throw 'Check the desktop icon against the approved Logo 03 Windows icon.'
}
$versionLine = @(Select-String -LiteralPath (Join-Path $project 'Config\DefaultGame.ini') -Pattern '^ProjectVersion=(.+)$')
if ($versionLine.Count -ne 1) { throw 'Expected a single ProjectVersion in DefaultGame.ini.' }
$version = $versionLine[0].Matches[0].Groups[1].Value.Trim()
$commands = Get-Content -LiteralPath $launcher
if ($commands -notcontains "title Silicon Envy - GPU Tycoon $version" -or
    $commands -notcontains 'python "%~dp0Tools\Vectra.py" play' -or
    !(Test-Path -LiteralPath (Join-Path $PSScriptRoot 'Vectra.py') -PathType Leaf)) {
    throw 'The desktop launcher must use the current project version and normal play mode.'
}
Write-Output "OK  Silicon Envy $version | one desktop shortcut | Logo 03 | $launcher"
