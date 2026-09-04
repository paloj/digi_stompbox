Add-Type -AssemblyName System.Windows.Forms
Add-Type -AssemblyName System.Drawing

$ErrorActionPreference = "Stop"

$form = New-Object System.Windows.Forms.Form
$form.Text = "Digital Stompbox Debug Console (PowerShell)"
$form.Size = New-Object System.Drawing.Size(1200, 780)
$form.StartPosition = "CenterScreen"

$font = New-Object System.Drawing.Font("Segoe UI", 9)
$form.Font = $font

function Add-Label([string]$text, [int]$x, [int]$y, [int]$w = 120, [int]$h = 24) {
    $lbl = New-Object System.Windows.Forms.Label
    $lbl.Text = $text
    $lbl.Location = New-Object System.Drawing.Point($x, $y)
    $lbl.Size = New-Object System.Drawing.Size($w, $h)
    $form.Controls.Add($lbl)
    return $lbl
}

function Add-Button([string]$text, [int]$x, [int]$y, [int]$w = 100, [int]$h = 28) {
    $btn = New-Object System.Windows.Forms.Button
    $btn.Text = $text
    $btn.Location = New-Object System.Drawing.Point($x, $y)
    $btn.Size = New-Object System.Drawing.Size($w, $h)
    $form.Controls.Add($btn)
    return $btn
}

function Add-Textbox([string]$value, [int]$x, [int]$y, [int]$w = 120, [int]$h = 24) {
    $tb = New-Object System.Windows.Forms.TextBox
    $tb.Text = $value
    $tb.Location = New-Object System.Drawing.Point($x, $y)
    $tb.Size = New-Object System.Drawing.Size($w, $h)
    $form.Controls.Add($tb)
    return $tb
}

$null = Add-Label "Port" 12 14 40
$portCombo = New-Object System.Windows.Forms.ComboBox
$portCombo.Location = New-Object System.Drawing.Point(52, 12)
$portCombo.Size = New-Object System.Drawing.Size(130, 24)
$portCombo.DropDownStyle = "DropDownList"
$form.Controls.Add($portCombo)

$refreshBtn = Add-Button "Refresh" 190 10 80

$null = Add-Label "Baud" 285 14 40
$baudCombo = New-Object System.Windows.Forms.ComboBox
$baudCombo.Location = New-Object System.Drawing.Point(325, 12)
$baudCombo.Size = New-Object System.Drawing.Size(100, 24)
$baudCombo.DropDownStyle = "DropDownList"
$baudCombo.Items.AddRange(@("9600", "57600", "115200", "230400"))
$baudCombo.SelectedItem = "115200"
$form.Controls.Add($baudCombo)

$connectBtn = Add-Button "Connect" 435 10 85
$disconnectBtn = Add-Button "Disconnect" 525 10 90

$statusLblTitle = Add-Label "Status:" 630 14 45
$statusLbl = Add-Label "Disconnected" 680 14 460

$lineY = 50
$null = Add-Label "Tap ms" 12 $lineY 55
$tapMsTb = Add-Textbox "20" 68 $lineY 60
$tapBtn = Add-Button "Send Tap" 135 $lineY 85

$null = Add-Label "Auto taps" 235 $lineY 65
$tapCountTb = Add-Textbox "10" 302 $lineY 60
$null = Add-Label "Interval ms" 370 $lineY 70
$tapIntervalTb = Add-Textbox "400" 445 $lineY 70
$autoTapBtn = Add-Button "Run Auto" 520 $lineY 85

$null = Add-Label "Sample" 620 $lineY 52
$sampleCombo = New-Object System.Windows.Forms.ComboBox
$sampleCombo.Location = New-Object System.Drawing.Point(675, $lineY)
$sampleCombo.Size = New-Object System.Drawing.Size(220, 24)
$sampleCombo.DropDownStyle = "DropDownList"
$sampleCombo.Items.AddRange(@(
    "kick_22050_8bit",
    "kick_22050_16bit",
    "kick_44100_8bit",
    "kick_44100_16bit",
    "snare_22050_8bit",
    "snare_22050_16bit",
    "snare_44100_8bit",
    "snare_44100_16bit"
))
$sampleCombo.SelectedIndex = 0
$form.Controls.Add($sampleCombo)

$sampleBtn = Add-Button "Send Sample" 900 $lineY 95

$null = Add-Label "Custom" 1002 $lineY 50
$customTb = Add-Textbox "" 1055 $lineY 90
$sendCustomBtn = Add-Button "Send" 1148 $lineY 45

$metricsY = 88
$groupMetrics = New-Object System.Windows.Forms.GroupBox
$groupMetrics.Text = "Live Metrics"
$groupMetrics.Location = New-Object System.Drawing.Point(12, $metricsY)
$groupMetrics.Size = New-Object System.Drawing.Size(1170, 74)
$form.Controls.Add($groupMetrics)

