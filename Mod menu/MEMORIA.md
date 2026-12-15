# Memória do projeto Rivals

Atualização em 15 de dezembro de 2026. Projeto local no Windows, em `C:\Program Files (x86)\Steam\steamapps\common\Need for Speed(TM) Rivals`. Os caminhos abaixo partem dessa raiz, salvo indicação em contrário. Este resumo permite retomar o trabalho sem depender da conversa anterior.

## Próxima retomada

**15/12/2026 — Etapa 2 de 4, Mapa inteligente 15.10.** Pacote pronto em `Mod menu/build/RivalsMod-LAN-15.10.zip`. A DLL e o catálogo instalados neste PC continuam na 15.00, sem substituição ou backup novo. O catálogo 15.10 está no clone de publicação e no ZIP. Para testar, instalar nos dois PCs com o jogo fechado, guardando a versão anterior. Seguir [guia](GUIA_14.md). Na próxima solicitação de continuidade, a etapa 3 é **Telemetria avançada**. O [progresso](PROGRESSO.md) mantém as validações pendentes.

**Implementação.** `core/road_map.h`, `ui/map_panel.h`, `ui/arcade_panel.h`, `modules/lan_race.cpp` e integração com radar, sala e cursor. O mapa usa `%LOCALAPPDATA%\RivalsMod\interface.dat.mapa` e `.bak`, até 150 mil trechos e 128 favoritos. Salva a cada cinco segundos quando há alterações. A LAN compartilha também o histórico de estradas por padrão, com opção de desligar na sala. Os locais ficam privados. `M` abre o mapa com zoom, arraste, orientação, destinos e percurso do Arcade de até nove pontos. O trajeto estimado depende das vias percorridas. Esconderijos, oficinas e encontros exigem cadastro manual, com aviso de proximidade. Não há fonte validada de posições oficiais.

**Testes locais.** Release x64 `b2v15.10-lan`, velocidade, sessão, LAN em loopback com união de 128 trechos e favoritos privados, ponte e cruzamento sintéticos, dados inválidos, proximidade, rota com paradas, backup após corrupção, clique, roda, arraste, F1, foco e WARP aprovados. Prévia simulada `build/ESP_TESTS/mapa-15-10.png`. Conferidos os 20 nomes e ordinais e os hashes SHA-256 do ZIP por entrada. DLL `FC2308B27950C10F1E4A3BF1B46D3F8CEC681AC3A283AC93E5B06ECC0B6E93F5`, catálogo `50BE6E82584BA3EFF2118709D009EE90B3728D959C16D0263F0A7C09A00C5BD5`, ZIP `4D8F36B9408ECB582C028007AFAF353B05A3400D051CBAAB86510F711F9709B4`.

**Pista e log.** Sem novo log do jogo ou relato de uso da 15.10. Conferir a troca entre PCs, persistência após reiniciar, uso do mouse, possível conflito de `M` com o mapa original, custo de mapas grandes e cruzamentos em desnível. A grade 8 × 3 × 8 m pode unir vias vizinhas e o clique não distingue níveis sobrepostos.

## Histórico da 15.00

**15/12/2026 — Etapa 1 de 4, LAN 4.0, versão 15.00.** Implementação instalada no PC de origem. Ao receber “continuar” sem outro escopo, seguir para a **etapa 2, Mapa inteligente**. O pedido é fazer uma etapa por vez, registrar os testes, atualizar o GitHub privado ao concluir cada entrega e deixar a próxima indicada. O [progresso](PROGRESSO.md) lista as etapas 2 a 4. Para retomar em outro PC, use o README da `main` de `anonmy01/nfsrivalsmod` em um clone separado do jogo. Confira a revisão remota e a instalação local.

**LAN 4.0.** A câmera e o carro selecionado usam a mesma leitura recente. O fantasma usa o XYZ recebido sem deslocamento em direção ao piloto local. Posições com 250 ms ou mais são ocultadas. A projeção exige câmera válida ou estimativa manual marcada com `~`. A sala transmite inclinação, fase das rodas e estados estimados de drift, salto e frenagem. O modelo recebeu faróis, lanternas, rodas e fumaça. É uma projeção sem colisão. A 15.00 mudou o protocolo, inclusive na descoberta. Atualizar os dois PCs.

**Rede e placar.** A reconexão preserva piloto, equipe, checkpoints e pontos dentro da mesma prova, mantendo o jogo, sala, identidade, IP e porta do convidado. A pausa do relógio é limitada a 15 s acumulados, inclusive na contagem. Parar os carros durante a pausa. O anfitrião salva a classificação por apelido, cada PC registra confrontos diretos de resultados recebidos. A liga usa `interface.dat.liga` no diretório local do mod, com recuperação por `.bak`, até 32 apelidos e opção de nova temporada que preserva rivalidades. Não há migração de anfitrião ou retomada de prova após reiniciar o jogo.

**Evidência local.** Build Release x64 `b2v15.00-lan`, testes de velocidade, sessão, LAN UDP local com seis vagas, perda e retorno na contagem e em prova, limite de pausa, pontuação única e transmissão dos efeitos aprovados. Simulações WARP de projeção a 90/69/22 m, câmera invertida e inválida, HUD, persistência da liga, troca de vagas, apelidos repetidos, nova temporada e rivalidades aprovadas. Passaram os testes de mouse, F1 e nove testes Python de câmera. Conferidas as 20 exportações da DLL e os hashes do ZIP. A imagem `build/ESP_TESTS/fantasma-15-00.png` é simulada.

**Instalação no PC de origem.** SHA-256 da DLL `1B4BC358357D80CF120A13235C0D0192C51F0B2DD682B1C487815345AC5C2E89`, catálogo `D08470CB6AC7A46DE622D467C46F34D4C515CEBF8C7A3CA4EB22A7AC2574785D`. Cópias locais da 14.60 em `Mod menu/backups/dxgi_antes_lan_14_60_8EEADD2B.dll` e `Mod menu/backups/catalog_antes_lan_14_60_08BB7143.ini`. Pacote para o outro PC em `Mod menu/build/RivalsMod-LAN-15.00.zip`, equivalente ao `RivalsMod.zip` da entrega.

**Pendente em pista.** Não há log de partida ou relato do jogador com a 15.00. Seguir o [guia](GUIA_14.md) nos dois PCs para conferir alinhamento do carro estacionado junto à placa, giro da câmera, manobras, reconexão e reabertura da temporada. Os prints de versões anteriores motivaram o teste e não confirmam o resultado da 15.00.

## Histórico até a 14.60

**15/12/2026 — Desenvolvimento em dois PCs.** O projeto de desenvolvimento da 14.60 fica na `main` privada de `anonmy01/nfsrivalsmod`. Clone a raiz em uma pasta curta separada do jogo. Consulte o README, [progresso](PROGRESSO.md) e [guia de pista](GUIA_14.md). Execute `Mod menu/COMPILAR_LAN.cmd` para configurar e testar. Os caminhos de instalação, backups e capturas no histórico pertencem ao PC de origem. Confirme os arquivos locais antes de instalar. A próxima validação é testar a projeção do fantasma em dois PCs na 14.60. O verificador interno usa acesso anônimo e pode falhar com a `main` privada.

