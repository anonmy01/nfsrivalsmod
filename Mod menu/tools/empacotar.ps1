param([string]$Dll = 'Mod menu/build/LAN_1590/dxgi.dll')

$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.IO.Compression.FileSystem
$root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
if (-not [IO.Path]::IsPathRooted($Dll)) { $Dll = Join-Path $root $Dll }
$files = [ordered]@{
    'dxgi.dll' = (Get-Item -LiteralPath $Dll).FullName
    'Mod menu/offsets/telemetry_catalog.ini' = (Get-Item -LiteralPath (Join-Path $root 'Mod menu/offsets/telemetry_catalog.ini')).FullName
}
$output = Join-Path $root 'RivalsMod-15.90-alpha.zip'
$temporary = "$output.$([guid]::NewGuid()).tmp"
try {
    $archive = [IO.Compression.ZipFile]::Open($temporary, 'Create')
    try {
        foreach ($key in $files.Keys) {
            $entry = $archive.CreateEntry($key)
            $entry.LastWriteTime = [DateTimeOffset]::new(2000,1,1,0,0,0,[TimeSpan]::Zero)
            $stream = $entry.Open()
            try {
                $source = [IO.File]::OpenRead($files[$key])
                try { $source.CopyTo($stream) } finally { $source.Dispose() }
            } finally { $stream.Dispose() }
        }
    } finally { $archive.Dispose() }
    $archive = [IO.Compression.ZipFile]::OpenRead($temporary)
    try {
        foreach ($key in $files.Keys) {
            $stream = $archive.GetEntry($key).Open()
            try { $hash = (Get-FileHash -InputStream $stream -Algorithm SHA256).Hash }
            finally { $stream.Dispose() }
            if ($hash -ne (Get-FileHash -LiteralPath $files[$key]).Hash) { throw "SHA256 divergente em $key" }
            Write-Output "$hash  $key"
        }
    } finally { $archive.Dispose() }
    Move-Item -LiteralPath $temporary -Destination $output -Force
    Write-Output "[OK] $output"
} finally {
    if (Test-Path -LiteralPath $temporary) { Remove-Item -LiteralPath $temporary }
}
