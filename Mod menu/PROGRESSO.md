# RivalsMod — progresso e próximos passos

**1º de janeiro de 2027 · Versão estável 16.40** · [Memória e histórico técnico](MEMORIA.md) · [Guia de pista](GUIA_14.md)

**16.40 aprovada pelo jogador em 01/01.** A série reúne LAN 5.0, salas nomeadas, temas, gráficos, recordes e GPS com locais salvos. [Guia da versão](VERSOES_16.md).

**15.90 aprovada pelo jogador em 31/12.** Menu lateral compacto, perfis LAN, controle de vagas, diagnóstico, retomada manual de sala, estatísticas e projeção suavizada. [Guia da versão](docs/LAN_1590.md). A sessão nativa com colisões segue em pesquisa.

## Histórico até a 15.30

**Por onde retomar** — A 15.10 foi validada em pista nos dois PCs pelo jogador (17/12). A **15.20 · Telemetria avançada** foi reinstalada em 19/12 após revisão: a primeira instalação (18/12) falhou em pista nas quatro frentes novas e foi revertida pelo jogador; a auditoria contra `nfs14estudos` (ver seção 11) confirmou a base 15.10 e apontou os defeitos nas rotas novas, que foram corrigidos. **Validada em pista pelo jogador em 19/12 ("tudo funcionou perfeitamente"); instalada e publicada no GitHub (`3e6b09e`) no mesmo dia.** A **15.30 · Campos vivos da Fase D** foi instalada em 19/12, validada em pista pelo jogador em 21/12 ("testei tudo") e publicada no GitHub no mesmo dia; decisão de manter a 15.30. Pendente: instalar no segundo PC. A lista de ideias fora destas quatro etapas serve como contexto.

1. **LAN 4.0 · implementada** — Posição do fantasma, iluminação, rodas, manobras, reconexão e campeonato persistente. Falta validar em pista.
2. **Mapa inteligente · 15.10 instalada** — Estradas persistentes, sincronização LAN, destinos, rotas, locais de cadastro manual e zoom. **Validada em pista nos dois PCs pelo jogador em 17/12.**
3. **Telemetria avançada · 15.20 revisada (19/12) + 15.30 campos vivos (21/12)** — Validação de marcha, RPM e nitro, poderes equipados, HP por papel, nitro com números reais e diagnóstico de câmera (ver seção 11; a reconstrução de VP foi removida na revisão). A 15.30 acrescentou nitro em uso (`S+0x4C0`), ficha do config NOS, entrada viva, velocidade escalar, rotação, força de frenagem e fallback de saúde `S+0x2D0`. **Validada em pista pelo jogador em 21/12.**
4. **Interface 4.0** — Reformular o menu, personalizar temas, editar o HUD por arraste e criar central de notificações e painel de diagnóstico e desempenho.

| Etapa | Situação | Próxima evidência útil |
| --- | --- | --- |
| 14.00 · Clube | Instalada e publicada | Conferir a experiência em pista e a LAN em dois PCs |
| 14.50 · Física e telemetria | Instalada e publicada | Validar eixos, marcha, RPM e nitro em dois carros |
| 14.60 · LAN unificada | Substituída pela 15.00 | Backup local da DLL e do catálogo conferido |
| 15.00 · LAN 4.0 | Substituída pela 15.10 | Conferir placa, manobras, reconexão e classificação em dois PCs |
| 15.10 · Mapa inteligente | **Validada em pista nos dois PCs (17/12)** | Conferir custo de mapas grandes e conflito da tecla M em uso longo |
| 15.20 · Telemetria avançada | **Validada em pista (19/12); instalada e publicada** | Instalar no segundo PC |
| 15.30 · Campos vivos da Fase D | **Validada em pista (21/12); instalada e publicada** | Instalar no segundo PC |

Uma caixa marcada indica que o recurso descrito existe na versão indicada. As caixas abertas com **Validar** ou **Parcial** registram o que falta comprovar ou completar. **Investigar** indica uma hipótese cuja viabilidade continua em aberto. As demais caixas abertas são propostas.

## Ordem sugerida

