$ErrorActionPreference='Stop'
$resultado=. (Join-Path $PSScriptRoot '../tools/Verificar-N1.ps1') -Posto B
$obj=$resultado | ConvertFrom-Json
if ($obj.posto -ne 'B' -or $obj.arquivos.Count -ne 4 -or $obj.autorizaAvanco -ne $false) {throw 'Inventário incorreto'}
if ($obj.buscaAllDrive -ne 'NAO_TESTADA' -or $obj.veiculosNativos -ne 'NAO_TESTADOS') {throw 'Evidência indevida'}
if ($obj.consulta -ne 'SEM_CONSULTA_CONFIRMADA') {throw 'Consulta não solicitada'}
if ((Get-N1Estado $estudada $estudada) -ne 'BLOQUEADA_REQUER_EA_APP') {throw 'Revisão conhecida'}
if ((Get-N1Estado ('a'*40) $estudada) -ne 'REVISAR_NOVA_REVISAO') {throw 'Revisão desconhecida'}
if ((Get-N1Estado 'invalida' $estudada) -ne 'SEM_CONSULTA_CONFIRMADA') {throw 'Consulta inválida'}
if ((Read-N1Arquivo 'teste_n1_arquivo_ausente.unknown').estado -ne 'AUSENTE') {throw 'Arquivo ausente'}
'OK N1: inventário, ausência, revisão conhecida, mudança e consulta inválida. Sem sessão simulada.'