**Verificação de desenvolvimento.** Uma cópia limpa exportada do índice Git fora do jogo compilou Release x64 com o Visual Studio 18 detectado por `tools/ambiente_cpp.cmd`. Passaram os testes de velocidade, sessão, LAN em loopback, mouse, F1, renderização WARP e nove testes Python de câmera. Conferidas 20 exportações e o empacotamento com SHA-256. `RivalsMod.zip` inclui só a DLL publicada e o catálogo. A DLL recompilada ficou na cópia de teste. Instalação e backups anteriores preservados. Sem novo log do jogo ou retorno de pista nesta etapa.

**15/12/2026 — LAN 14.60 instalada no PC de origem e publicada.** Com o jogo fechado, atualizei a DLL e o catálogo. Os hashes dos arquivos instalados conferem com os do pacote e as 20 exportações preservam nomes e ordinais da 14.50. Falta atualizar o PC do pai com `Mod menu/build/RivalsMod-LAN-14.60.zip` na raiz do jogo fechado e testar a LAN em pista. `b2v14.60-lan` x64 em `Mod menu/build/B2V13_LAN/dxgi.dll`. Somente DLL e catálogo publicados na `main` verificada em `a5897a5a7bff190f3d27c8dc36225cdfc91c11d9`. Hash SHA256 do ZIP verificado por entrada, `dxgi.dll` com `8EEADD2B4180089C9B90DEE3F4B3CA4643C49B2E2AF387CB21A3EAA27FF3FBF4` e `Mod menu/offsets/telemetry_catalog.ini` com `08BB7143D53160A2BB3863EBCB6E14F101C39FFE197632AC89C9EDB532E6538A`. O catálogo só mudou de versão. Backups conferidos de 14.50 em `Mod menu/backups/dxgi_antes_lan_14_50_D159A984.dll` e `Mod menu/backups/catalog_antes_lan_14_50_86677697.ini`. O verificador do executável de teste retornou 14060 local e remoto. Usar [GUIA_14.md](GUIA_14.md) e [PROGRESSO.md](PROGRESSO.md).

**Relato e log da versão anterior.** Prints do usuário mostram o duelo conectado a Eduardo parado em 90, 69 e 22 m, com `~` e deslocamento na pista. O log de 01h31 de 15/12 registrava a cadeia de câmera indisponível na primeira amostra. Não há ainda relato em pista da 14.60.

**Mudança.** `Insert → Sala LAN` unifica criação, descoberta e entrada direta pelo IPv4 do anfitrião. UDP 39715 e 39716, protocolo incompatível com a 14.50. Duelo de dois, provas de até seis, histórico para tempos de dois pilotos, diagnóstico de conexão e XYZ. `modules/grid.h`, `modules/lan_race.cpp`, `ui/grid_panel.h`, `ui/panels_esp_live.cpp`. O mapa, o radar e o modelo usam a amostra remota sem extrapolação, expirada aos 250 ms de idade estimada. `modules/esp_service.cpp`, `core/esp_math.h` e `ui/lan_ghost.h` priorizam matriz válida e depois pose e FOV de vista única. A estimativa pelo carro fica desligada por padrão. Sem câmera válida, só radar e mapa. Modelo visual genérico sem física ou oclusão. Prévia simulada `Mod menu/build/ESP_TESTS/fantasma-14-60.png`.

**Testes.** Passaram `test_lan_race`, `test_speed_kmh`, `test_vehicle_session`, `render_hud.bat`, `check_panel_input.bat`, 20 nomes e ordinais. Entrada UDP local por IP sem broadcast, busca, seis pilotos, perda de sinal e volta, idade, ping, percurso invertido, duas vitórias, F1 oculto e mouse. O teste gráfico sintético manteve o ponto recebido em Z=90 e o ocultou com a câmera virada. Em `docs/logs/research_20261211_221318.json`, 40 poses antigas tinham base ortonormal e FOV plausível, 7 passaram a distância de 25 m, com leituras não simultâneas. Falta conferir no jogo se a vista e a escala correspondem à tela. Repetir os prints com Eduardo parado, ultrapassar e olhar para trás, anotar o campo Câmera e conferir o log da nova versão.

**15/12/2026 — Traduções no README.** Publicado o link “Traduções para o jogo” para `Loc.rar` no MediaFire, fornecido pelo usuário, abaixo dos botões de download. Conferidos o texto e o endereço no README e o commit `6583a5293d85c417191a17a753f66a6532487ecd` na `main` remota. Apenas o README mudou no GitHub. O usuário relatou que a tentativa com o `.reg` não funcionou e que iria restaurar os arquivos em inglês. Ainda falta confirmar a abertura e o idioma no segundo PC.

**15/12/2026 — Arquivo de idioma publicado.** A pedido do usuário, `Rivals-PT-BR.reg` foi adicionado à raiz de `anonmy01/nfsrivalsmod`. A `main` remota confirmou o commit `004e95ef2cbb78c52dd539ea1fddd8de782506cb`. Conferido o conteúdo binário com o original local, SHA256 `A2F81B75D6F05A60E7B6917963B31208AC3D8B6D77BCE6D310B1CD35C719078D`. Só o `.reg` foi enviado. Teste no segundo PC ainda pendente.

**15/12/2026 — Idioma do segundo PC.** Criado `Rivals-PT-BR.reg` na raiz. Conferido com `installScript.vdf` e os dois valores `locale` do Rivals em `EA Games` no PC local, ambos `pt_BR`. Arquivo opcional, sem importação ou alteração do Registro local. O jogador relatou falha no outro PC após apagar os arquivos `en`. Restaurar `en.sb` e `en.toc` da pasta correspondente, preservando `br.sb` e `br.toc`. `Data/Win32/Loc` e `Update/Patch/Data/Win32/Loc` têm conteúdos distintos. Falta testar abertura e idioma no outro PC. DLL e catálogo inalterados.

**15/12/2026 — 14.50 instalada e publicada.** `b2v14.50-physics` Release x64, jogo fechado. `dxgi.dll`, `Mod menu/build/B2V13_LAN/dxgi.dll` e `Mod menu/publicacao-github/dxgi.dll` com SHA256 `D159A98487F21C1253B86903E9A9C326DB38E113E6EF4E185F36E51C3DFBB4F8`. Catálogo em `Mod menu/offsets/telemetry_catalog.ini` e na publicação `86677697E151C59D45356F8E6DF44B82708C1337C8017B8E3AAA64F7F0D7416B`, só mudou a versão. Backups da 14.00 verificados em `Mod menu/backups/dxgi_antes_fisica_14_00_AC795545.dll` e `Mod menu/backups/catalog_antes_fisica_14_00_152C56F2.ini`. Só DLL e catálogo enviados. `main` local limpa e igual à remota `6f16f4ac0961deb4a6f2e3a1539a6efed23d2cf0`. Verificador local e remoto em 14050.