| Ordem | Trabalho | Resultado esperado |
| --- | --- | --- |
| 1 | Preservar os componentes XYZ da velocidade | Distinguir direção do carro e sentido do movimento |
| 2 | Validar RPM, marcha, ré, neutro e nitro | Instrumentos coerentes com a pista |
| 3 | Identificar perseguição e fuga | Melhorar Fugitivo e desafios policiais |
| 4 | Distinguir garagem, pausa e carregamento | Pausar leituras e cronômetros quando fizer sentido |
| 5 | Confirmar inclinação e rotação | Alinhar o fantasma com rampas e curvas |
| 6 | Investigar acelerador, freio e direção | Analisar manobras e comparar voltas |
| 7 | Investigar eventos e checkpoints | Integrar a carreira às provas originais |
| 8 | Validar o mapa entre partidas | Explorar e navegar por trajetos conhecidos |
| 9 | Melhorar a sincronização da LAN | Reduzir saltos e preservar o progresso após quedas |
| 10 | Salvar campeonatos e rivalidades | Continuar a disputa em outro dia |

## 1. O que existe na 14.00

- [x] Ler posição XYZ, frente do veículo, velocidade em km/h e distância entre veículos.
- [x] Exibir modelo e distinguir policial, corredor e trânsito quando a classificação está disponível. Manter a categoria desconhecida nos casos ambíguos.
- [x] Usar posição e direção da câmera para projetar coordenadas 3D na tela.
- [x] Exibir radar com zoom adaptativo, rotação suave, rastros, setas de borda, alerta traseiro e distinção de altura.
- [x] Abrir com `M` o mapa de trajetórias da sessão e da gravação carregada. Marcar a posição atual como destino.
- [x] Criar sala de até seis participantes com descoberta, equipes, pronto, contagem regressiva, Corrida, Caçada e Rei da estrada. Manter o duelo por IP.
- [x] Compartilhar a rota do anfitrião e somar pontos durante a sala. Projetar os carros remotos sem colisão física.
- [x] Manter carreira local por usuário do Windows com XP, níveis, créditos, conquistas, medalhas e duas missões diárias.
- [x] Oferecer Arrancada de 400, 800 e 1.000 m, Drift, Fugitivo, Exploração e Contrarrelógio.
- [x] Salvar quatro percursos, oito voltas, parciais e histórico por carro. Importar e exportar fantasmas por arquivo.
- [x] Abrir o menu com `Insert`, ocultar a interface com `F1`, editar o HUD e salvar três perfis visuais.
- [x] Medir duração de operações e FPS com HUD visível ou oculto. Manter cópia anterior dos arquivos de preferências e estatísticas.

## 2. Dados e offsets a validar ou investigar

O [catálogo](offsets/telemetry_catalog.ini) contém 70 entradas com prefixo `candidate_`. Algumas leituras da DLL ficam em [esp_offsets.h](core/esp_offsets.h) e [esp_service.cpp](modules/esp_service.cpp). Uma entrada no catálogo pode representar configuração estática, um candidato ou um valor observado. A validade em pista depende do carro, da situação e da versão do executável.

### Evidências disponíveis

- [ ] **Parcial** — Classificar os 70 candidatos por significado, utilidade, origem, unidade e confiança. Registrar os inconclusivos.
- [ ] **Validar** — Distinguir o carro do jogador humano ao trocar de modelo, entrar na garagem ou mudar de câmera.
- [x] **14.50** — `ReadPhysicalSpeed` preserva XYZ com instante e validade junto à magnitude em km/h. [Relatório de velocidade](docs/SPEED_KMH_20261212.md)
- [ ] **Validar** — Comparar em pista reta, ré, curva, derrapagem, salto, queda e ladeira. A captura anterior e as simulações estão resumidas na [memória](MEMORIA.md).
- [ ] **Validar** — Comparar RPM e marcha com o painel em dois carros, incluindo trocas, ré e neutro. Confirmar o significado dos códigos observados.
- [ ] **Validar** — Comparar vida atual e máxima antes e depois de colisão e reparo em carros e facções diferentes. Houve confirmação visual em um caso. [Relatório de vida](docs/HEALTH_FOLLOWUP_20261212.md)
- [ ] **Validar** — Comparar reserva, consumo e recuperação do nitro com a barra do jogo em dois modelos.
- [ ] **Validar** — Dois candidatos ao estado de uso do nitro coincidiram em 1.542 amostras estáveis, 233 no estado 1. Comparar com o efeito em pista durante três usos curtos, um uso contínuo até esgotar e uma tentativa com a reserva vazia. Registrar se o intervalo entre amostras perdeu algum acionamento. [Estudo do nitro](docs/NOS_ESTADO_20261214.md)

