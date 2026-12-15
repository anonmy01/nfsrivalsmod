# RivalsMod — progresso e próximos passos

**15 de dezembro de 2026 · Versão instalada 15.00** · [Memória e histórico técnico](MEMORIA.md) · [Guia de pista](GUIA_14.md)

**Por onde retomar** — Ao receber “continuar”, avançar uma etapa e publicar a entrega no repositório privado. O teste em dois PCs da 15.00 segue pendente. A lista de ideias fora destas quatro etapas serve como contexto.

1. **LAN 4.0 · implementada** — Posição do fantasma, iluminação, rodas, manobras, reconexão e campeonato persistente. Falta validar em pista.
2. **Mapa inteligente · 15.10 compilada** — Estradas persistentes, sincronização LAN, destinos, rotas, locais de cadastro manual e zoom. Falta validar em pista e em dois PCs.
3. **Telemetria avançada · próxima** — Validar marcha, RPM e nitro, identificar perseguições, fugas, garagem, pausa e carregamento, aprimorar saltos e drift e conferir orientação completa.
4. **Interface 4.0** — Reformular o menu, personalizar temas, editar o HUD por arraste e criar central de notificações e painel de diagnóstico e desempenho.

| Etapa | Situação | Próxima evidência útil |
| --- | --- | --- |
| 14.00 · Clube | Instalada e publicada | Conferir a experiência em pista e a LAN em dois PCs |
| 14.50 · Física e telemetria | Instalada e publicada | Validar eixos, marcha, RPM e nitro em dois carros |
| 14.60 · LAN unificada | Substituída pela 15.00 | Backup local da DLL e do catálogo conferido |
| 15.00 · LAN 4.0 | Instalada neste PC | Conferir placa, manobras, reconexão e classificação em dois PCs |
| 15.10 · Mapa inteligente | Pacote pronto | Instalar nos dois PCs e validar persistência, LAN e navegação |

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
- [ ] Salvar conquistas importantes imediatamente. O intervalo periódico atual pode deixar até 15 segundos sem gravação.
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
- [ ] Cronometrar 0–100 e 0–200 km/h, medir distância de frenagem de 100 a 0 km/h e salvar recordes por carro.

## Validação em pista e continuidade

| Evidência | Registro em 14/12/2026 |
| --- | --- |
| Simulação e testes locais | A 14.00 passou nos testes de sessão, corrida, entrada e renderização. Seis pilotos foram simulados no mesmo computador. Detalhes na [memória](MEMORIA.md). |
| Log de partida | A 14.00 iniciou o serviço às 17:29:52 e descarregou a DLL às 17:34:33. Das 56 amostras de leitura de veículos registradas, 17 chegaram a 50 ms ou mais e o máximo foi 229,1 ms. O tempo de leitura isolado não mede o impacto no FPS. |
| Relato do jogador | Última confirmação individual sem travamentos na 13.27. Última conexão entre PCs confirmada na 13.23. Falta o retorno do jogador sobre a 14.00. |

- [ ] **Solo** — Conferir `Insert`, mouse, `F1`, `M`, notificações e persistência após reiniciar. Observar se `M` também aciona o mapa original.
- [ ] **Dois carros** — Conferir RPM, marcha, ré, neutro, nitro, dano e reparo comparando com o painel do jogo.
- [ ] **Dois PCs com a 15.00** — Seguir o [guia](GUIA_14.md) para testar descoberta, entrada, equipes, pronto, contagem e Caçada. Conferir câmera, fantasma, reconexão e placar nos dois lados.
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