**Retomada** — Conferir [PROGRESSO.md](PROGRESSO.md) e [guia de pista](GUIA_14.md). Em `Insert → Arcade → Telemetria`, ativar o HUD opcional. `modules/esp_service.cpp` preserva XYZ já lido. `core/driving.h` calcula ângulo no plano XZ, aceleração, desaceleração, g lateral e estima ré, salto e queda. `core/arcade.h` usa o ângulo no drift. `core/career.h` e `ui/panels_esp_live.cpp` projetam curvas por 1,5 s e calculam risco em 3D por 2 s. Sem novos offsets ou mudanças no protocolo LAN.

**Testes locais e simulações** — Passaram `test_speed_kmh`, `test_vehicle_session`, `test_lan_race`, `check_panel_input.bat` e `render_hud.bat`. Cenários sintéticos de deriva, ré, salto, queda, aceleração, frenagem, força lateral, mudança de veículo, perda de amostra, nitro e curvas. UDP em loopback, entrada e renderização ImGui/WARP. `dumpbin` confirmou os 20 nomes e ordinais.

**Captura anterior** — Reanálise de `Mod menu/docs/logs/intensiva_20261214_02.jsonl`, 125 amostras de um carro. Magnitude XYZ coerente com os km/h armazenados. Em 101 amostras acima de 60 km/h, desvio mediano absoluto de 0,78° entre frente e movimento. 992–7.550 RPM, códigos de marcha 2–7, nitro de 0 a 100%. Nos 15 registros com estado interno 1 houve redução de reserva desde a amostra anterior. Intervalo mediano de 1,29 s, insuficiente para aferir eventos breves.

**Pendente em pista** — Ainda sem log ou relato da 14.50. Conferir em dois carros os eixos, derrapagem, salto versus ladeira, ré, marcha, RPM, consumo e recarga. Ré é sentido de deslocamento, neutro permanece desconhecido. Voo é estimado pela aceleração vertical e frenagem pela redução de velocidade horizontal. Falta comparar com o painel e testar LAN em dois PCs reais.

### Histórico da 14.00

**14/12/2026 — Progresso do projeto.** Ao retomar, consulte [PROGRESSO.md](PROGRESSO.md) para ver as tarefas concluídas, os dados a validar, os 20 modos Arcade propostos e os testes em pista. A primeira melhoria sugerida para a 14.50 é aproveitar o vetor XYZ da velocidade. A primeira prova sugerida em dois PCs é Caçada na 14.00. As versões 14.50 e 15.00 são propostas. Esta atualização foi documental, com o hash da DLL instalada conferido. Sem nova compilação, instalação, backup ou publicação.

**14/12/2026 — 14.00 instalada e publicada.** `b2v14.00-club` compilada em Release x64. `dxgi.dll`, `Mod menu/build/B2V13_LAN/dxgi.dll` e `Mod menu/publicacao-github/dxgi.dll` com SHA256 `AC79554528F22DEAEA92947E98F1A6B7A1DB5C0A4A96EB84D85BC6DFDCDE9B92`. `Mod menu/offsets/telemetry_catalog.ini` local e cópia de publicação `152C56F284097C95A180B7D29C23AAD10C86EB71DD5636971AFE6B6D328743F4`. Só o comentário da versão mudou. Instalação com o jogo fechado. Backups conferidos `Mod menu/backups/dxgi_antes_clube_13_28_96ACD23B.dll` e `Mod menu/backups/catalog_antes_clube_13_28_C2FD787A.ini`. Na publicação, `main` limpa e igual à remota `94f1a1b3ce8850d38b1a83df752ec59e7ab679a9`. Apenas DLL e catálogo enviados. `hud_preview.exe --check-update` retornou 14000 local e remoto.

**Como retomar.** Ver `Mod menu/GUIA_14.md`. Em `Insert → Arcade` há Carreira, Provas, Desafios, Fantasma, Telemetria e Histórico. `M` abre o mapa. `Insert → Sala LAN` usa anúncio UDP 39716 e anfitrião 39715, com seis vagas incluindo anfitrião, nome, modelo, velocidade, equipes, classificação por pontos da sala e XP local, largada e provas Corrida, Caçada e Rei da estrada. Duelo por IP separado. O anfitrião compartilha a rota automaticamente. Cada jogador salva quatro percursos e oito voltas, com troca de gravações por cópia de arquivo. `core/career.h`, `core/arcade.h`, `modules/grid.h`, `modules/lan_race.cpp`, `ui/grid_panel.h`, `ui/arcade_panel.h`, `ui/panels_esp_live.cpp`, `ui/hud_settings.h`. Preferências e estatísticas têm cópia anterior `.bak`. A carreira é local por usuário do Windows. Os três perfis de interface independem da carreira. Classificação do campeonato dura enquanto a sala estiver aberta. Dados da sessão podem perder até 15 s ao encerrar. O ranking da sala só inclui pilotos presentes. O mapa plota trajetos, sem geometria nativa das vias. Fantasmas visuais sem colisões. Indicador de risco estima deslocamento retilíneo com base na frente e velocidade.

**Testes automatizados em 14/12.** `test_lan_race` passou em anúncio e entrada por loopback com modelo e velocidade, seis pilotos UDP locais, contagem, largada antecipada, campeonato, caçada, liderança, rota inválida, parciais e trecho perdido, carreira, quatro provas, mudança de dia, colisão e ponte, filtros de telemetria sintética, duelo anterior e reconexão. `test_vehicle_session` retornou 0. `render_hud.bat` passou em ImGui/WARP, gravação, troca, recuperação de carreira corrompida, migração do formato experimental v1 para v2 preservando XP, editor e radar. `check_panel_input.bat` passou em mouse, F1, LAN oculta e foco. `dumpbin` conferiu 20 nomes e ordinais. Prévia simulada `Mod menu/build/ESP_TESTS/clube-14.png`.

**Log real de 14/12/2026, após a entrega.** `nfsmod_log.txt` registra o serviço da 14.00 iniciado às 17:29:52 e a DLL descarregada às 17:34:33. Das 56 amostras registradas de leitura de veículos, 17 levaram pelo menos 50 ms e a maior levou 229,1 ms. Falta medir a relação com o tempo dos quadros.

**Relato do jogador e pendências de pista.** Último relato sem travar na 13.27. Última conexão entre PCs confirmada na 13.23. Falta retorno sobre a 14.00. Conferir atalhos, notificações e persistência, comparar RPM, marcha e nitro com o jogo em dois carros, incluindo ré e neutro ainda desconhecidos. Testar a descoberta por broadcast entre computadores reais, sincronização, perdas de sinal, placar, câmera e estabilidade em pista. O teste de descoberta usou o próprio PC e portas alternativas. `Desempenho` mede tempos por operação e FPS com e sem HUD. A DLL segue ativa com F1. Falta medir CPU e memória em partida, inclusive uma referência com o mod fora do jogo. Não há redução real de consumo comprovada.

### Histórico da 13.28