### Física e controles

| Prioridade | Dados desejados | Aplicação |
| --- | --- | --- |
| Máxima | Velocidades lateral, longitudinal e vertical | Drift, ré, saltos e quedas |
| Máxima | Aceleração XYZ e força lateral | Arrancada, frenagem e curvas |
| Máxima | Velocidade angular, inclinação e rotação | Previsão de curvas e orientação do fantasma |
| Alta | Volante, acelerador, freio e freio de mão | Manobras, animação e telemetria |
| Alta | Rotação e contato de cada roda com o chão | Patinagem e tempo no ar |
| Média | Superfície e compressão da suspensão | Terra, asfalto e animações |
| Média | Marcha máxima, limite de RPM, potência e torque | Comparação entre carros |

- [x] **14.50** — Calcular velocidades lateral, longitudinal e vertical e comparar o movimento com a orientação para pontuar drift e identificar deslocamento em ré.
- [x] **14.50** — Calcular aceleração, desaceleração e g lateral com amostras temporizadas. Reiniciar após salto de posição, perda de sinal ou troca de carro.
- [x] **14.50** — Estimar salto e queda pela variação da velocidade vertical.
- [ ] Investigar rotação angular, inclinação e orientação completa do veículo.
- [ ] Investigar ângulo do volante, intensidade do acelerador e do freio e acionamento do freio de mão.
- [ ] Investigar rotação, contato das rodas, superfície e suspensão.
- [ ] Investigar marcha máxima, limite de RPM, potência e torque por modelo.

### Nitro, danos e perseguições

- [ ] Distinguir capacidade máxima, nitro ativo, reserva esgotada, taxa de consumo, taxa de recuperação e autonomia estimada.
- [ ] Registrar dano do último impacto, intensidade da colisão e tempo desde o último dano.
- [ ] Reconhecer destruição e reparo para encerrar provas e registrar passagens por postos.
- [ ] Investigar perseguição ativa, nível de procurado, início e término da perseguição.
- [ ] Identificar estado de fuga, tempo restante e captura do jogador.
- [ ] Distinguir patrulha de perseguição e contar os perseguidores envolvidos.
- [ ] Registrar recompensa acumulada e multiplicador de pontos.

Fugitivo usa proximidade e velocidade como aproximação. Os dados de configuração descritos no [estudo de mundo e eventos](docs/WORLD_NEXT_20261212.md) ainda precisam de correlação com o estado da partida.

### Mundo, mapa e provas oficiais

- [ ] Identificar região e nome da estrada atual.
- [ ] Investigar destino e percurso do GPS, geometria das vias, esconderijos, postos de reparo e locais de eventos.
- [ ] Identificar hora do mundo, clima e intensidade da chuva.
- [ ] Distinguir mundo livre, garagem, carregamento e pausa.
- [ ] Identificar nome, código e tipo de evento, posição na corrida e quantidade de participantes.
- [ ] Registrar volta atual e total de voltas, checkpoint atual e próximo checkpoint.
- [ ] Identificar distância até a chegada e percentual de conclusão.
- [ ] Comparar tempo oficial, recorde, classificação final, medalha e vitória ou derrota.

## 3. Multiplayer LAN 4.0

### Conexão e sincronização

