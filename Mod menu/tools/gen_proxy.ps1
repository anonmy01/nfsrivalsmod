# tools\gen_proxy.ps1
# Gera build\gen\proxy.def, build\gen\proxy_stubs.asm e build\gen\proxy_names.h
# a partir de docs\dxgi_exports.txt (dumpbin /exports da dxgi.dll REAL do sistema).
# Compativel com Windows PowerShell 5.1 (usado pelo build.bat).
$ErrorActionPreference = 'Stop'

$root    = Split-Path -Parent $PSScriptRoot
$exports = Join-Path $root 'docs\dxgi_exports.txt'
$genDir  = Join-Path $root 'build\gen'

if (-not (Test-Path -LiteralPath $exports)) {
    Write-Output ("[ERRO] arquivo de exportacoes nao encontrado: " + $exports)
    exit 1
}
New-Item -ItemType Directory -Force -Path $genDir | Out-Null

$names = New-Object System.Collections.Generic.List[string]
foreach ($line in [System.IO.File]::ReadAllLines($exports)) {
    # linhas de exportacao do dumpbin:  <ordinal> <hint> <RVA> <nome>
    if ($line -match '^\s*(\d+)\s+([0-9A-Fa-f]+)\s+([0-9A-Fa-f]+)\s+(\S+)\s*$') {
        $name = $Matches[4]
        if ($name -like '*=*') {
            Write-Output ("[ERRO] exportacao com forwarder/inalvo inesperado: " + $name + " - pare e pergunte ao usuario.")
            exit 1
        }
        $names.Add($name)
    }
}

if ($names.Count -eq 0) {
    Write-Output '[ERRO] nenhum nome de exportacao reconhecido em dxgi_exports.txt'
    exit 1
}
$dup = @($names | Group-Object | Where-Object { $_.Count -gt 1 })
if ($dup.Count -gt 0) {
    Write-Output '[ERRO] nomes duplicados na lista de exportacoes:'
    $dup | ForEach-Object { Write-Output ('  ' + $_.Name) }
    exit 1
}

# ---------------- proxy.def ----------------
$def = New-Object System.Text.StringBuilder
[void]$def.AppendLine('; gerado automaticamente por tools\gen_proxy.ps1 - NAO editar a mao')
[void]$def.AppendLine('; fonte: docs\dxgi_exports.txt (dumpbin /exports C:\Windows\System32\dxgi.dll)')
[void]$def.AppendLine('EXPORTS')
foreach ($n in $names) { [void]$def.AppendLine('    ' + $n) }
[System.IO.File]::WriteAllText((Join-Path $genDir 'proxy.def'), $def.ToString())

# ---------------- proxy_stubs.asm ----------------
$asm = New-Object System.Text.StringBuilder
[void]$asm.AppendLine('; gerado automaticamente por tools\gen_proxy.ps1 - NAO editar a mao')
[void]$asm.AppendLine('; cada stub salta para a funcao real na tabela g_nfsmod_procs (preenchida em proxy.cpp)')
[void]$asm.AppendLine('.code')
[void]$asm.AppendLine('EXTERN g_nfsmod_procs:QWORD')
$i = 0
foreach ($n in $names) {
    [void]$asm.AppendLine($n + ' PROC')
    [void]$asm.AppendLine('    jmp QWORD PTR [g_nfsmod_procs + 8*' + $i + ']')
    [void]$asm.AppendLine($n + ' ENDP')
    $i++
}
[void]$asm.AppendLine('END')
[System.IO.File]::WriteAllText((Join-Path $genDir 'proxy_stubs.asm'), $asm.ToString())

# ---------------- proxy_names.h ----------------
$h = New-Object System.Text.StringBuilder
[void]$h.AppendLine('// gerado automaticamente por tools\gen_proxy.ps1 - NAO editar a mao')
[void]$h.AppendLine('#pragma once')
[void]$h.AppendLine('#include <cstddef>')
[void]$h.AppendLine('namespace nfsmod::proxy {')
[void]$h.AppendLine('inline constexpr size_t kProxyNameCount = ' + $names.Count + ';')
[void]$h.AppendLine('inline constexpr const char* const kProxyNames[kProxyNameCount] = {')
foreach ($n in $names) { [void]$h.AppendLine('    "' + $n + '",') }
[void]$h.AppendLine('};')
[void]$h.AppendLine('} // namespace nfsmod::proxy')
[System.IO.File]::WriteAllText((Join-Path $genDir 'proxy_names.h'), $h.ToString())

Write-Output ('[OK] ' + $names.Count + ' exportacoes processadas')
Write-Output ('[OK] gerados: proxy.def, proxy_stubs.asm, proxy_names.h em ' + $genDir)
exit 0