**14/12/2026 — 13.28 instalada e publicada.** `b2v13.28-arcade` em `dxgi.dll`, `Mod menu/build/B2V13_LAN/dxgi.dll` e `Mod menu/publicacao-github/dxgi.dll` com SHA256 `96ACD23BBFD302EAC0B0414348220005AA283FDA8B76A7D1274C99759B9897F0`. Catálogo local e da publicação `C2FD787ABA7C39E950E864FA1996FE6D0ACA1CEDEAA9B0503C49170A27057127`, apenas primeira linha atualizada. Jogo fechado. Backups conferidos em `Mod menu/backups/dxgi_antes_arcade_13_27_B1CA883A.dll` e `Mod menu/backups/catalog_antes_arcade_13_27_E0915AEC.ini`. `main` local limpa e igual à remota `d20feb333046f1b02d805bc0c838087f6e75b067`. Somente DLL e catálogo publicados. Consulta de versão remota retornou 13028.

**Insert → Arcade** inclui Desafios, Fantasma, Telemetria e Histórico. Velocidade de 200 km/h por 5 s, perseguição aproximada por viatura a até 150 m com 100 km/h por 10 s. Curvas rápidas e derrapagens estimadas pela direção e deslocamento. Recordes de velocidade e pontos, distância e desafios por modelo, 32 sessões e 32 rodadas LAN em `%LOCALAPPDATA%\RivalsMod\interface.dat.arcade` com salvamento periódico de 15 s e ao perder leitura. A última gravação manual fica em `interface.dat.volta`, limitada a 10 min. Grave parado, passe de 5 km/h, salve na chegada. Volte ao ponto roxo e acelere dentro de 20 m. O tempo pessoal é comparado ao alcançar a chegada em um raio de 12 m, sem controle do caminho intermediário. Os fantasmas são projeções visuais sem colisões. Interface v4 lê v1 a v3, com Oceano, Neon, Pôr do sol e atalhos trocáveis de F1 a F12 para ocultar, lista, diagnóstico e desempenho. Insert permanece fixo.

**Corrida LAN** mostra apelido, modelo, velocidade, distância, histórico e carro suavizado com aerofólio. Em caso de perda de sinal a troca UDP continua, falhas de socket tentam reabrir a cada 3 s até desconectar. O anfitrião adiciona até oito pontos em ordem, com 60 m de separação, marca chegada e alinha os carros a 100 m ou mais do primeiro alvo. Os dois PCs devem usar 13.28 para checkpoints. Progresso independente controlado pelo anfitrião, reversão no duelo. Pacotes adicionais de identificação e progresso, quadro de posição de 60 bytes preservado.

**Testes locais.** Release x64, 20 exportações comparadas com a instalação anterior. `test_vehicle_session`, `test_lan_race` incluindo loopback UDP, duelo, checkpoints, reconexão por retorno do sinal, pontuação, gravação e interpolação, nitro sintético, troca de carro e histórico. `render_hud.bat` com simulação ImGui/WARP, radar, editor, perfis, atalhos, releitura de histórico e volta. `check_panel_input.bat` passou em mouse, F1, foco e LAN oculta. Prévia simulada `Mod menu/build/ESP_TESTS/arcade-13-28.png`.

**Evidência anterior e pendências.** Na captura anterior `intensiva_20261214_02.jsonl`, 125 amostras do One:1. Acima de 60 km/h, RPM por km/h mediano de 112,42 / 60,98 / 40,08 / 29,33 / 23,03 / 18,86 para códigos 2 a 7, compatível com marchas crescentes. Os códigos iniciais têm poucas observações. A estimativa código menos um para códigos a partir de 2 precisa de conferência visual. Ré e neutro continuam sem identificação. A 13.28 ainda não possui log nem relato do jogador em pista. Próximo teste individual em Arcade → Telemetria, marque mostrar na pista, compare o painel, nitro, pontuação e uma volta pessoal. Depois testar dois PCs atualizados com apelido, checkpoints, fantasma, reconexão, placar e histórico do duelo. A confirmação sem travamentos refere-se somente à 13.27.

### Histórico do radar

**14/12/2026 — 13.27 instalada e publicada.** A versão `b2v13.27-radar` inclui o duelo da 13.26. Em **Insert → Veículo e radar**, o zoom varia de metade ao dobro do alcance base, limitado a 100–3000 m, com 120 km/h como referência. Rotação suave, rastros curtos, setas na borda e aviso traseiro configuráveis. O aviso exige aproximação superior a 5 m/s em três amostras até 100 m no setor traseiro. A polícia usa escudo azul, os corredores usam losango amarelo e o piloto LAN usa anel turquesa com ponto e legenda. O desenho reutiliza vetores e os eixos dos 36 traços, com comparação de distâncias ao quadrado na separação dos ícones.

**Interface** tem abas, ícones e transição. Três perfis manuais em `%LOCALAPPDATA%\RivalsMod\interface.dat.perfil1` a `perfil3` além do salvamento automático normal. **Atualizações** consulta manualmente ou, se habilitado, ao abrir o menu uma vez por sessão. A escolha é global e começa desligada. Para futuras publicações, atualizar junto com a versão do CMake a primeira linha do catálogo `; RivalsMod 13.27` e os testes de versão em `build/ESP_TESTS/hud_preview.cpp`. Essa linha é a única alteração no catálogo. A consulta em segundo plano usa WinHTTP e a instalação é manual.

**Testes locais e remotos.** Release x64 e 20 exportações conferidas. `test_vehicle_session`, `test_lan_race` em loopback UDP com duelo, retorno de sinal, ping e janela de perda, `check_panel_input.bat` e `render_hud.bat` passaram. ImGui/WARP simulou movimento, aproximação, perda de amostra, direção, perfis, editor, F1 e mouse. Prévia montada em `Mod menu/build/ESP_TESTS/radar-13-27.png`. `hud_preview.exe --check-update` recebeu 13027 do GitHub com sucesso após a publicação. A cópia `main` ficou limpa em `9314c9df51ebc67d72315c5d1961b124b917bdbf`, igual à remota. README preservado. Jogo fechado durante a instalação.

**Relato do jogador em 14/12/2026.** Confirmou que todos os testes individuais da 13.27 deram certo e que não houve travamentos durante a partida. A LAN entre dois PCs ainda não foi testada nessa versão. Não foram informadas medições de FPS ou CPU.

**Log real de 14/12/2026.** `nfsmod_log.txt` registra a 13.27 iniciada às 14:50:59, abertura e fechamento do menu pelo Insert, uma leitura com quatro oponentes às 14:57:12 e descarregamento da DLL às 14:57:21. Nenhuma linha WARN, ERROR ou FATAL no trecho conferido. O log não comprova o resultado visual ou o desempenho em pista.

**Pendente em dois PCs.** Atualizar o outro PC para a 13.27 antes de validar fantasma, duelo, placar, destino e diagnóstico em **Corrida LAN**. Ping inclui o tempo de quadro dos dois jogos. A perda é estimada pelas últimas 64 posições e pode incluir pacotes fora de ordem. Última conexão confirmada pelo jogador entre PCs na 13.23.