- [x] Unir descoberta e IP na sala de seis, com Duelo para dois, histórico de tempos e diagnóstico de ida e volta e perda no enlace direto com o anfitrião.
- [x] Reconectar na mesma sessão preservando piloto, equipe, progresso e pontos. Até 15 s de pausa acumulada do cronômetro por prova.
- [ ] **Validar** — Interromper brevemente a rede do convidado e retomar no mesmo checkpoint. Fechar a sala ou o jogo encerra a sessão.
- [ ] Mostrar várias salas disponíveis e manter histórico de salas encontradas.
- [ ] Permitir salas privadas com senha e verificar compatibilidade entre versões.
- [ ] Mostrar ping, perda e última atualização por jogador na sala de seis vagas.
- [ ] Sincronizar relógios, compensar latência e tratar pacotes atrasados ou fora de ordem.

### Fantasma remoto

- [x] Compartilhar o último XYZ entre radar, mapa e modelo. Recusar amostras vencidas e desligar a estimativa pelo capô por padrão. Renovar silhueta, sombra, rodas, aerofólio e luzes.
- [x] Usar a mesma leitura para câmera e posição local, recusar câmera distante e transmitir inclinação, fase das rodas, drift, salto e frenagem. Desenhar faróis, luzes de freio e fumaça.
- [ ] **Validar** — Conferir câmera e posição a 90, 69 e 22 m, ultrapassar o carro parado e olhar para trás em dois PCs na 15.00. Conferir efeitos durante manobras.
- [ ] Variar silhueta por categoria de carro, representar esterçamento dianteiro e efeito de nitro conforme os dados disponíveis.
- [ ] Ajustar transparência, nome e distância acima do veículo.
- [ ] Indicar a direção do amigo fora da tela e suavizar curvas e correções de posição.
- [ ] **Investigar** — Avaliar separadamente a viabilidade de veículos físicos compartilhados. Na 14.00 cada PC mantém seu próprio mundo e tráfego.

### Competição entre jogadores

- [x] Salvar pontos, provas e vitórias da temporada no anfitrião. Manter rivalidades entre temporadas em cada PC e recuperar o placar por apelido ao reabrir a sala.
- [ ] Permitir revanche, convites, votação da próxima prova e modo espectador.
- [ ] Criar classificação por veículo, corridas por equipes e provas com várias voltas.
- [ ] Definir penalidades por atalhos e largada antecipada. Hoje a largada pode ser cancelada.
- [ ] Compartilhar biblioteca de percursos, fantasmas e recordes diretamente pela LAN. A rota ativa já é enviada pelo anfitrião.

## 4. Vinte propostas de modos Arcade

- [ ] **Bomba-relógio** — Manter uma velocidade mínima crescente.
- [ ] **Rei da velocidade** — Acumular o maior tempo acima da meta.
- [ ] **Polícia e ladrão** — Alternar entre perseguidor e fugitivo por rodada.
- [ ] **Melhor de cinco** — Disputar cinco modalidades com placar único.
- [ ] **Precisão** — Cruzar os pontos na velocidade solicitada.
- [ ] **Combo infinito** — Encadear manobras para aumentar a pontuação.
- [ ] **Maratona** — Percorrer a maior distância no tempo disponível.
- [ ] **Resistência** — Completar várias voltas dentro do limite de tempo.
- [ ] **Reação** — Comparar a resposta de cada jogador ao sinal de largada.
- [ ] **Drift livre** — Pontuar por duração e ângulo sem o limite da prova atual.
- [ ] **Saltos** — Medir distância e tempo no ar.
- [ ] **Radar de velocidade** — Comparar velocidades em pontos específicos.
- [ ] **Caça ao tesouro** — Encontrar destinos escondidos pelo mapa.
- [ ] **Cooperativo** — Cumprir objetivos conjuntos com outro jogador.
- [ ] **Direção perfeita** — Percorrer uma distância sem receber danos.
- [ ] **Comboio** — Manter os carros próximos durante um percurso.
- [ ] **Eliminação** — Eliminar periodicamente o último colocado.
- [ ] **Dominação** — Conquistar regiões e pontos do mapa.
- [ ] **Desafio diário** — Variar a prova de cada dia além das metas de carreira.
- [ ] **Aleatório** — Sortear veículo recomendado, rota e modalidade.

