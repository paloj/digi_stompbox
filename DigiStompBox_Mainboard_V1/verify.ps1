# Run in the Mainboard V1 folder with the KiCad editors closed.
$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
$cli = "$env:LOCALAPPDATA\Programs\KiCad\11.0\bin\kicad-cli.exe"
if (!(Test-Path $cli)) { $cli = (Get-Command kicad-cli).Source }
$n = 'DigiStompBox_Mainboard_V1_1'
New-Item -ItemType Directory -Force build | Out-Null
function Invoke-BoardCheck {
    & $cli @args
    if ($LASTEXITCODE) { throw "KiCad error $LASTEXITCODE" }
}
Invoke-BoardCheck sch erc --exit-code-violations -o build/erc.txt "$n.kicad_sch"
Invoke-BoardCheck pcb drc --refill-zones --schematic-parity --exit-code-violations -o build/drc.txt "$n.kicad_pcb"
Invoke-BoardCheck sch export netlist --format kicadxml -o build/net.xml "$n.kicad_sch"
Invoke-BoardCheck sch export pdf -o build/sch.pdf "$n.kicad_sch"
Invoke-BoardCheck pcb render --width 1000 --height 800 --zoom 1.15 -o build/front.png "$n.kicad_pcb"
python check.py
if ($LASTEXITCODE) { throw "Netlist check failed" }

python inventory.py
if ($LASTEXITCODE) { throw "Pin allocation check failed" }