### Histórico do duelo

**14/12/2026 — 13.26 instalada e publicada.** A DLL `b2v13.26-lan-duel` inclui a telemetria de sessão da 13.25. O anfitrião ativa **Insert → Corrida LAN → Duelo arcade (melhor de três)** após conectar. O sprint simples continua disponível. A primeira dupla de vitórias decide o duelo. Cada rodada só pontua quando ambos chegam. Empates e cancelamentos preservam o placar. O botão **Inverter percurso** usa a posição do anfitrião na largada anterior como nova chegada. Alinhem os carros e iniciem a contagem novamente. Ao terminar, **Novo duelo no sentido inverso** zera os pontos. A opção de duelo é temporária. O nitro permanece original e não foi criado velocímetro esportivo.

**Verificação local.** A compilação Release x64, as 20 exportações por nome e ordinal e os hashes da instalação e dos backups foram conferidos. `test_lan_race` passou em loopback UDP com ida e volta, empate, cancelamento, vencedor, queda de sinal e retorno. O placar viaja em um pacote separado e o quadro de posição continua com 60 bytes. `test_vehicle_session`, `check_panel_input.bat` e `render_hud.bat` passaram, incluindo F1 com LAN ativa, mouse, radar, fantasma e preferências. Prévia simulada pelo ImGui em `Mod menu/build/ESP_TESTS/duelo-13-26.png`. O jogo estava fechado na instalação. Sem confirmação em pista ou em log da 13.26.

**Pendente para os pilotos.** Testar três corridas e conferir o placar invertido em cada tela. A análise anterior do nitro confirmou variações nas leituras e não validou alterar a reserva.

### Histórico da coleta

**14/12/2026 — Coleta intensiva encerrada.** O relatório atual está em `Mod menu/docs/logs/intensiva_20261214_02.resumo.md`, com gráfico `.png`, diário `.jsonl` e metadados `.json` de mesmo nome base. O teste `_01` teve acesso negado e zero leituras. A rodada `_02` durou cerca de 180 s com `--selected --wait-car --stream --interval 0.1`. Houve 125 amostras estáveis do One:1, 31 tipos de componentes e zero erros registrados. O coletor fechou o acesso ao jogo. A mediana real foi de 1,29 s entre leituras e a maior lacuna foi de 3,14 s. Máxima amostrada de 331,68 km/h, vida mínima de 27,31%, nitro de 0 a 100%. Os campos de estado de nitro coincidiram em 125/125, 15 com estado 1. O teste real comprova variação, ainda sem comparação visual sincronizada.

**Rotação e marcha.** Dois subagentes avaliaram a velocidade e a transmissão em arquivos anteriores. A volta nova confirmou o padrão. No componente `0x1540E80`, tipo 173, `float32 +0x70` indica RPM, `float32 +0x74` rotação normalizada, `uint32 +0x78` código provável da marcha e `float32 +0x7C` velocidade candidata em m/s. Na volta atual foram observados 992 a 7.550 RPM e códigos 2 a 7. A relação `max(0, (RPM - 1000) / 6500)` coincidiu com o valor normalizado dentro de 5e-8 no One:1. O valor pode superar 1. O ajuste em 2.255 observações com rotação normalizada positiva de 23 modelos indica escalas específicas por veículo. O candidato de velocidade apresentou erros extremos nos dados antigos, inclusive com duas referências físicas próximas. Manter a referência física atual. Próximo teste útil é comparar com o painel e observar ré, parada e arrancada em outro carro. A hipótese 2 = primeira marcha segue sem confirmação visual.

**Ferramentas.** `tools/capture_research.py` recebeu a opção `--stream` para guardar só o diário de amostras, sem duplicar registros na memória e no JSON, com limite de 128 MiB. `tools/monitor_volta.py` agora relata RPM estimado e códigos de marcha. Passaram os cinco testes sintéticos de `tools/test_monitor_volta.py`. A análise offline da rodada e a conferência do gráfico também foram realizadas. A DLL instalada permanece na 13.24, a 13.25 segue apenas compilada e os hashes do catálogo e das duas DLLs conferiram. Sem instalação ou publicação.

### Histórico da primeira volta

**14/12/2026 — Monitor de volta e teste real concluído.** O jogo usava a DLL 13.24. `Mod menu/docs/logs/volta_20261214_02.resumo.md` resume o diário `.jsonl` da coleta de dois minutos. O primeiro teste `_01` teve acesso negado no ambiente restrito e zero amostras. O segundo terminou com handle fechado e sem erros. Em 338 leituras, 75 registraram o Koenigsegg One:1 estável, com 31 tipos de componentes, máxima amostrada de 234,50 km/h, vida de 97,80 a 100% e nitro a 100% em todas. A mediana de 1,06 s entre amostras pode perder eventos curtos. Ainda falta observar consumo e recarga nessa coleta com o jogador.

`Mod menu/MONITORAR.bat` chama `tools/monitor_volta.py`, que usa `tools/capture_research.py --selected --wait-car` em leitura local do carro selecionado, sem câmeras. Com o jogo aberto, aguarda até 90 s e cronometra 120 s ao detectar carro estável. Salva `volta_*.jsonl`, `.json` e `.resumo.md` em `Mod menu/docs/logs/`. O teste real usou `--selected` antes da adição da espera. O atalho completo com espera ainda precisa de teste no jogo. `tools/test_monitor_volta.py` passou nos quatro testes sintéticos. O relatório da coleta real foi gerado pelo analisador. Não há coleta em segundo plano.

**Achado exploratório.** O float no componente `0x1540E80 + 0x7C` acompanhou a velocidade física na volta e em três monitores anteriores, com correlações por arquivo de 0,9981 a 0,9997 em 556 observações selecionadas. A escala é compatível com m/s. Verificar outro modelo e as diferenças durante frenagem antes de usar o campo. RPM e marcha permanecem sem identificação. DLLs e catálogo conferidos sem mudança. Não houve instalação ou publicação.

**14/12/2026 — Investigação de nitro offline.** `Mod menu/docs/NOS_ESTADO_20261214.md` registra o novo candidato `S+0x4C0`. O verificador `Mod menu/tools/conferir_estado_nos.ps1` reproduziu a coincidência com o estado interno em 1.542 observações estáveis de oito arquivos. Falta comparar com a barra e o efeito em pista, inclusive com reserva vazia e outro modelo. A análise usou apenas capturas arquivadas. DLLs e catálogo permaneceram intactos.

**14/12/2026 — A 13.25 está compilada e passou nos testes locais. A versão instalada continua na 13.24.** A nova DLL está em `Mod menu/build/B2V13_LAN/dxgi.dll`. Não houve instalação, novo backup ou envio ao GitHub. A cópia local de publicação está limpa na `main`, em `a1332ef`, com a mesma DLL e o mesmo catálogo da instalação. A raiz do jogo não é um repositório Git. Os fontes em andamento ficam fora da cópia de publicação.

