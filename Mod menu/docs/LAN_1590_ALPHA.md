# LAN 15.90 alfa · Teste em rede privada

Esta é a LAN própria do RivalsMod. O mod não abre o EA App nem troca a autenticação do jogo. O jogo precisa iniciar normalmente por conta própria. O carro mostrado é uma projeção 3D genérica. Ele pode aparecer através do cenário e não tem colisão ou dano.

## Menu lateral

Pressione Insert. A primeira seção é LAN. Role a sala para encontrar a saída, as provas e as opções de rede. Início dá acesso a Arcade e Dinheiro. Telemetria reúne veículo, desempenho e dados avançados. Radar, Mapa e Ajustes têm abas próprias. Em Ajustes, ative a janela móvel para reposicionar o painel durante a sessão.

## Teste em dois PCs

1. Com o jogo fechado, guarde a DLL e o catálogo anteriores. Extraia RivalsMod-15.90-alpha.zip na raiz de cada jogo, mantendo a pasta Mod menu. Não misture com 15.30 na mesma sala. A DLL fica junto de NFS14.exe.
2. Abra o painel LAN nos dois PCs. Em **Perfis, histórico e diagnóstico**, escolha apelidos diferentes. Há três apelidos por PC e uma carreira comum. Deixe a pintura opaca e a suavização ligadas para o primeiro teste.
3. No primeiro PC, escolha **Criar sala**. No segundo, **Procurar partida** e **Entrar na partida**. Se a busca falhar, use **Entrar por IP** com o IPv4 mostrado pelo anfitrião. Use apenas rede privada de confiança. O protocolo não autentica jogadores.
4. Encontrem-se a céu aberto, separados por 10 a 30 metros. Confiram o nome do modelo, direção, frenagem e mudanças de posição. A projeção depende da câmera e da orientação. Se só aparecer o radar, confira **Câmera e posição**. A estimativa manual e a orientação por deslocamento usam o sinal ~. A orientação estimada pode inverter ao dar ré.
5. Em **Administrar sala**, ajuste vagas ou bloqueie novas entradas. Teste uma corrida e consulte **Estatísticas compartilhadas**. O mural usa os picos reportados pelos pilotos presentes. Não há verificação independente desses valores.
6. Teste uma queda breve sem fechar a sala. Na prova há até 15 s de pausa acumulada. Se o anfitrião saiu de vez, após cerca de 5 s um único convidado pode escolher **Assumir como anfitrião**. Os demais entram de novo. É uma nova sala com o modo, percurso, limite de vagas e estatísticas do sucessor. A prova em andamento é cancelada. A liga local do novo anfitrião passa a valer.
7. Para relatar uma falha, anote a operação, o número de erro, o estado da câmera, ping e perda de cada lado. Compare FPS na mesma estrada com a projeção ligada e desligada. O script tools/diagnostico_lan.ps1 consulta adaptadores e portas. A opção -Firewall solicita leitura das regras do Windows e pode demorar. Não altera configurações.
8. Para voltar à 15.30, feche o jogo e restaure os dois arquivos anteriores. Os dados adicionais ficam em %LOCALAPPDATA%\RivalsMod\interface.dat.lan1590. A carreira existente continua recebendo resultados e XP normalmente.

## Desenvolvimento

- 15.40 inclui diagnóstico no painel, erros UDP, FPS e distinção entre leitura do backup e falha ao restaurar o arquivo.
- 15.50 inclui seleção de apelido, três endereços recentes, histórico de oito resultados, até oito anúncios, controle de vagas e bloqueio de novas entradas.
- 15.60 inclui retomada automática da conexão existente e troca manual de anfitrião com reinício da sala.
- 15.70 inclui vitórias, provas e mural de velocidade da sala. O protocolo mudou os identificadores de entrada, anúncio e estado. Mensagens de estradas continuam vinculadas à sessão ativa.
- 15.80 investigou [TurboRivals](https://github.com/Turbotoster7/TurboRivals), [sessões](https://github.com/Turbotoster7/TurboRivals/blob/main/proto-lab/lobby.py) e [protocolo](https://github.com/Turbotoster7/TurboRivals/blob/main/docs/protocol.md). O servidor coordena a sessão. O jogo faz a comunicação direta e controla as entidades. O fluxo documentado exige o EA App. A licença MIT do servidor não fornece um cliente independente. Nenhum código desse projeto foi incorporado.
- A meta original da 15.90, AllDrive nativo sem EA App, continua bloqueada. Esta alfa testa a alternativa visual com pintura por equipe, luzes de teto da polícia, modelo no rótulo e interpolação limitada a 65 ms. A posição usada pela prova continua sendo a recebida. Saltos de posição e troca de piloto descartam a interpolação.

## Evidência em 30/12/2026

Release x64 compilada por COMPILAR_LAN.cmd. Passaram os executáveis de velocidade, sessão de veículo e LAN, incluindo seis participantes simulados em UDP local, rota, reconexão, sucessão manual, reentrada, pacotes inválidos e estatísticas. Os testes de HUD e entrada passaram em pasta isolada, incluindo recuperação do perfil, geometria, mouse e F1. Não houve teste no jogo, em dois PCs, sob carga prolongada ou com colisões físicas.