function Add-Metric([string]$title, [int]$x) {
    $l1 = New-Object System.Windows.Forms.Label
    $l1.Text = "${title}:"
    $l1.Location = New-Object System.Drawing.Point($x, 30)
    $l1.Size = New-Object System.Drawing.Size(120, 24)
    $groupMetrics.Controls.Add($l1)

    $l2 = New-Object System.Windows.Forms.Label
    $l2.Text = "-"
    $l2.Location = New-Object System.Drawing.Point(($x + 122), 30)
    $l2.Size = New-Object System.Drawing.Size(80, 24)
    $groupMetrics.Controls.Add($l2)
    return $l2
}

$hitsLbl = Add-Metric "Hits" 15
$trigLbl = Add-Metric "Triggers" 220
$firstLbl = Add-Metric "FirstOut" 430
$meanLbl = Add-Metric "Mean(ms)" 620
$minLbl = Add-Metric "Min(ms)" 800
$maxLbl = Add-Metric "Max(ms)" 965

$resetMetricsBtn = Add-Button "Reset Metrics" 12 170 110
$startCaptureBtn = Add-Button "Start Capture" 130 170 100
$stopCaptureBtn = Add-Button "Stop Capture" 238 170 100
$clearLogBtn = Add-Button "Clear Log" 346 170 85

$captureLbl = Add-Label "No capture file" 445 174 735

$logBox = New-Object System.Windows.Forms.TextBox
$logBox.Multiline = $true
$logBox.ScrollBars = "Both"
$logBox.WordWrap = $false
$logBox.Location = New-Object System.Drawing.Point(12, 205)
$logBox.Size = New-Object System.Drawing.Size(1170, 530)
$logBox.Font = New-Object System.Drawing.Font("Consolas", 9)
$form.Controls.Add($logBox)

$script:serialPort = $null
$script:captureWriter = $null
$script:lastDetectTs = $null
$script:latencies = New-Object System.Collections.Generic.List[double]
$script:hits = 0
$script:triggers = 0
$script:firstOutputs = 0

function Append-Log([string]$line) {
    if ([string]::IsNullOrWhiteSpace($line)) { return }

    $stamp = [DateTime]::Now.ToString("HH:mm:ss.fff")
    $full = "[$stamp] $line"
    $logBox.AppendText($full + [Environment]::NewLine)

    if ($script:captureWriter -ne $null) {
        $script:captureWriter.WriteLine($line)
        $script:captureWriter.Flush()
    }

    Parse-Event $line
}

function Update-Metrics {
    $hitsLbl.Text = $script:hits
    $trigLbl.Text = $script:triggers
    $firstLbl.Text = $script:firstOutputs

    if ($script:latencies.Count -gt 0) {
        $mean = ($script:latencies | Measure-Object -Average).Average
        $min = ($script:latencies | Measure-Object -Minimum).Minimum
        $max = ($script:latencies | Measure-Object -Maximum).Maximum
        $meanLbl.Text = "{0:N3}" -f $mean
        $minLbl.Text = "{0:N3}" -f $min
        $maxLbl.Text = "{0:N3}" -f $max
    } else {
        $meanLbl.Text = "-"
        $minLbl.Text = "-"
        $maxLbl.Text = "-"
    }
}

function Parse-Event([string]$line) {
    $ts = $null
    if ($line -match "\[(\d+)\]") {
        $ts = [int64]$matches[1]
    }

    if ($line -match "DETECTOR" -and $line -match "Hit detected") {
        $script:hits++
        if ($ts -ne $null) {
            $script:lastDetectTs = $ts
        }
    }

    if ($line -match "AUDIO" -and $line -match "Triggered sample playback") {
        $script:triggers++
    }

    if ($line -match "AUDIO" -and $line -match "First sample output") {
        $script:firstOutputs++
        if ($ts -ne $null -and $script:lastDetectTs -ne $null -and $ts -ge $script:lastDetectTs) {
            $latMs = ($ts - $script:lastDetectTs) / 1000.0
            $script:latencies.Add([double]$latMs)
        }
    }

    Update-Metrics
}

function Refresh-Ports {
    $ports = [System.IO.Ports.SerialPort]::GetPortNames() | Sort-Object
    $portCombo.Items.Clear()
    foreach ($p in $ports) {
        [void]$portCombo.Items.Add($p)
    }
    if ($portCombo.Items.Count -gt 0) {
        $portCombo.SelectedIndex = 0
    }
}

function Send-Command([string]$cmd) {
    if ($script:serialPort -eq $null -or -not $script:serialPort.IsOpen) {
        [System.Windows.Forms.MessageBox]::Show("Connect to device first.", "Not Connected") | Out-Null
        return
    }

    try {
        $script:serialPort.WriteLine($cmd)
        Append-Log "[GUI->DEV] $cmd"
    } catch {
        Append-Log "[GUI] Send failed: $($_.Exception.Message)"
    }
}

$pollTimer = New-Object System.Windows.Forms.Timer
$pollTimer.Interval = 40
$pollTimer.Add_Tick({
    if ($script:serialPort -ne $null -and $script:serialPort.IsOpen) {
        try {
            while ($script:serialPort.BytesToRead -gt 0) {
                $line = $script:serialPort.ReadLine()
                if (-not [string]::IsNullOrWhiteSpace($line)) {
                    Append-Log $line.Trim()
                }
            }
        } catch {
            # Ignore transient read timeout errors.
        }
    }
})
$pollTimer.Start()