**Próximo passo individual.** Quando a 13.25 estiver instalada, abrir **Insert → Veículo e radar → Telemetria da sessão** e clicar em **Zerar sessão**. Ficar até 3 km/h por pelo menos 0,4 s, fechar o menu, acelerar até 200 km/h e frear. Reabrir e conferir máxima, distância, picos em G e tempos. Repetir com F1, testar Alt+Tab e troca de carro. Verificar o impacto no desempenho com o HUD oculto. O teste LAN em dois PCs fica para quando o segundo jogador estiver disponível.

### Telemetria da 13.25

- `Mod menu/core/vehicle_session.h` usa `speedKmh` do veículo selecionado. A distância vem da velocidade média entre amostras. A aceleração é suavizada e os tempos de 0–100, 0–200 e 100–200 km/h usam interpolação. São estimativas locais. Nenhum novo campo do jogo foi confirmado e o catálogo permaneceu intacto.
- `Mod menu/ui/panels_esp_live.cpp` e `panels_esp.h` compartilham a amostra com `ui/panels_telemetry.cpp`. A coleta segue ativa com o jogo em foco, inclusive com o menu fechado ou F1. Perda de foco, amostra inválida ou lacuna de 250 ms ou mais interrompem a tentativa e preservam os recordes. Trocar de veículo ou gerenciador e zerar manualmente apagam os dados da sessão.
- `Mod menu/tests/test_vehicle_session.cpp` passou com amostras de 100 ms, perda de sinal, frenagem, seleção inválida, troca de identidade e reinício. O alvo está em `Mod menu/CMakeLists.txt`. `test_lan_race` passou em loopback. `check_panel_input.bat` e `render_hud.bat` passaram em simulação de mouse, F1, foco, radar, fantasma, editor e preferências. A prévia `Mod menu/build/ESP_TESTS/1280-session-menu.png` foi conferida em 1280×720 com dados simulados. Nenhuma medição da 13.25 foi confirmada em pista.

### Testes pendentes no jogo

**Fantasma introduzido na 13.24 e mantido na 13.26.** Confirmar a posição com câmera externa, curvas, ré e movimento lateral. A silhueta é uma estimativa gráfica, sem carro real, colisão ou garantia de escala visual.

1. **Mouse e edição.** O jogador relatou que o Insert abria, mas o cursor travava ou não clicava. A correção passou na simulação. O log confirma abertura e fechamento pelo teclado. Falta confirmar se é possível clicar em **Editar posições**, arrastar um painel, redimensioná-lo, clicar em **Concluir** e voltar a dirigir com o controle normal. Conferir também a volta do Alt+Tab e o F1 com o editor aberto.
2. **Persistência.** Após uma alteração, aguardar meio segundo, fechar o menu e reabrir o jogo. Conferir se posição, escala, cores e opacidade voltam. O arquivo real `%LOCALAPPDATA%\RivalsMod\interface.dat` não foi encontrado na verificação inicial. A ausência é compatível com preferências ainda intactas. O teste de gravação usa um perfil isolado em `Mod menu/build/ESP_TESTS/RivalsMod/`.
3. **HUD na pista.** Confirmar visualmente se a seleção acompanha o carro do jogador, se a lista está legível e se o radar indica a direção esperada. A última sessão observada já retornou veículos. Não interpretar o histórico de leituras vazias da 13.19 como estado atual.
4. **LAN fantasma.** Com a 13.26 nos dois PCs, em Insert → Corrida LAN, ativar Carro fantasma na pista e testar, primeiro com 10 a 20 m entre os pilotos, depois de diferentes direções. Usar a câmera externa atrás do carro. `LAN ~` identifica a perspectiva aproximada quando a câmera do jogo não está disponível. O campo de visão, a altura e a inclinação são ajustes de sessão. Inverter lateral muda também o radar.

## Publicação no GitHub

Em 15/12/2026, a pasta `skills/` da raiz do jogo foi copiada para a raiz do projeto de desenvolvimento, incluindo `.system`. Foram conferidos 348 arquivos, com 61 arquivos `SKILL.md`. A cópia serve para transferência entre computadores. Nenhum script das skills foi executado. A instalação 14.60, os backups e o ZIP para jogar permanecem inalterados. Continua pendente a validação do fantasma em dois PCs.

Em 14/12/2026, a `main` remota foi conferida em `1f221110ba68510790b733203f52569ee7d59735`. Somente `dxgi.dll` mudou para a 13.26. Catálogo e README preservados. Cópia de publicação limpa após o envio.

Em 14/12/2026, o commit `a1332ef` atualizou apenas o README na `main` com o guia de instalação, controles, LAN e os botões da DLL e do ZIP. Ambos usam `refs/heads/main`. Os links foram confirmados na página publicada. Os downloads da DLL e do ZIP foram testados e os arquivos do mod conferidos por SHA-256. Manter `dxgi.dll` na raiz da branch para preservar o download direto. Nenhuma alteração no jogo ou teste em pista nesta etapa.

Em 14/12/2026, a cópia local `Mod menu/publicacao-github` foi conectada a `anonmy01/nfsrivalsmod`, branch `main`. Os SHA-256 dos dois arquivos instalados coincidiram com os do commit `b23a306`. O teste `git push --dry-run` retornou `Everything up-to-date`. Nenhum envio novo foi necessário. O jogo e a DLL instalada permaneceram intactos.

Desde 15/12/2026 o jogador pediu para manter também os fontes, testes, documentação e memória atualizados no repositório privado. Ao iniciar, conferir `git status` e sincronizar a `main` com `git pull --ff-only` se estiver limpa. No PC de origem o clone fica em `Mod menu/publicacao-github`. Comparar com os fontes externos antes de editar e conciliar alterações vindas do outro PC. Em um clone de desenvolvimento, trabalhar diretamente na raiz clonada. Ao concluir uma entrega, revisar as mudanças, testar e publicar os arquivos relevantes no GitHub. Para uma nova versão, atualizar também a DLL da raiz do clone, o catálogo e `RivalsMod.zip` conforme o README. Conferir a `main` remota após o envio. Manter fora do Git os arquivos do jogo, caches, logs brutos, capturas de memória, credenciais e backups locais. Sem monitoramento em segundo plano.

## Preferências do jogador

- Conversar em português do Brasil. Priorizar visibilidade da pista, HUD compacto e controles simples. O jogador aprovou o estilo dos cartões escuros translúcidos da lista de veículos.
- Para mudanças visuais, mostrar prévias produzidas pelo próprio ImGui e informar se os dados são simulados. Ao entregar, distinguir o que foi editado, compilado, instalado e confirmado no jogo.
- A interface do mod deve poder desaparecer com F1 sem desligar os elementos originais do jogo. O mouse fica disponível no menu e volta ao jogo ao fechar.

## Histórico curto

