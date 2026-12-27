$ErrorActionPreference='Stop'
$targets=@('R9/CaptureR9')
foreach($target in $targets){
    $name=Split-Path $target -Leaf
    $dir=(Resolve-Path (Join-Path $PSScriptRoot (Split-Path $target))).Path
    $start=Get-Date
    $proc=Start-Process D:/Keil5/Core/UV4/UV4.exe -WorkingDirectory $dir -ArgumentList "-r $name.uvproj -j0 -o build.log" -Wait -WindowStyle Hidden -PassThru
    $log=Get-Content "$dir/build.log"
    $log | Select-String 'error|Program Size|Time Elapsed'
    if($proc.ExitCode -gt 1 -or !($log -match '0 Error\(s\)') -or (Get-Item "$dir/out_file/$name.hex").LastWriteTime -lt $start.AddSeconds(-2)){throw "$name build failed"}
}
