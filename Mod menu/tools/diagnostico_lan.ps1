param([switch]$Firewall)
# Somente leitura. Execute no PC anfitriao e no convidado.
$ErrorActionPreference = 'Stop'
$game = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$exe = Join-Path $game 'NFS14.exe'
foreach ($file in $exe,(Join-Path $game 'dxgi.dll')) {
    if (Test-Path -LiteralPath $file) {
        Write-Output ("{0} SHA256 {1}" -f (Split-Path $file -Leaf),(Get-FileHash -LiteralPath $file).Hash)
    }
}
$interfaces = [Net.NetworkInformation.NetworkInterface]::GetAllNetworkInterfaces()
foreach ($nic in $interfaces) {
    if ($nic.OperationalStatus -ne 'Up' -or $nic.NetworkInterfaceType -eq 'Loopback') { continue }
    foreach ($addr in $nic.GetIPProperties().UnicastAddresses) {
        if ($addr.Address.AddressFamily -eq 'InterNetwork') {
            Write-Output ("{0} IPv4 {1}" -f $nic.Name,$addr.Address)
        }
    }
}
$udp = [Net.NetworkInformation.IPGlobalProperties]::GetIPGlobalProperties().GetActiveUdpListeners()
foreach ($port in 39715,39716) {
    $busy = $udp | Where-Object { $_.Port -eq $port }
    if ($busy) { Write-Output "UDP $port em uso. Esperado se a sala ou a busca estiver ativa." }
    else { Write-Output "UDP $port sem ouvinte local." }
}
if (!$Firewall) {
    Write-Output 'Use -Firewall para consultar tambem as regras locais. Pode demorar.'
    return
}
try {
    $policy = New-Object -ComObject HNetCfg.FwPolicy2
    $profile = $policy.CurrentProfileTypes
    Write-Output "Perfis ativos (1 dominio, 2 privado, 4 publico, valores somados) $profile"
    $count = 0
    foreach ($rule in $policy.Rules) {
        if ($rule.Enabled -and $rule.Direction -eq 1 -and $rule.ApplicationName -eq $exe -and ($rule.Profiles -band $profile)) {
            $count++
            Write-Output ("Regra de entrada para o jogo, acao (0 bloqueio, 1 permissao) {0}" -f $rule.Action)
        }
    }
    if (!$count) { Write-Output 'Sem regra de entrada especifica encontrada para NFS14.exe.' }
} catch { Write-Output 'Consulta de perfil ou regras indisponivel neste Windows.' }
Write-Output 'A consulta local nao confirma conectividade entre PCs. Nao compartilhe o relatorio sem ocultar IPs.'