| Versão | O que mudou |
| --- | --- |
| 13.18 | Variante anterior de lista e radar, sem a corrida LAN nativa. |
| 13.19 | Sprint LAN entre dois PCs. O outro participante aparece no radar. Cada PC simula sua partida, sem carro remoto 3D, colisões ou IA sincronizada. |
| 13.20 | A tabela grande virou um cartão que desaparece quando vazio. Mostra os cinco veículos mais próximos por padrão, até dez. A lista completa fica no menu. |
| 13.21 | Correção de foco e cursor, navegação por teclado, F1 global e F8 separado. A sessão LAN pode continuar com o HUD oculto. |
| 13.22 | Central do piloto, página Interface, editor de oito painéis, cores, opacidade, salvamento automático e ajuste do espaçamento em resoluções menores. |
| 13.23 | Radar com rotação corrigida, frente do carro, câmera ou XZ fixo, ajuste lateral, filtros, destaque do mais próximo por grupo, modelos e indicadores de borda. |
| 13.24 | Carro remoto translúcido e direção enviados separadamente dos dados de corrida. Ajuste de perspectiva aproximada para vista externa. |
| 13.25 | Build local `b2v13.25-session` com telemetria por veículo e recordes da sessão. As 20 exportações coincidem por nome e ordinal com a 13.24. |
| 13.26 | Duelo LAN opcional com placar por piloto, revanche em sentido inverso e telemetria da 13.25. Instalada e publicada. |

## Como usar a versão instalada

| Controle | Resultado esperado |
| --- | --- |
| Insert | Abre ou fecha o menu. A página inicial é Interface. O HUD de corrida fica oculto durante a edição. |
| F1 | Oculta toda a interface do mod e fecha o menu. Outro toque restaura o HUD. Enquanto oculto, Insert e F6 a F8 ficam bloqueados. |
| F6 / F7 / F8 | Alternam respectivamente lista de veículos, diagnóstico e desempenho. |
| Interface → Editar posições | Arrastar o cartão para mover ou o canto inferior direito para mudar a escala de 70% a 165%. Também há seletor e controles de posição. Concluir volta ao menu. |
| Interface → Restaurar aparência / Redefinir layout | Restaura cores e opacidade ou redefine posições e dimensões. São operações separadas. |
| Veículo e radar | Ajusta linhas, HP, orientação, inversão lateral, alcance, ampliação de posições próximas, borda e filtros por categoria. A lista completa fica nesta página. |

Oito cartões editáveis cobrem FPS, CPU, GPU, memória, posição, veículos próximos, radar e corrida LAN. O editor mostra representações dos cartões mesmo sem dados. Durante a partida, a exibição depende das opções e dos dados disponíveis. As preferências visuais são locais. F1, menu aberto, diagnóstico F7 e conexão LAN são estados temporários.

## Evidências e limites

- 13/12/2026. O jogador confirmou a ligação nos dois PCs e a LAN da 13.23. Na 13.24 passaram os testes locais de UDP e direção nos dois sentidos, expiração, corrida, mouse, F1 e perspectiva e desenho simulados com DirectX. Prévia `Mod menu/build/ESP_TESTS/1280-ghost.png`. Pacote `Mod menu/build/Rivals-LAN-13.24.zip` contém somente a DLL e teve o hash interno verificado. Conferidas as 20 exportações, a DLL instalada e o backup da 13.23. A 13.24 ainda não foi validada visualmente na pista nem no outro PC.

- Em 13/12/2026 foi gerado `%USERPROFILE%\Downloads\Rivals-13.23-Compacto.zip` para o segundo PC. São 333 arquivos, 8.954.415.800 bytes no ZIP e 10.480.614.834 bytes extraídos. A releitura completa passou no CRC e os hashes SHA-256 de `NFS14.exe`, `dxgi.dll` e `Mod menu/offsets/telemetry_catalog.ini` conferiram. Falta testar a cópia no outro PC. Para abertura direta, o pacote omite `ModData` (42 links para Data e Update e cinco arquivos próprios, incluindo `layout.toc` diferente), ferramentas, logs, backups e o projeto de desenvolvimento, exceto o catálogo. Saves e preferências externas ficam fora do pacote. O ZIP prévio do jogador foi preservado.

- A 13.23 passou nos testes simulados de projeção, eixos, câmera, inversão, queda de sinal, distâncias, entrada inválida e leitura de preferências v1. O perfil gravado agora é v2. Preservar o arquivo se voltar à DLL antiga, que só entende v1. Também passaram mouse, F1, LAN local, arraste, escala e gravação. Prévia simulada em `Mod menu/build/ESP_TESTS/radar-13-23.png` e `*-full.png`. Verificadas as 20 exportações e os hashes da instalação e do backup.
- `Mod menu/core/radar.h` calcula o plano XZ e usa a câmera disponível para orientar o eixo lateral. `core/vehicle_display_cache.h` repassa a orientação. `ui/panels_esp_live.cpp` desenha escudos, losangos e pontos cinza. O alcance ampliado usa raiz quadrada da fração da distância. Símbolos podem se deslocar para reduzir sobreposição e a borda inclui apenas veículos observados. `build/ESP_TESTS/hud_preview.cpp` contém os cenários de teste.

- Em `nfsmod_log.txt`, a sessão de 13/12/2026 registrou `worker iniciado: b2v13.22-lan-ui` às 20h30 pelo relógio do log, seguida de aberturas e fechamentos pelo Insert. Por volta de 20h35, amostras registraram um selecionado e entre dois e quatro veículos aceitos. O próprio registro ainda indica identidade humana pendente. Esses eventos não confirmam cliques nem precisão visual.
- Testes da 13.22 aprovados em simulação local para clique, F1, teclas mantidas, perda de foco, LAN com interface oculta, arraste, redimensionamento, gravação e recarga. As prévias verificaram o layout padrão em 1920×1080, 1280×720 e 800×450. A sobreposição encontrada no teste inicial em 800×450 foi corrigida.
- O teste LAN passou em loopback UDP com dados simulados, incluindo largada, chegada, tempo limite e desconexão. A rede LAN usa UDP 39714, sem autenticação ou criptografia. Usar rede privada de confiança. O guia histórico é `Mod menu/docs/LAN_SPRINT_20261213.md`.
- Prévias em `Mod menu/build/ESP_TESTS/` com os nomes `1280-menu.png`, `1280-editor.png`, `1920-full.png`, `1280-full.png`, `800-full.png` e `800-menu.png`. Os arquivos `*-hud.png` são da prévia compacta anterior. As imagens usam renderização fora do jogo.

## Mapa da pasta

