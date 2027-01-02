# Inventário local somente leitura. Consulta pública opcional, sem executar o jogo ou o Turbo.
[CmdletBinding()]
param(
    [ValidateSet('A','B')][string]$Posto='A',
    [switch]$ConsultarGitHub
)
$ErrorActionPreference='Stop'
$base=Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$estudada='e12fb73b11c1a27fa3a8c682db283608087f534a'
function Get-N1Estado([string]$Publica,[string]$Estudada) {
    if ($Publica -notmatch '^[0-9a-f]{40}$') {return 'SEM_CONSULTA_CONFIRMADA'}
    if ($Publica -eq $Estudada) {return 'BLOQUEADA_REQUER_EA_APP'}
    return 'REVISAR_NOVA_REVISAO'
}
function Read-N1Arquivo([string]$Relativo) {
    $arquivo=Join-Path $base $Relativo
    if (!(Test-Path -LiteralPath $arquivo -PathType Leaf)) {
        return [ordered]@{arquivo=$Relativo;estado='AUSENTE'}
    }
    try {
        $item=Get-Item -LiteralPath $arquivo
        $hash=(Get-FileHash -LiteralPath $arquivo -Algorithm SHA256).Hash
        return [ordered]@{arquivo=$Relativo;estado='LIDO';versao=$item.VersionInfo.FileVersion;bytes=$item.Length;sha256=$hash}
    } catch {
        return [ordered]@{arquivo=$Relativo;estado='ERRO_LEITURA'}
    }
}
$publica=''
if ($ConsultarGitHub) {
    try {
        $linha=git ls-remote --exit-code https://github.com/Turbotoster7/TurboRivals.git refs/heads/main
        if ($LASTEXITCODE -eq 0 -and $linha -match '^([a-f0-9]{40})\s+refs/heads/main$') {$publica=$Matches[1]}
    } catch { $publica='' }
}
$itens=@(foreach ($nome in 'NFS14.exe','dxgi.dll','lan/Direto/TurboRivals/TurboRivals.exe','lan/DiretoLocal/TurboRivals/TurboRivals.exe') {
    Read-N1Arquivo $nome
})
$comparacao='INCOMPLETA'
if ($itens[2].estado -eq 'LIDO' -and $itens[3].estado -eq 'LIDO') {
    $comparacao=if ($itens[2].sha256 -eq $itens[3].sha256) {'IGUAIS'} else {'DIFERENTES'}
}
[ordered]@{
    posto=$Posto
    objetivo='AllDrive original com veículos nativos sem EA App'
    revisaoEstudada=$estudada
    resultadoEstudo='BLOQUEADA_REQUER_EA_APP'
    revisaoPublica=$publica
    consulta=Get-N1Estado $publica $estudada
    copiasTurbo=$comparacao
    arquivos=$itens
    buscaAllDrive='NAO_TESTADA'
    veiculosNativos='NAO_TESTADOS'
    autorizaAvanco=$false
} | ConvertTo-Json -Depth 4