## 5. Radar 5.0 e mapa inteligente

- [x] **15.10** — Salvar estradas percorridas entre partidas e combinar descobertas via LAN.
- [x] **15.10** — Conectar trechos pela célula XYZ comum, separando níveis de altura diferentes.
- [x] **15.10** — Criar navegação pelas rotas conhecidas, destinos por clique e favoritos nomeados.
- [x] **15.10** — Permitir zoom pela roda do mouse, arrastar o mapa e alternar entre norte fixo e direção do carro.
- [x] **15.10** — Cadastrar esconderijos, oficinas e encontros e avisar ao se aproximar deles.
- [ ] **Validar** — Dois PCs em pistas diferentes, reinício, viadutos e destinos. Falta identificar automaticamente os locais oficiais sem cadastro.
- [x] **14.50** — Manter rastros e prever trajetórias em curvas com o vetor de velocidade e a taxa de mudança de direção. Avaliar aproximação em três dimensões.
- [ ] Distinguir veículos parados e melhorar os avisos de aproximação rápida e risco de colisão.
- [ ] Refinar indicadores acima e abaixo do jogador e filtros por categoria e amigos.
- [ ] Mostrar mapa de calor, cobertura das rotas conhecidas e regiões mais visitadas.
- [ ] Registrar maiores velocidades por estrada e melhores tempos por trecho.

## 6. Carreira 2.0

- [ ] Criar perfis de carreira independentes, patentes e progressão separada de policial e corredor.
- [ ] Adicionar árvore de conquistas, desafios secretos e missões diárias e semanais variadas.
- [ ] Criar temporadas, prestígio, títulos e emblemas.
- [ ] Permitir compra de personalizações com créditos exclusivos do mod.
- [ ] Manter ranking familiar e histórico permanente de rivalidade e sequência de vitórias.
- [ ] Consolidar por veículo e no total a quilometragem, o tempo de jogo e a velocidade máxima.
- [ ] Registrar perseguições, fugas e maior distância sem colisões.

## 7. Replay 2.0

- [ ] Gravar recordes automaticamente e organizar a biblioteca por nome, data e carro.
- [ ] Reproduzir trajetórias no mapa em câmera lenta e acelerada.
- [ ] Comparar dois fantasmas simultaneamente, inclusive de carros diferentes.
- [ ] Exibir gráficos de velocidade, pontos de frenagem, curvas lentas e comparação de aceleração.
- [ ] Mostrar diferença contínua de tempo entre parciais e destacar trechos de ganho ou perda.
- [ ] Exportar estatísticas em CSV e sincronizar recordes e voltas pela LAN.

## 8. Interface 4.0

Manter o HUD compacto e discreto. O jogador prefere evitar um velocímetro esportivo.

- [ ] Refinar menu lateral, ícones, animações e transparência adaptativa.
- [ ] Adicionar navegação por controle, pesquisa de configurações e favoritos.
- [ ] Ampliar temas, cores e prévia ao vivo. Vincular perfis visuais a jogadores.
- [ ] Adicionar alinhamento automático, redimensionamento individual e escala por resolução ao editor.
- [ ] Adaptar o HUD à situação e ocultá-lo durante carregamentos.
- [ ] Criar central de notificações, sons opcionais e tutorial inicial.
- [ ] Oferecer restauração, exportação e importação de perfis.

## 9. Desempenho e estabilidade

- [ ] Medir tempo por módulo, FPS, memória e CPU em percursos comparáveis. Incluir HUD visível, `F1` e uma sessão sem a DLL. `F1` mantém o mod carregado.
- [ ] Identificar operações demoradas e comparar com quedas de FPS no mesmo instante.
- [ ] Reutilizar dados válidos dos veículos, eliminar leituras repetidas e ajustar a frequência ao cenário.
- [ ] Suspender módulos inativos, otimizar o radar e oferecer modo de baixo consumo.
- [ ] Detectar dados antigos e recuperar módulos após falhas.
- [ ] Limitar o tamanho dos logs e alternar arquivos automaticamente.
- [ ] Ampliar os testes de recuperação de configurações e migração automática entre versões.
- [x] Salvar conquistas importantes imediatamente. **Já implementado** — `club::Flush` recebe `force` no mesmo quadro em que surge mensagem de conquista (`season.message`) ou melhor tempo (`reward || best` em `ui/arcade_panel.h:145`), contornando o intervalo periódico de 15 s. Verificado em 19/12.
- [ ] Oferecer diagnóstico avançado com gráficos e relatório ao encerrar o jogo.