$refreshBtn.Add_Click({ Refresh-Ports })

$connectBtn.Add_Click({
    try {
        if ($script:serialPort -ne $null -and $script:serialPort.IsOpen) {
            $script:serialPort.Close()
        }

        if (-not $portCombo.SelectedItem) {
            [System.Windows.Forms.MessageBox]::Show("Select a COM port first.", "Port Required") | Out-Null
            return
        }

        $portName = [string]$portCombo.SelectedItem
        $baud = [int]$baudCombo.SelectedItem

        $script:serialPort = New-Object System.IO.Ports.SerialPort($portName, $baud)
        $script:serialPort.ReadTimeout = 40
        $script:serialPort.NewLine = "`n"
        $script:serialPort.Open()

        $statusLbl.Text = "Connected: $portName @ $baud"
        Append-Log "[GUI] Connected to $portName @ $baud"
    } catch {
        [System.Windows.Forms.MessageBox]::Show($_.Exception.Message, "Connect Failed") | Out-Null
    }
})

$disconnectBtn.Add_Click({
    try {
        if ($script:serialPort -ne $null -and $script:serialPort.IsOpen) {
            $script:serialPort.Close()
            Append-Log "[GUI] Disconnected"
        }
    } catch {}
    $statusLbl.Text = "Disconnected"
})

$tapBtn.Add_Click({
    $d = $tapMsTb.Text.Trim()
    if ($d -notmatch "^\d+$") {
        [System.Windows.Forms.MessageBox]::Show("Tap duration must be an integer.", "Invalid Value") | Out-Null
        return
    }
    Send-Command "T$d"
})

$autoTapBtn.Add_Click({
    $d = $tapMsTb.Text.Trim()
    $n = $tapCountTb.Text.Trim()
    $i = $tapIntervalTb.Text.Trim()

    if ($d -notmatch "^\d+$" -or $n -notmatch "^\d+$" -or $i -notmatch "^\d+$") {
        [System.Windows.Forms.MessageBox]::Show("Tap duration, count, and interval must be integers.", "Invalid Values") | Out-Null
        return
    }

    $duration = [int]$d
    $count = [int]$n
    $interval = [int]$i

    [System.Threading.Tasks.Task]::Run({
        param($countArg, $durArg, $intArg)
        for ($k = 1; $k -le $countArg; $k++) {
            $form.BeginInvoke([Action]{ Send-Command "T$durArg" }) | Out-Null
            $form.BeginInvoke([Action]{ Append-Log "[GUI] Auto tap sent" }) | Out-Null
            Start-Sleep -Milliseconds ([Math]::Max(10, $intArg))
        }
    }, @($count, $duration, $interval)) | Out-Null
})

$sampleBtn.Add_Click({
    if (-not $sampleCombo.SelectedItem) { return }
    $profile = [string]$sampleCombo.SelectedItem
    Send-Command "S$profile"
})

$sendCustomBtn.Add_Click({
    $cmd = $customTb.Text.Trim()
    if ([string]::IsNullOrWhiteSpace($cmd)) { return }
    Send-Command $cmd
    $customTb.Text = ""
})

$resetMetricsBtn.Add_Click({
    $script:lastDetectTs = $null
    $script:latencies.Clear()
    $script:hits = 0
    $script:triggers = 0
    $script:firstOutputs = 0
    Update-Metrics
})

$startCaptureBtn.Add_Click({
    $dlg = New-Object System.Windows.Forms.SaveFileDialog
    $dlg.Filter = "Log files (*.log)|*.log|Text files (*.txt)|*.txt|All files (*.*)|*.*"
    $dlg.DefaultExt = "log"

    if ($dlg.ShowDialog() -eq [System.Windows.Forms.DialogResult]::OK) {
        if ($script:captureWriter -ne $null) {
            $script:captureWriter.Close()
            $script:captureWriter = $null
        }
        $script:captureWriter = New-Object System.IO.StreamWriter($dlg.FileName, $false, [System.Text.Encoding]::UTF8)
        $captureLbl.Text = $dlg.FileName
        Append-Log "[GUI] Capture started: $($dlg.FileName)"
    }
})

$stopCaptureBtn.Add_Click({
    if ($script:captureWriter -ne $null) {
        Append-Log "[GUI] Capture stopped"
        $script:captureWriter.Close()
        $script:captureWriter = $null
    }
    $captureLbl.Text = "No capture file"
})

$clearLogBtn.Add_Click({
    $logBox.Clear()
})

$form.Add_FormClosing({
    $pollTimer.Stop()

    if ($script:captureWriter -ne $null) {
        $script:captureWriter.Close()
        $script:captureWriter = $null
    }

    if ($script:serialPort -ne $null -and $script:serialPort.IsOpen) {
        $script:serialPort.Close()
    }
})

Refresh-Ports
Update-Metrics
[void]$form.ShowDialog()
