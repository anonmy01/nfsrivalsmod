# LAN nativa sem EA App • estudo e plano de validação

**01/01/2027 · RivalsMod 16.40 · TurboRivals 1.1.2 · N0 concluída, N1 bloqueada**

Queremos que cada jogador veja e toque o veículo do outro no mundo original, em rede local, sem depender do EA App em nenhum PC. O TurboRivals estudado exige o aplicativo em segundo plano. Não encontrei suporte documentado para a mesma sessão sem ele nesta edição. A viabilidade permanece aberta, sem previsão de entrega.

[Ficha local](LAN_NATIVA.html) · [Plano do projeto](../../futuro.md) · [LAN clássica](LAN_1590.md)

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
- Referência fixada na revisão [e12fb73](https://github.com/Turbotoster7/TurboRivals/tree/e12fb73b11c1a27fa3a8c682db283608087f534a). Leitura de fontes e testes, sem executar os testes do Turbo ou iniciar serviços.
- Baixe a [ficha HTML](LAN_NATIVA.html) ou abra o arquivo local. Marque somente o que foi observado. Salve cada rodada em PDF antes de fechar. O formulário não acessa o cliente, o servidor ou os dados das contas.
- Teste com **node tests/test_lan_nativa.cjs** dentro de Mod menu. Verificados a lógica das etapas e os 16 campos no navegador. Sem conexão real entre jogadores, teste de física ou alteração de rede.