## 10. Central de telemetria

Proposta de painel opcional. Os números abaixo são exemplos de apresentação fictícios.

| Grupo | Exemplos de exibição |
| --- | --- |
| Motor | 287 km/h · 7.420 RPM · 6ª marcha |
| Reservas | Nitro 78% · consumo 12%/s · vida 94% |
| Movimento | Aceleração 0,82 g · força lateral 1,14 g · drift 24° · voo 0,84 s |
| Percurso | 12,7 km · 0–100 km/h em 3,21 s · 0–200 km/h em 8,65 s · 100–0 km/h em 32,4 m |

- [x] **14.50** — Reunir os instrumentos em `Arcade → Telemetria`, com unidades, estimativas, indicação de indisponibilidade e HUD opcional.
- [x] Cronometrar 0–100, 0–200 e 100–200 km/h (sessão do veículo; já existia antes da 15.20).
- [x] **Fase A da 15.30 (19/12)** — Frenagem 100→~0 no painel da sessão: integração começa no cruzamento exato dos 100 km/h e guarda a parada mais curta até ~3 km/h; reacelear, trocar de carro ou perder o sinal aborta a medição, e paradas abaixo de 10 m (típicas de colisão) são descartadas. Recordes por modelo persistidos em `%LOCALAPPDATA%\RivalsMod\interface.dat.recordes` (0-100, 0-200, 100-200, frenagem, velocidade máxima; chave é o nome do modelo, com recuperação `.bak` como os demais arquivos) e exibidos em "Recordes salvos" com botão para apagar os do modelo. Compilado e testado localmente; confirmação em pista pendente.

## 11. Telemetria avançada 15.20 (em andamento)

Aprovada pelo jogador em 17/12 a partir de `nfs14estudos\MOD_MENU_OFFSETS_REFERENCE.md` (offsets validados por análise estática, ainda sem confirmação em runtime). Ponto de restauração `base_15_10` disponível para reversão. Escopo aprovado:

**Melhorias em recursos existentes:**
- [x] **HP por papel (18/12; revisado 19/12)** — vtables de saúde por papel (Racer 0x15415D0, Cop 0x154F250, Traffic 0x1568420) aceitas como fonte de +0x20/+0x24 além da genérica 0x1566E80; máximo continua vindo da instância (+0x24). **Revisão 19/12:** o veículo de corrida tem o genérico E o do papel; contar os dois invalidava a fonte inteira (falha sentida em pista). Agora o genérico validado em pista tem preferência e o do papel só entra como fallback quando não existe genérico.
- [x] **Nitro com números reais (18/12)** — quantidade +0x2F0, consumo +0x2E8, recarga +0x2EC, estado +0x2E0 e capacidade pela config (Config+0x18) com portões de faixa e revalidação; exibição já normalizada pela capacidade. Leitura restrita ao veículo selecionado.
- [ ] **Perfil do veículo** — RaceVehicleNameId +0x138 **implementado (18/12; revisado 19/12)** na cadeia já validada (vtable 0x15F2470, lido de Q[V+0x30]), agora apenas para o veículo selecionado (custo por quadro nos oponentes); VehicleBaseHeat +0x28 **pendente de cadeia**: RaceVehicleReference (0x1FF46D8) declara VehicleInfo em +0x18 com tipo não resolvido e não há vínculo documentado da entidade até ele. Não fabricado.
- [ ] **Câmera: reconstruir VP quando dirty — REMOVIDA na revisão de 19/12.** A reconstrução com apenas FOV/aspecto produziu projeção errada em pista; CAMERA_NEXT_20261212.md (linhas 69, 137 e 161-163) mostra que o builder 0x5A0530 consome também os pares Q+0x40/0x48, Q+0x80/0x84 e o sinal de clip-W Q+0x89, com meia-altura e deslocamento vertical no ramo perspectiva, e que "apenas FOV/aspecto não preserva todas as opções" — FOV horizontal/vertical não demonstrado e +0x74 é aspecto de referência, não o do viewport. O comportamento da câmera voltou ao da 15.10 (amostra dirty descartada). Reconstrução fiel exige portar o caminho completo do builder.

