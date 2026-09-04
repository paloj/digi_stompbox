param(
    [string]$PythonExe = "python",
    [switch]$InstallDeps,
    [ValidateSet("auto", "python", "powershell")]
    [string]$GuiBackend = "auto"
)

$ErrorActionPreference = "Stop"
$scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
Set-Location $scriptDir

function Get-PreferredPython {
    param([string]$RequestedExe)

    # If caller provided an explicit absolute path, honor it.
    if (-not [string]::IsNullOrWhiteSpace($RequestedExe) -and (Test-Path $RequestedExe)) {
        return (Resolve-Path $RequestedExe).Path
    }

    $candidates = New-Object System.Collections.Generic.List[string]

    # Common standard installs first (user + machine).
    $common = @(
        "C:\Python313\python.exe",
        "C:\Python312\python.exe",
        "C:\Python311\python.exe",
        "C:\Python310\python.exe",
        "$env:LocalAppData\Programs\Python\Python313\python.exe",
        "$env:LocalAppData\Programs\Python\Python312\python.exe",
        "$env:LocalAppData\Programs\Python\Python311\python.exe",
        "$env:LocalAppData\Programs\Python\Python310\python.exe"
    )

    foreach ($p in $common) {
        if (Test-Path $p) {
            $candidates.Add($p)
        }
    }

    # PATH-provided Python executables (excluding PlatformIO).
    try {
        $pathPythons = Get-Command python -All -ErrorAction Stop |
            Select-Object -ExpandProperty Source -Unique |
            Where-Object { $_ -notmatch "\\.platformio\\penv\\" }
        foreach ($p in $pathPythons) {
            if (Test-Path $p) {
                $candidates.Add($p)
            }
        }
    } catch {
        # Ignore when no python exists in PATH.
    }

    # Last-resort: requested name if resolvable.
    try {
        $resolved = (Get-Command $RequestedExe -ErrorAction Stop).Source
        if ($resolved -and $resolved -notmatch "\\.platformio\\penv\\") {
            $candidates.Add($resolved)
        }
    } catch {
        # Ignore missing command.
    }

    $unique = $candidates | Select-Object -Unique
    if ($unique.Count -gt 0) {
        return $unique[0]
    }

    return $null
}

$ResolvedPython = Get-PreferredPython -RequestedExe $PythonExe

if ($InstallDeps) {
    if ($ResolvedPython) {
        Write-Host "Installing GUI dependencies using: $ResolvedPython"
        & $ResolvedPython -m pip install -r .\requirements.txt
    } else {
        Write-Host "No standard Python interpreter found for dependency install."
        Write-Host "You can still use the native PowerShell GUI backend."
    }
}

function Test-PythonTk {
    param([string]$Exe)

    try {
        & $Exe -c "import tkinter" *> $null
        return ($LASTEXITCODE -eq 0)
    } catch {
        return $false
    }
}

$launchPython = $false

if ($GuiBackend -eq "python") {
    $launchPython = ($ResolvedPython -and (Test-PythonTk -Exe $ResolvedPython))
} elseif ($GuiBackend -eq "powershell") {
    $launchPython = $false
} else {
    if ($ResolvedPython) {
        $launchPython = Test-PythonTk -Exe $ResolvedPython
    } else {
        $launchPython = $false
    }
}

if ($launchPython) {
    Write-Host "Launching Digital Stompbox Windows GUI (Python Tk) using: $ResolvedPython"
    & $ResolvedPython .\stompbox_debug_gui.py
} else {
    if ($GuiBackend -eq "python" -and -not $ResolvedPython) {
        Write-Host "Python backend requested, but no standard Python interpreter was found."
        Write-Host "Falling back to native PowerShell GUI."
    } elseif ($GuiBackend -eq "python") {
        Write-Host "Python backend requested, but tkinter is not available in this interpreter: $ResolvedPython"
        Write-Host "Falling back to native PowerShell GUI."
    } elseif ($GuiBackend -eq "auto") {
        if ($ResolvedPython) {
            Write-Host "tkinter not available in selected Python interpreter: $ResolvedPython"
        } else {
            Write-Host "No standard Python interpreter found."
        }
        Write-Host "Launching native PowerShell GUI fallback."
    }

    & powershell -ExecutionPolicy Bypass -File .\stompbox_debug_gui.ps1
}
