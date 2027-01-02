# LAN nativa sem EA App • estudo e plano de validação

**01/01/2027 · RivalsMod 16.40 · TurboRivals 1.1.2 · N0 concluída, N1 bloqueada**

Queremos que cada jogador veja e toque o veículo do outro no mundo original, em rede local, sem depender do EA App em nenhum PC. O TurboRivals estudado exige o aplicativo em segundo plano. Não encontrei suporte documentado para a mesma sessão sem ele nesta edição. A viabilidade permanece aberta, sem previsão de entrega.

[Análise REA e testes N1.1](TURBO_N11.md) · [Ficha local](LAN_NATIVA.html) · [Plano do projeto](../../futuro.md) · [LAN clássica](LAN_1590.md)

## N1 · resultado de 01/01/2027

**Critério permanente do jogador** — multiplayer original AllDrive com veículos nativos, sem EA App, inclusive em segundo plano. A sala UDP do mod, uma projeção opaca, um servidor disponível ou o jogo aberto em modo solo não qualificam. N1 exige acesso à busca nativa nos dois computadores. N2 exige observar os veículos reais nos dois sentidos, com o overlay desligado.

| Verificação | Evidência | Estado |
|---|---|---|
| Serviço oficial | A [página da EA](https://www.ea.com/games/need-for-speed/need-for-speed-rivals) informa o encerramento dos servidores online. | Indisponível |
| Cliente compatível | A main pública do Turbo aponta para e12fb73. O guia exige o EA App. O caminho alternativo de inicialização pela Steam não tem conexão comprovada segundo o próprio autor. | Bloqueado |
| PC A | NFS14.exe 1.4.0.0 e DLL da 16.40 conferidos. Os TurboRivals locais de mesma versão têm 2.831.526 e 5.598.295 bytes. O Windows não identificou assinatura Authenticode em nenhum dos dois. Isso não determina a origem da diferença. | Inventário concluído, busca não testada |
| PC B | Nenhuma sessão nem relatório de outro PC nesta rodada. | Pendente |
| Entidades | Nenhuma partida ou troca de modelo observada nesta rodada. | N2 não iniciada |

### Repetir o diagnóstico

Em PowerShell 7, na pasta Mod menu da instalação, execute **./tools/Verificar-N1.ps1 -Posto A**. No segundo PC, use **-Posto B**. O posto é só um rótulo. A opção **-ConsultarGitHub** consulta apenas a referência pública da main pelo Git, sem transmitir dados do inventário. Sem essa opção, a execução é local. O script não abre o jogo ou o Turbo, não lê contas, saves ou logs e não modifica a rede.

Uma nova revisão pede reavaliação do suporte documentado. Sem consulta válida, o resultado público fica indeterminado. A revisão conhecida segue bloqueada. Nenhum resultado do inventário autoriza avançar automaticamente. O teste de abrir o cliente só faz sentido depois de comprovado suporte ao requisito. A ficha separa a evidência documental e os resultados de A e B.

[Verificador](../tools/Verificar-N1.ps1) · [Teste offline](../tests/test_n1.ps1). Testado com PowerShell 7.7.0. O Windows PowerShell local recusou o script sem assinatura. Nenhuma alteração de política.

## O que aprendemos

| Pergunta | Evidência | Consequência |
|---|---|---|
| O que existe hoje? | [Sala](../modules/grid.h) com seis vagas, [mensagens UDP](../modules/lan_race.cpp) e [projeção](../ui/grid_panel.h) por ghost::Draw. | Mesmo opaca, a projeção não participa da física. |
| O que o Turbo fornece? | [Protocolo, §12](https://github.com/Turbotoster7/TurboRivals/blob/e12fb73b11c1a27fa3a8c682db283608087f534a/docs/protocol.md#L693-L704) e [lobby](https://github.com/Turbotoster7/TurboRivals/blob/e12fb73b11c1a27fa3a8c682db283608087f534a/proto-lab/lobby.py#L581-L663). O servidor reúne os jogadores e o tráfego da partida circula diretamente entre os clientes. | Separar servidor de salas e anfitrião da partida. Um servidor respondendo não comprova que os carros se encontraram. |
| O que foi demonstrado? | Os autores relatam sessões de três a seis pessoas e migração. | Evidência externa. Colisão, dano, trânsito e perseguições precisam de observação independente nas duas telas. |
| Onde entra a EA? | [Requisitos](https://github.com/Turbotoster7/TurboRivals/blob/e12fb73b11c1a27fa3a8c682db283608087f534a/readme.md#L19-L28), [inicialização](https://github.com/Turbotoster7/TurboRivals/blob/e12fb73b11c1a27fa3a8c682db283608087f534a/launcher/commands.py#L1282-L1295) e [diagnóstico](https://github.com/Turbotoster7/TurboRivals/blob/e12fb73b11c1a27fa3a8c682db283608087f534a/readme.md#L488-L494). Há uma opção de iniciar pela Steam no código, mas o autor relata que ela falha ao conectar. | Abrir o jogo ou dirigir sozinho não comprova acesso à sessão. Ocultar o launcher também não atende à restrição. |
| E sem internet? | A [Steam](https://store.steampowered.com/app/1262600/) informa ativação e vínculo de conta. A [EA](https://help.ea.com/pt-br/articles/platforms/play-games-offline-ea-app/) descreve uso offline com o próprio aplicativo. | Ausência de internet, de app e de vínculo de conta são condições distintas. Uma partida na LAN não comprova as outras duas. |
| Podemos aproveitar o projeto? | A [licença MIT](https://github.com/Turbotoster7/TurboRivals/blob/e12fb73b11c1a27fa3a8c682db283608087f534a/LICENSE) cobre o código publicado e exige preservar os avisos ao redistribuir partes substanciais. | Ela não fornece o cliente nem ativos do jogo. Nenhum código de terceiros incorporado nesta etapa. |

## Comportamentos a testar

- **Vagas.** A [seleção de sala](https://github.com/Turbotoster7/TurboRivals/blob/e12fb73b11c1a27fa3a8c682db283608087f534a/proto-lab/lobby.py#L600-L641) considera lotação e salas evitadas. Os [testes de matchmaking](https://github.com/Turbotoster7/TurboRivals/blob/e12fb73b11c1a27fa3a8c682db283608087f534a/tests/test_matchmaking.py#L63-L165) tratam da última vaga e sala cheia. Confirmar que todos entraram na mesma instância.
- **Queda do convidado.** Os [testes de retomada](https://github.com/Turbotoster7/TurboRivals/blob/e12fb73b11c1a27fa3a8c682db283608087f534a/tests/test_resume_session.py#L54-L93) separam recuperar a sessão de entrar novamente. Verificar uma única vaga por participante antes e depois de voltar.
- **Saída do anfitrião.** A [migração](https://github.com/Turbotoster7/TurboRivals/blob/e12fb73b11c1a27fa3a8c682db283608087f534a/proto-lab/lobby.py#L723-L821) tem início e conclusão distintos. O [projeto relata](https://github.com/Turbotoster7/TurboRivals/blob/e12fb73b11c1a27fa3a8c682db283608087f534a/readme.md#L290-L300) que um participante sozinho após migração pode ficar separado de quem retorna. Medir com três PCs e servidor ativo. Registrar queda do servidor em ensaio separado.
- **Progresso.** O [guia de saves](https://github.com/Turbotoster7/TurboRivals/blob/e12fb73b11c1a27fa3a8c682db283608087f534a/readme.md#L383-L399) descreve a relação entre identidade e arquivo local. Antes de um teste autorizado, preservar cópias dos saves dos dois PCs com o jogo fechado. Interromper se o progresso parecer zerado. Não associar IDs inventados, sobrescrever saves ou publicar logs brutos.
- **Integração.** Manter inicialmente a coordenação fora da DLL. Só depois de provar presença e física, exibir o estado nativo no menu. Suprimir a projeção e o marcador duplicados apenas quando houver associação confiável ao carro nativo. Se a associação falhar, oferecer retorno explícito à LAN clássica. Evitar dois modos ativos na mesma partida.

## Etapas e critérios

Anotar versão, número de PCs, duração, papel de cada máquina e resultado por observador. Usar A, B, C em vez de identificadores pessoais. Inverter A e B na repetição. Dez minutos são uma meta proposta para os ensaios.

| Etapa | Experimento | Evidência mínima |
|---|---|---|
| N0 · Base | Conferir versões, documentação, projeção e entidade. | Concluída por análise estática. |
| N1 · Cliente | Verificar suporte autorizado documentado para esta edição sem EA App. Quando houver, testar os dois PCs sem o mod. | Ambos chegam à busca multiplayer sem o app. **Bloqueada na versão estudada.** |
| N2 · Presença | Carros diferentes, encontro e troca na garagem. | Dez minutos de movimento recíproco e modelos corretos sem projeção do mod. |
| N3 · Física | Contato lateral, frontal, reparo e nitro. | Ambos observam resposta coerente de trajetória, dano, reparo e efeitos. Registrar cada item. |
| N4 · Mundo | Seguir o mesmo trânsito, iniciar perseguição e terminar evento original. | Comparar reações, policiais, início e resultado. Registrar divergências mesmo se a colisão funcionar. |
| N5 · Rede | Retorno de convidado, migração com três e depois seis participantes. | Sem vagas duplicadas, sobreviventes permanecem juntos, seis presentes por dez minutos. |
| N6 · Mod | Comparar a mesma cena com e sem a 16.40. | Cada carro aparece uma vez, radar e HUD coerentes, progresso conservado e LAN clássica funcional após reinício. |
| N7 · Internet | Repetir N2 e N3 com internet indisponível desde a abertura e LAN ativa. | Distinguir uma sessão já aberta de uma nova partida. Documentar qualquer dependência de ativação prévia. |

Enquanto N1 estiver bloqueada, validar separadamente a LAN clássica com perda de conexão, vagas concorrentes e troca de anfitrião. Esses resultados não contam como N2–N7. Reavaliar quando houver mudança documentada no suporte do cliente ou nova versão do Turbo.

## Evidência local e limites

- NFS14.exe informa versão 1.4.0.0. As cópias em lan/Direto e lan/DiretoLocal informam 1.1.2 e têm hashes SHA-256 diferentes. A causa não foi determinada. Nenhuma foi executada. Conferir procedência antes de qualquer uso futuro.
- Referência fixada na revisão [e12fb73](https://github.com/Turbotoster7/TurboRivals/tree/e12fb73b11c1a27fa3a8c682db283608087f534a). Na N0 houve somente leitura. Na N1.1 foram executados testes offline selecionados, sem iniciar serviços.
- Baixe a [ficha HTML](LAN_NATIVA.html) ou abra o arquivo local. Marque somente o que foi observado. Salve cada rodada em PDF antes de fechar. O formulário não acessa o cliente, o servidor ou os dados das contas.
- Teste com **node tests/test_lan_nativa.cjs** dentro de Mod menu. Verificados a lógica das sete etapas e os 17 campos em teste automatizado. Sem conexão real entre jogadores, teste de física ou alteração de rede.