**Recursos novos:**
- [x] **Painel "Poderes equipados" (18/12; revisado 19/12)** — coleção W+0x2B8..0x2C0 (até 4; WORLD_NEXT:135-139), por arma: vptr 0x1571330, Data=[arma+0x30] **com portão da vtable Data 0x16072F8 (adicionado na revisão; antes o nome podia vir de objeto errado)**, ShortStringId Data+0x80, nível arma+0x328, slot arma+0x6E8 e cache de cooldown arma+0x6F8 agora opcional — não invalida a identidade da arma e não é cronômetro atual (POWER_FOLLOWUP:10,17). Exibido como configuração; contador vivo permanece não resolvido.
- [ ] **Perseguição/fuga real — pendente de instância viva.** Os getters (0x8AB230, 0x993200) são `lea rax,[rip+X]; ret` e apontam apenas para o ClassInfo (0x1FAFFF0 / 0x1FC2600), não para slot de instância; WORLD_NEXT veda transplantar as listas do ESP para GameModeEntity. Próximo passo: investigar em jogo aberto com as ferramentas de leitura (monitor/scan) antes de qualquer leitura. A heurística atual (proximidade + velocidade) permanece como fallback.
- [ ] **Checkpoints do jogo — pendente de instância ativa** (mesma razão; exibir somente quando localizável). Config conhecida: CurrentCheckpointIndex +0x18, Upcoming +0x20, Following +0x30.
- [x] **HUD "como ganho nitro" (18/12)** — Buildup=[S+0x2C0] (vtable 0x14CD0E8): HighSpeedThreshold +0x4C comparado à velocidade (mesmo cálculo do jogo) e pesos por fonte (drift +0x18, draft +0x1C, rasante +0x20/+0x24, takedown +0x60, CollisionDisableTime +0x48) na página Veículo e no HUD de instrumentos do Arcade. Nota da revisão 19/12: os links S+0x2B8/+0x2C0 não constam nos relatórios de estudos (a rota documentada são os getters 0x130E220/0x130E210); seguem validados por vtable em runtime — se o link estiver errado, o painel fica oculto, não errado.
- [x] **Diagnóstico de câmera (18/12)** — FOV +0x64, near +0x6C, far +0x70, aspect +0x74 do bloco de vista, lidos com portões (near<far, finitos); sem marca de "VP reconstruída" após a revisão.
- [x] **Velocidade em mph opcional (18/12)** — fator 2.237 da constante do jogo, alternável por caixa de seleção ao lado da velocidade física.

**Auditoria de 19/12:** comparação completa dos offsets da 15.10 com a pasta `nfs14estudos` (SHA do NFS14.exe idêntico `CF186CD4…`; catálogo byte-idêntico `50BE6E82…`; zero divergências nos ~30 offsets cobertos; os demais são pesquisa própria sem contradição). Conclusão: a base 15.10 está correta; as falhas em pista da 15.20 estavam nas rotas novas, corrigidas nesta revisão.

**Validações que exigem o jogo aberto (confirmar antes de oficializar):**
- [ ] Velocímetro físico × painel do jogo (magnitude 3D inclui subidas).
- [ ] Barra de nitro: +0x510 (UI) e +0x2F0 (quantidade) contra a barra visual; capacidade real da config.
- [ ] HP por papel para polícia e tráfego; "destruído" só com zero persistente.
- [ ] Nomes e heat por modelo não nulos em pista.
- [ ] Coleção de armas viva (W+0x2B8, 16 bytes + refs).

