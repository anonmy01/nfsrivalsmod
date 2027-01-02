# N1.1 · O que o TurboRivals oferece à LAN

**02/01/2027 · Revisão e12fb73 · RivalsMod 16.40**

O objetivo continua sendo uma sessão original AllDrive com veículos nativos sem EA App. **N1 permanece bloqueada.** A pasta contém o projeto de um servidor e de um launcher, sem cliente independente do jogo. A coordenação de uma sala foi demonstrada em memória. Nenhum carro foi criado ou observado em pista.

## Resultado mais importante

Uma sala pode sobreviver à saída do anfitrião e ainda assim deixar de receber jogadores pela busca padrão. Na simulação com três participantes, o anfitrião saiu, os dois restantes continuaram juntos e o próximo convidado caiu numa segunda sala. Havia quatro vagas livres na primeira. O [código de seleção](https://github.com/Turbotoster7/TurboRivals/blob/e12fb73b11c1a27fa3a8c682db283608087f534a/proto-lab/lobby.py#L590-L623) considera o histórico de migração. Os autores descrevem uma limitação de tráfego do jogo em [Game](https://github.com/Turbotoster7/TurboRivals/blob/e12fb73b11c1a27fa3a8c682db283608087f534a/proto-lab/lobby.py#L99-L120). Não basta liberar a entrada na lista do servidor para comprovar visibilidade em pista.

**Decisão para a interface futura.** Mostrar separadamente serviço disponível, jogador online, membro da mesma sala, partida ativa e presença confirmada. Ao recuperar uma sessão, comparar a identificação da sala e o conjunto de participantes. Indicar sala diferente e oferecer reencontro coordenado em vez de declarar sucesso. A presença física requer confirmação em ambos os jogos sem projeções.

## Mapa de componentes

Os links apontam para a revisão comparada. As aplicações abaixo são propostas técnicas, sem alterações na DLL.

| Componente e evidência | Aplicação no RivalsMod | Como verificar |
|---|---|---|
| [core.js](https://github.com/Turbotoster7/TurboRivals/blob/e12fb73b11c1a27fa3a8c682db283608087f534a/launcher/web/js/core.js#L41-L97) classifica mensagens e compara as listas de jogadores por identificador. | Exibir entradas, saídas e motivo da queda sem expor dados pessoais. | Dois apelidos iguais, ordem invertida e participante que volta. Nenhuma saída falsa. |
| [checks e blockers](https://github.com/Turbotoster7/TurboRivals/blob/e12fb73b11c1a27fa3a8c682db283608087f534a/launcher/web/js/core.js#L118-L170) e [app.js](https://github.com/Turbotoster7/TurboRivals/blob/e12fb73b11c1a27fa3a8c682db283608087f534a/launcher/web/js/app.js#L335-L390) distinguem verificação em curso e impedimento. | Painel com estados pendente, disponível, indisponível e causa. A LAN clássica deve continuar independente. | Uma verificação incompleta não libera o indicador de sessão nativa. |
| [app.js](https://github.com/Turbotoster7/TurboRivals/blob/e12fb73b11c1a27fa3a8c682db283608087f534a/launcher/web/js/app.js#L1544-L1559), [Api](https://github.com/Turbotoster7/TurboRivals/blob/e12fb73b11c1a27fa3a8c682db283608087f534a/launcher/app.py#L317-L335) e [commands](https://github.com/Turbotoster7/TurboRivals/blob/e12fb73b11c1a27fa3a8c682db283608087f534a/launcher/commands.py#L1632-L1655) atualizam o elenco. | Associar cada resposta ao servidor escolhido e expirar dados antigos. | Trocar de sala durante a consulta. Uma resposta atrasada não altera a sala nova. |
| [Adaptadores](https://github.com/Turbotoster7/TurboRivals/blob/e12fb73b11c1a27fa3a8c682db283608087f534a/launcher/commands.py#L724-L812), [portas](https://github.com/Turbotoster7/TurboRivals/blob/e12fb73b11c1a27fa3a8c682db283608087f534a/launcher/commands.py#L660-L695), [teste do servidor](https://github.com/Turbotoster7/TurboRivals/blob/e12fb73b11c1a27fa3a8c682db283608087f534a/launcher/commands.py#L1468-L1495) e [histórico](https://github.com/Turbotoster7/TurboRivals/blob/e12fb73b11c1a27fa3a8c682db283608087f534a/launcher/commands.py#L1730-L1740). | Complementar o diagnóstico de IP e portas que já existe no [menu](../ui/grid_panel.h). Separar serviço alcançável de entrada na partida. | Wi-Fi e cabo simultâneos, IP antigo, serviço desligado e porta ocupada. Usar apenas hosts próprios selecionados. |
| [Coordenação da busca](https://github.com/Turbotoster7/TurboRivals/blob/e12fb73b11c1a27fa3a8c682db283608087f534a/proto-lab/tls_terminator.py#L1919-L1952). Uma solicitação pode chegar antes de a saída da garagem anterior terminar. | Tratar a troca de estado como pendente e descartar resultados de buscas canceladas. | Entrar e sair da garagem, voltar à mesma instância, sem abrir uma sala extra. |
| [Seleção e ingresso](https://github.com/Turbotoster7/TurboRivals/blob/e12fb73b11c1a27fa3a8c682db283608087f534a/proto-lab/lobby.py#L600-L651). A decisão sobre a última vaga é protegida no servidor. | Manter uma única decisão de admissão. Na [LAN clássica](../modules/grid.h) existem regras diferentes para duelo, corrida e sala trancada. | Dois pedidos pela sexta vaga. Só um ocupa a vaga. O outro recebe aviso claro. |
| [Retomada](https://github.com/Turbotoster7/TurboRivals/blob/e12fb73b11c1a27fa3a8c682db283608087f534a/tests/test_resume_session.py#L54-L95) e [testes de busca](https://github.com/Turbotoster7/TurboRivals/blob/e12fb73b11c1a27fa3a8c682db283608087f534a/tests/test_matchmaking.py#L120-L180). | Diferenciar retorno após perda, saída voluntária e entrada em nova sala. Preservar a confirmação de troca da 16.40. | Queda curta, reinício e retorno sem vagas duplicadas. |
| [Migração](https://github.com/Turbotoster7/TurboRivals/blob/e12fb73b11c1a27fa3a8c682db283608087f534a/proto-lab/lobby.py#L723-L821). O participante restante de menor índice assume. A transição começa antes da remoção do antigo anfitrião e tem conclusão única. | Testar eleição consistente e impedir entradas durante a troca. Hoje [TakeOver](../modules/lan_race.cpp#L48-L65) cria uma sala substituta manualmente. | Três ou mais PCs, anfitrião sai, servidor continua. Repetir encerramento da migração sem duplicar eventos. Testar queda do servidor à parte. |
| [Blaze](https://github.com/Turbotoster7/TurboRivals/blob/e12fb73b11c1a27fa3a8c682db283608087f534a/proto-lab/blaze.py) e [GameManager](https://github.com/Turbotoster7/TurboRivals/blob/e12fb73b11c1a27fa3a8c682db283608087f534a/docs/protocol.md#L693-L704) coordenam a partida. A comunicação de jogo é direta. | Manter o serviço separado da camada de desenho. O formato de mensagens do lobby sozinho não fornece um veículo físico. | Ver o modelo correto, trocar de carro e testar contato com o overlay desligado. |
| [Relatórios](https://github.com/Turbotoster7/TurboRivals/blob/e12fb73b11c1a27fa3a8c682db283608087f534a/proto-lab/player_store.py#L54-L100) descrevem resultados. O dado de veículo usado em um resultado é histórico. | Não usar esse campo para afirmar que um carro existe agora. Não importar carreira ou progressão paralela. | Trocar de carro após a prova e comparar o modelo realmente visto. |
| [Diagnóstico](https://github.com/Turbotoster7/TurboRivals/blob/e12fb73b11c1a27fa3a8c682db283608087f534a/launcher/commands.py#L1740-L1768) e [resumo visual](https://github.com/Turbotoster7/TurboRivals/blob/e12fb73b11c1a27fa3a8c682db283608087f534a/launcher/web/js/core.js#L179-L221). | Registrar contagens, tempos e estágio da falha. Não publicar logs brutos, nomes, endereços ou identificadores de conta. | Conferir o relatório antes de exportar. |

## O que a pasta permite concluir

- A [documentação](https://github.com/Turbotoster7/TurboRivals/blob/e12fb73b11c1a27fa3a8c682db283608087f534a/readme.md#L19-L28) exige o EA App em segundo plano. A [função de inicialização](https://github.com/Turbotoster7/TurboRivals/blob/e12fb73b11c1a27fa3a8c682db283608087f534a/launcher/commands.py#L1282-L1296) distingue abrir o cliente de conseguir uma conexão. A [orientação de suporte](https://github.com/Turbotoster7/TurboRivals/blob/e12fb73b11c1a27fa3a8c682db283608087f534a/readme.md#L488-L494) também registra essa dependência. Não encontrei um caminho documentado e demonstrado nesta revisão para iniciar o multiplayer original sem o aplicativo.
- O tráfego de partida e a física são responsabilidade dos clientes. Não há evidência nos testes de que o servidor simule colisão, dano, nitro, trânsito, polícia ou eventos originais. Cada item ainda requer observação própria.
- O launcher usa pywebview. A REA observou a parte estática da interface. A chamada dinâmica em [app.js](https://github.com/Turbotoster7/TurboRivals/blob/e12fb73b11c1a27fa3a8c682db283608087f534a/launcher/web/js/app.js#L76-L90) foi conferida manualmente contra [Api](https://github.com/Turbotoster7/TurboRivals/blob/e12fb73b11c1a27fa3a8c682db283608087f534a/launcher/app.py#L124-L154) e commands.py. A ausência de canais Electron na análise não significa ausência de comunicação com Python.
- Instalação, certificados, redirecionamentos, dados de contas e scripts experimentais de instrumentação ficaram fora da integração. A verificação de fontes não valida a origem dos dois executáveis de mesmo número de versão encontrados anteriormente. Não foram executados. A [licença MIT](https://github.com/Turbotoster7/TurboRivals/blob/e12fb73b11c1a27fa3a8c682db283608087f534a/LICENSE) deve ser observada em qualquer redistribuição de código. O estudo e a suíte extra não redistribuem o projeto.

## Evidências e reprodução

Inventário de TurboRivals-main comparado por objeto Git com a revisão indicada, aceitando também a normalização de quebras de linha. Todos os 89 arquivos corresponderam. Foram identificados 47 arquivos Python. A análise estática da REA 6.4.0 em launcher/web processou index.html, app.js e core.js, com 14.656 nós sintáticos e zero erros de análise. O grafo semântico registrou 9.350 nós e 10.199 relações, com cobertura parcial de chamadas dinâmicas. O relatório bruto ficou local, fora do Git.

| Suíte | Resultado | Alcance |
|---|---:|---|
| [JS](https://github.com/Turbotoster7/TurboRivals/blob/e12fb73b11c1a27fa3a8c682db283608087f534a/tests/js/core.test.mjs) | 9/9 selecionados | Diagnóstico, elenco e interface. Excluído o teste cruzado que inicia Python. |
| [Busca](https://github.com/Turbotoster7/TurboRivals/blob/e12fb73b11c1a27fa3a8c682db283608087f534a/tests/test_matchmaking.py) | 13/13 | Última vaga concorrente, retorno, lotação e migração. |
| [Retomada](https://github.com/Turbotoster7/TurboRivals/blob/e12fb73b11c1a27fa3a8c682db283608087f534a/tests/test_resume_session.py) | 5/5 | Retomada simulada após queda. A primeira execução falhou por permissão do diretório temporário. Repetição concluída. |
| [Estudo próprio](../tests/estudo_turbo_lan.py) | 4/4 | Seis vagas únicas, sétimo em sala distinta, eleição com cinco restantes e conclusão repetida, isolamento durante e depois da migração. |

Para repetir em uma cópia local confiável, use Python 3.11 ou posterior e Node 26. Os três primeiros comandos são executados na pasta TurboRivals-main. O último parte de Mod menu, com as duas pastas lado a lado. O teste próprio verifica a revisão de quatro arquivos por SHA-256 antes de importar a suíte local. Nenhum teste exige uma partida real.

~~~powershell
node --permission --allow-fs-read=. --test --test-isolation=none --test-name-pattern="^(log lines|insights|roster|readiness|blockers|command preview|uptime|the bug report)" tests/js/core.test.mjs
python -B tests/test_matchmaking.py
python -B tests/test_resume_session.py
~~~

~~~powershell
python -I -B tests/estudo_turbo_lan.py ../TurboRivals-main
~~~

**Próxima decisão.** Para N1, o requisito continua sendo suporte autorizado à busca AllDrive sem EA App em ambos os PCs. Para a LAN atual, priorizar confirmação de sala comum, retorno da garagem e transição de anfitrião. Esses ensaios podem avançar independentemente e não substituem a [validação de veículos nativos](LAN_NATIVA.md).