| Caminho | Conteúdo e finalidade |
| --- | --- |
| `NFS14.exe`, `dxgi.dll`, `nfsmod_log.txt` | Executável x64, DLL ativa e registro de execução. `NFS14_x86.exe` é outra arquitetura. O arquivo `.pending` antigo na raiz não identifica a versão ativa. |
| `Core/`, `Data/`, `Update/`, `ModData/`, `Support/`, `__Installer/`, `__overlay/` | Arquivos do jogo, dados, instalação e suporte. O código do menu está em `Mod menu/`. |
| `Mod menu/CMakeLists.txt`, `proxy.cpp`, `overlay.cpp` | Alvos, versões, entrada do módulo, ciclo da interface, atalhos, foco, mouse e FPS. |
| `Mod menu/ui/hud_settings.h`, `hud_editor.h` | Preferências, cálculos de layout, gravação, fontes, cores, tema e editor. |
| `Mod menu/ui/panels_telemetry.cpp`, `panels_performance.cpp`, `panels_esp_live.cpp` | Navegação, cartões de desempenho, veículos, radar e painel LAN. A variante atual usa `panels_esp_live.cpp`. |
| `Mod menu/core/`, `Mod menu/modules/` | Tipos, cache de exibição, histórico, métricas e serviços. A corrida nativa fica em `modules/lan_race.cpp`. |
| `Mod menu/offsets/`, `offsets/`, `Mod menu/pointers/`, `Mod menu/referencias/` | Catálogos e material histórico. O catálogo geral e o leitor de veículos são separados. Registros exploratórios precisam de confirmação. |
| `Mod menu/docs/`, `Mod menu/logs/` | Relatórios e evidências de versões anteriores. Para histórico de interface, consultar `B2V13_15_MENU_ORGANIZADO.md` e `ESP_UX_FOLLOWUP_B2V13_18.md`. O `build/README.md` é de uma fase anterior à compilação. |
| `Mod menu/build/`, `Mod menu/backups/` | Builds de várias gerações e backups. **`build/ESP_TESTS/` também contém fontes e scripts de teste mantidos localmente.** Preservá-los em qualquer limpeza. |
| `Mod menu/tools/`, `Mod menu/tests/`, `Mod menu/deps/` | Testes, utilitários, ferramentas Python e dependências locais. Os scripts `TESTAR_*.bat` da pasta do mod referem-se a versões antigas. |
| `lan/`, `Mod menu/lan/`, `HUD-Radar.html` | Experimentos e pacotes paralelos. O Sprint LAN da DLL atual funciona independentemente de TurboRivals. |
| `Mod menu/Cheat Engine/`, `Mod menu/cheatengine-mcp-bridge/`, `Mod menu/hooks/` | Ferramentas e material auxiliar separados da interface atual. Há instruções próprias em `cheatengine-mcp-bridge/AGENTS.md`. |

O mapa resume arquivos e diretórios relevantes. A listagem inicial encontrou 8.244 arquivos acessíveis, excluindo caches e temporários. Algumas dependências antigas de `lan/TurboRivals/direto-build/deps/` estavam sem acesso. A memória não inclui cópias de binários, bancos de dados ou logs completos.

## Build, testes e recuperação

O alvo atual é `dxgi_lan` em Release x64. A máquina usa Visual Studio 18 Build Tools, CMake e PowerShell. Com o diretório de build já configurado, estes comandos partem da raiz do jogo e servem para uma futura alteração de código.

```powershell
$cmake = 'C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
& $cmake --build 'Mod menu\build\lan-native' --config Release --target test_vehicle_session dxgi_lan test_lan_race --parallel 4
& '.\Mod menu\build\lan-native\Release\test_vehicle_session.exe'
& '.\Mod menu\build\lan-native\Release\test_lan_race.exe'
& '.\Mod menu\build\ESP_TESTS\check_panel_input.bat'
& '.\Mod menu\build\ESP_TESTS\render_hud.bat'
```

Conferir o resultado de cada etapa. `render_hud.bat` gera arquivos RGBA brutos. Para renovar os PNGs, converter com a largura indicada no nome, altura igual a 9/16 da largura e quatro canais. O teste gráfico usa DirectX 11 WARP. Em sessões anteriores, o ambiente restrito bloqueou o FileTracker do MSBuild e a inicialização gráfica dos testes.

Compilar gera `Mod menu/build/B2V13_LAN/dxgi.dll`. Para uma instalação solicitada, conferir a versão, as 20 exportações por nome e ordinal, o hash e se o jogo está fechado. Guardar a DLL anterior em um backup de nome único, substituir a DLL da raiz e verificar os hashes. A restauração da 13.21 usa o backup da tabela, com o jogo fechado e a versão atual preservada.

| Referência em 14/12/2026 | SHA-256 verificado |
| --- | --- |
| `dxgi.dll`, `Mod menu/build/B2V13_LAN/dxgi.dll` e `Mod menu/publicacao-github/dxgi.dll` da 13.27 | `B1CA883AD2A9ED52DEFC9DB8F7300FB66DE63EB76F917A9469CB66D87D4D89E4` |
| `Mod menu/backups/dxgi_antes_radar3_b2v13_26_4467EEB3.dll` da 13.26 | `4467EEB3695B83AC4FA3D86CAE4E49F1B4013D8A19ED8B08976D2D587FD48D60` |
| `Mod menu/backups/build_b2v13_25_0D7E2513.dll` da 13.25, somente build | `0D7E25139AE73A6D32F0EE8171A63161BCF44B1B2C7AD0055449F9636225D34A` |
| `Mod menu/backups/dxgi_antes_duelo_b2v13_24_283AA1A5.dll` da 13.24 | `283AA1A5C1A41203EA0404F922E76DD267515DBC2B66F46F99F08DC65C357F4F` |
| `Mod menu/offsets/telemetry_catalog.ini` e cópia de publicação | `E0915AECD207DBDC6A82B63865361E46E1E0B1B9ED0CC74790449B7AFC0AA111` |
| `Mod menu/backups/catalog_antes_radar3_6A9703E4.ini` | `6A9703E4729E5826FC39917567414B66665AF592667C3AF8451E4F42551688EB` |
| `Mod menu/backups/dxgi_antes_fantasma_b2v13_23_66A93F9D.dll` | `66A93F9D1025CADE59609E49788EB221CB9988A331A6D37D59A16E2D597CC8DF` |
| `Mod menu/backups/dxgi_antes_radar_b2v13_22_6AB48E6C.dll` | `6AB48E6C68511D5953716DB6AC1422B2407C0EA395D5FBC7907C004873280FDF` |
| `Mod menu/backups/dxgi_antes_editor_b2v13_21_ADDE5FAC.dll` | `ADDE5FAC5CA4D1C6D99AE0200441B1C47C0CFFAEABD45225E8AAB2059E039108` |
| `NFS14.exe` x64 | `CF186CD4D3CC0A6A2626CB2DB3983689A63F7E0EAC4FE014C58141F7F6796839` |

## Manutenção da memória

Ao concluir uma tarefa do [checklist de progresso](PROGRESSO.md), atualize a caixa correspondente e o registro de mudanças desse arquivo junto com a memória. Diferencie implementação, simulação, log e confirmação do jogador.

Ao concluir trabalho relevante, ajustar primeiro “Próxima retomada”, mantendo apenas pendências atuais. Atualizar data, histórico, caminhos, versões e hashes que mudaram. Anotar a última validação observada e o que ainda depende do jogador. Manter este documento curto e referenciar relatórios extensos por caminho. Evitar incluir endereços pessoais, credenciais, capturas de memória ou conversas inteiras.