**Investigação futura (fora da 15.20):** munição viva (this não resolvido), timer de fuga atual, heat/perseguidores ao vivo, ESP com VP própria (ramo oblíquo não portado), checkpoints ao vivo, medidor de buildup por fonte, enums de estado NOS e slots, FOV h/v, postos de reparo, hook de telemetria do jogo. Modificadores de gameplay (god mode, munição infinita, cooldown zero) foram listados mas NÃO fazem parte da 15.20 — risco alto de escrita no estado do jogo.

## Validação em pista e continuidade

| Evidência | Registro em 14/12/2026 |
| --- | --- |
| Simulação e testes locais | A 14.00 passou nos testes de sessão, corrida, entrada e renderização. Seis pilotos foram simulados no mesmo computador. Detalhes na [memória](MEMORIA.md). |
| Log de partida | A 14.00 iniciou o serviço às 17:29:52 e descarregou a DLL às 17:34:33. Das 56 amostras de leitura de veículos registradas, 17 chegaram a 50 ms ou mais e o máximo foi 229,1 ms. O tempo de leitura isolado não mede o impacto no FPS. |
| Relato do jogador | Última confirmação individual sem travamentos na 13.27. Última conexão entre PCs confirmada na 13.23. Falta o retorno do jogador sobre a 14.00. |

- [ ] **Solo** — Conferir `Insert`, mouse, `F1`, `M`, notificações e persistência após reiniciar. Observar se `M` também aciona o mapa original.
- [ ] **Dois carros** — Conferir RPM, marcha, ré, neutro, nitro, dano e reparo comparando com o painel do jogo.
- [ ] **Dois PCs** — Este PC já tem a 15.10; falta instalar no segundo PC. Seguir o [guia](GUIA_14.md) para testar descoberta, entrada, equipes, pronto, contagem e Caçada. Conferir câmera, fantasma, reconexão e placar nos dois lados.
- [ ] **Duas rodadas** — Testar envio de percurso, parciais, classificação e perda de sinal. Anotar o que ocorreu em cada PC.

Ao avançar, marcar apenas o escopo concluído e registrar a versão, a data, a evidência disponível e a próxima pendência. Manter a instalação, os backups e o histórico de testes em [MEMORIA.md](MEMORIA.md).

| Data | Versão | Mudança | Verificação | Próximo passo sugerido |
| --- | --- | --- | --- | --- |
| 14/12/2026 | 14.00 | Criação desta lista e vínculo com a memória | Conferência documental e hash da DLL instalada | Validar XYZ e testar a sala entre dois PCs |
| 15/12/2026 | 14.50 | Física XYZ, drift, ré, voo estimado, painel e radar em curvas | Testes locais, 125 amostras anteriores e versão remota conferida | Comparar com o painel em dois carros |
| 15/12/2026 | 14.60 | Sala por IP e descoberta, Duelo integrado, câmera e fantasma | Testes UDP locais, HUD simulado, ZIP, hashes instalados e 20 exportações conferidos | Atualizar o PC do pai e repetir o teste dos prints nos dois PCs |
| 15/12/2026 | 14.60 | Projeto de desenvolvimento privado e ZIP de instalação | Cópia limpa compilada fora do jogo, testes C++, HUD, entrada, câmera e empacotamento aprovados | Validar o fantasma em dois PCs reais |
| 15/12/2026 | 15.00 | LAN 4.0, fantasma, efeitos, reconexão e liga | Build x64, UDP local, WARP, câmera, entrada, liga, 20 exportações, ZIP e hashes aprovados | Conferir em dois PCs reais e seguir para a etapa 2 |
| 15/12/2026 | 15.10 | Etapa 2, mapa persistente, LAN, favoritos e rotas | Build x64, UDP local, WARP, mouse, recuperação, exportações e ZIP aprovados | Testar em pista e retomar pela etapa 3 |
| 16/12/2026 | 15.10 | Documento atualizado para refletir a instalação local da 15.10; validação em pista e segundo PC seguem pendentes | Conferência documental; ponto de restauração base 15.10 e Git local criados (commit 00cb575) | Instalar no segundo PC e validar em pista |
