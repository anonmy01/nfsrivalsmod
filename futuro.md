# RIVALSMOD — Futuro do projeto

> Planejamento experimental | Base estável: 15.30 | Status: planejamento aprovado

[Voltar ao README](README.md) · [Guia de pista](Mod%20menu/GUIA_14.md) · [Histórico técnico](Mod%20menu/PROGRESSO.md)

## Visão

Expandir o RivalsMod para uma experiência multiplayer LAN completa, preservando a independência da LAN clássica, a estabilidade e a progressão existente. A prioridade de pesquisa é obter veículos nativos e colisões reais, sem prometer compatibilidade ainda não demonstrada.

## Navegação

- [Roadmap](#roadmap)
- [Native LAN](#native-lan)
- [50 melhorias](#50-melhorias)
- [Expansões](#expansões)
- [Testes e regras](#testes-e-regras)

## Roadmap

| Versão proposta | Atualização | Escopo |
|---|---|---|
| 15.40 | Stability & Network Diagnostics | Validar 15.30 em dois PCs, FPS, leituras, recuperação de configurações, portas, firewall e logs |
| 15.50 | Advanced Lobby | Perfis locais, salas, administração e histórico |
| 15.60 | Session Recovery | Reconexão e migração de host |
| 15.70 | Shared Statistics | Rankings, Speedwalls e estatísticas |
| 15.80 | Native LAN Research | Blaze, Fire2, TDF, DirtySDK e compatibilidade |
| 15.90 | Native LAN Alpha | Prova de conceito entre dois PCs, condicionada à pesquisa |
| 16.00 | LAN 5.0 | Consolidar somente recursos validados; Native LAN opcional se viável |
| 16.50 | Interface 4.0 | Redesign, HUD e gerenciamento de servidores |
| 17.00 | Telemetry Evolution | Telemetria avançada e registros |
| 17.50 | World & Radar 5.0 | Mapa, exploração e radar |
| 18.00 | Arcade Expansion | 20 modalidades propostas |
| 18.50 | Career 2.0 | Progressão e perfis |
| 19.00 | Replay 2.0 | Gravações e comparação |
| 19.50 | Competitive Edition | Competições e campeonatos |
| 20.00 | Next Generation | Arquitetura, testes, distribuição e estabilidade |

A numeração concilia os roadmaps discutidos; pode mudar após aprovação. Pesquisa nativa começa em paralelo desde 15.40. Nenhuma versão futura tem lançamento garantido.

## Native LAN

### Objetivo

Dois a seis computadores em rede local, com modelos originais, colisões, danos e efeitos nativos. Investigar funcionamento sem internet e sem launcher manual, respeitando requisitos de licenciamento e autenticação. Não presumir que uma identidade local substitui a conta exigida pelo cliente.

### Arquitetura

```mermaid
flowchart TD
 A[RivalsMod] --> B[Classic LAN: UDP próprio]
 A --> C[Native LAN experimental]
 C --> D[Servidor local compatível]
 D --> E[Sessão original do jogo]
 E --> F[DirtySDK e Frostbite]
 F --> G[Entidades e física nativas: validar]
```

A LAN atual transmite telemetria e desenha fantasmas ImGui; não cria entidades físicas. O TurboRivals implementa serviços de sessão, não a física da Frostbite. O código aberto não comprova funcionamento sem conta EA. O Frostbite Mod Loader pode auxiliar na investigação de recursos, mas sua versão e capacidades precisam ser verificadas.

### Caminhos

| Caminho | Dificuldade | Condição |
|---|---:|---|
| Integrar servidor TurboRivals como processo auxiliar | 7/10 | Compatibilidade e licença |
| Integrar sessão nativa ao menu | 9/10 | Cliente inicializa multiplayer legitimamente |
| Controlar entidades físicas próprias via DLL | 10/10 | Pesquisa de entidades, autoridade e física |
| Recriar multiplayer completo | 10/10 | Último recurso, alto risco |

### Fontes técnicas

- [TurboRivals](https://github.com/Turbotoster7/TurboRivals) — verificar licença MIT e preservar avisos de copyright ao reutilizar código.
- [lobby.py](https://github.com/Turbotoster7/TurboRivals/blob/main/proto-lab/lobby.py): sessões, vagas, matchmaking, migração.
- [blaze.py](https://github.com/Turbotoster7/TurboRivals/blob/main/proto-lab/blaze.py): Fire2, TDF e mensagens de sessão.
- [player_store.py](https://github.com/Turbotoster7/TurboRivals/blob/main/proto-lab/player_store.py): estatísticas persistentes.
- [ea_identity.py](https://github.com/Turbotoster7/TurboRivals/blob/main/proto-lab/ea_identity.py): identidade e associação de saves; IDs sintéticos podem causar perda aparente de progresso.
- [commands.py](https://github.com/Turbotoster7/TurboRivals/blob/main/launcher/commands.py): processos, portas, adaptadores, firewall e diagnóstico.
- [Testes](https://github.com/Turbotoster7/TurboRivals/tree/main/tests) e [protocolo](https://github.com/Turbotoster7/TurboRivals/blob/main/docs/protocol.md).

### Plano de investigação

1. Auditar dependências e licença; identificar versão do mod loader.
2. Registrar hash SHA-256 e versão do NFS14.exe; verificar disponibilidade dos componentes de rede sem alterar a DLL estável.
3. Testar servidor e sessão em ambiente autorizado, primeiro sem RivalsMod; verificar requisitos de conta e persistência.
4. Validar dois PCs, modelos reais, colisões frontais/laterais, danos, troca de carro, garagem e perseguições.
5. Testar coexistência com dxgi.dll, radar, telemetria e campeonatos; manter fantasmas como alternativa.
6. Investigar desconexão, migração, trânsito, seis jogadores e operação sem internet.
7. Integrar interface somente após prova de conceito; Python auxiliar inicialmente, C++ posteriormente se necessário.

## 50 melhorias

Notas de dificuldade estimadas: 1–3 fácil; 4–6 moderada; 7–8 difícil; 9–10 extrema. São propostas, não funcionalidades implementadas. Direto = lógica reutilizável; adaptar = portar conceitos Python para C++; melhorar = recurso parcial existente; integrar = componente nativo; pesquisar/condicional = viabilidade não confirmada.

### Conexão e infraestrutura

| # | Recurso | Dificuldade | Abordagem |
|---:|---|---:|---|
| 1 | Portas ocupadas | 2/10 | Direto |
| 2 | Adaptadores de rede | 2/10 | Direto |
| 3 | Diagnóstico de conexão | 3/10 | Direto |
| 4 | Firewall assistido | 4/10 | Direto |
| 5 | Histórico de servidores | 2/10 | Direto |
| 6 | Teste do host | 3/10 | Direto |
| 7 | VPN | 4/10 | Adaptar |
| 8 | Logs de conexão | 3/10 | Direto |
| 9 | Servidor auxiliar | 5/10 | Adaptar |
| 10 | Diagnóstico de desconexão | 4/10 | Adaptar |

### Salas e jogadores

| # | Recurso | Dificuldade | Abordagem |
|---:|---|---:|---|
| 11 | ID permanente | 4/10 | Adaptar |
| 12 | Avatar | 3/10 | Adaptar |
| 13 | Lista de jogadores | 2/10 | Melhorar |
| 14 | Histórico de entradas e saídas | 3/10 | Direto |
| 15 | Múltiplas salas | 6/10 | Adaptar |
| 16 | Matchmaking | 6/10 | Adaptar |
| 17 | Controle de vagas | 5/10 | Adaptar |
| 18 | Administradores | 5/10 | Adaptar |
| 19 | Migração de host | 8/10 | Adaptar |
| 20 | Recuperação de sessão | 7/10 | Melhorar |

### Estatísticas

| # | Recurso | Dificuldade | Abordagem |
|---:|---|---:|---|
| 21 | Estatísticas individuais | 4/10 | Adaptar |
| 22 | Backup de progresso | 3/10 | Melhorar |
| 23 | Ranking persistente | 5/10 | Adaptar |
| 24 | Speedwalls | 6/10 | Adaptar |
| 25 | Recomendação de rivais | 6/10 | Adaptar |
| 26 | Desempenho por carro | 5/10 | Adaptar |
| 27 | Estatísticas por evento | 4/10 | Adaptar |
| 28 | Recuperação após falha | 5/10 | Adaptar |

### Segurança e testes

| # | Recurso | Dificuldade | Abordagem |
|---:|---|---:|---|
| 29 | Validação de mensagens | 5/10 | Melhorar |
| 30 | Evitar vaga duplicada | 5/10 | Adaptar |
| 31 | Proteção de sessão | 7/10 | Adaptar |
| 32 | Testes de matchmaking | 5/10 | Adaptar |
| 33 | Clientes simulados | 6/10 | Adaptar |
| 34 | Testes de reconexão | 5/10 | Melhorar |
| 35 | Logs com dados sensíveis ocultos | 4/10 | Adaptar |

### Multiplayer nativo

| # | Recurso | Dificuldade | Abordagem |
|---:|---|---:|---|
| 36 | Servidor Blaze | 7/10 | Integrar |
| 37 | TDF | 6/10 | Integrar |
| 38 | Fire2 | 6/10 | Integrar |
| 39 | Sessões nativas | 8/10 | Integrar |
| 40 | Inicialização multiplayer | 9/10 | Pesquisar |
| 41 | P2P original | 9/10 | Pesquisar |
| 42 | Identidade exclusivamente local | 10/10 | Pesquisar |
| 43 | Modelos originais | 9/10 | Condicional |
| 44 | Colisões físicas | 9/10 | Condicional |
| 45 | Danos sincronizados | 9/10 | Condicional |
| 46 | Rodas e suspensão | 9/10 | Condicional |
| 47 | Nitro nativo | 8/10 | Condicional |
| 48 | Perseguições compartilhadas | 9/10 | Condicional |
| 49 | Trânsito compartilhado | 10/10 | Pesquisar |
| 50 | Eventos AllDrive | 9/10 | Condicional |

## Expansões

### Interface 4.0

Menu escuro profissional, identidade vermelha, barra lateral, ícones, animações suaves, temas, editor HUD com alinhamento e redimensionamento, três perfis existentes preservados, importação/exportação, notificações, busca, favoritos, controle, tutorial, sons opcionais e escala por resolução. Manter HUD compacto; evitar velocímetro esportivo exagerado. Seções Classic LAN e Native LAN claramente diferenciadas.

### Telemetry Evolution

Validar velocidade, marcha, RPM, nitro, freio, saúde e registros existentes. Investigar ré/neutro, rodas, contato, direção, acelerador, suspensão, superfície, danos, torque, potência, perseguição e checkpoints reais. Gráficos, comparação por carro, CSV, aceleração 0–100/0–200/100–200 e frenagem. Distinguir leituras reais, estimativas e indisponíveis. Não restaurar reconstrução incompleta da matriz de câmera.

### LAN 5.0 avançada

Senha, autenticação local, integridade de pacotes, limites de tráfego, serialização explícita, ping/perda por piloto, relógios, interpolação, silhuetas por classe, efeitos de nitro, nomes e transparência, espectador, compartilhamento de gravações e rotas. Preservar seis vagas, quatro modos existentes, reconexão de 15 segundos e mapas compartilhados; alterações de protocolo exigem testes e identificação de versão.

### World & Radar 5.0

Filtros, carros parados, alertas de aproximação, previsão de colisão, heatmap, cobertura descoberta, recordes por trecho, rotas melhores, regiões e nomes de estradas, estatísticas de exploração. Investigar GPS original, oficinas e esconderijos. Preservar mapa persistente, locais manuais e rotas existentes.

### Arcade Expansion — 20 modalidades

| Modalidade | Proposta |
|---|---|
| Bomba-relógio | Velocidade mínima crescente |
| Rei da velocidade | Tempo acima da meta |
| Polícia e ladrão | Alternância de papéis |
| Melhor de cinco | Cinco provas, pontuação acumulada |
| Precisão | Velocidade-alvo nos portões |
| Combo infinito | Encadear manobras |
| Maratona | Maior distância no tempo |
| Resistência | Voltas dentro do limite |
| Reação | Tempo de largada |
| Drift livre | Duração e ângulo |
| Saltos | Distância e tempo no ar |
| Radar de velocidade | Pontos por velocidade |
| Caça ao tesouro | Destinos ocultos |
| Cooperativo | Metas conjuntas |
| Direção perfeita | Distância sem danos |
| Comboio | Manter carros próximos |
| Eliminação | Eliminar último periodicamente |
| Dominação | Conquistar regiões |
| Desafio diário | Objetivos variados |
| Aleatório | Sortear carro, rota e modo |

### Career 2.0

Perfis independentes, progressão policial/corredor, patentes, árvore de conquistas, desafios secretos, missões semanais, temporadas, prestígio, títulos, emblemas, cosméticos do mod com créditos fictícios, rivalidades, estatísticas por carro, tempo jogado, perseguições e ranking local. Preservar XP e carreira atuais.

### Replay 2.0

Gravação automática de melhores resultados, biblioteca, reprodução no mapa, velocidade variável, comparação de dois fantasmas, gráficos de velocidade, pontos de frenagem, aceleração, diferença de tempo contínua, trechos de ganho/perda, exportação e sincronização LAN.

### Competitive Edition

Equipes, múltiplas voltas, classes de veículos, votação, revanche, convites, penalidades, biblioteca de rotas, campeonatos persistentes, temporadas, estatísticas individuais e torneios.

### Next Generation

Reorganizar módulos, reduzir dependências, simplificar alvos históricos CMake, módulos opcionais, builds automatizados, regressão, atualizador, GitHub Releases, instalador opcional, documentação, segurança e desempenho.

## Testes e regras

- Base 15.30 preservada; NFS14.exe 1.4.0.0 x64. Segundo PC ainda precisa validar a versão conforme histórico consultado.
- Aprovar escopo, criar backup e branch isolada, compilar Release x64, executar testes automatizados e validar individualmente.
- Testar em pista e em dois PCs; simulações não equivalem a testes reais. Medir FPS com F1 e sem DLL, CPU, memória, latência e perda de pacotes.
- Testar conexão, vagas simultâneas, pacotes inválidos, reconexão, migração, persistência, colisões e sessões prolongadas conforme escopo.
- Não remover recursos nem substituir DLL estável por experimental sem aprovação e backup. Evitar escritas desnecessárias na memória do jogo.
- Não tratar offsets não confirmados como válidos. Falhas devem desativar o recurso afetado com segurança.
- Preservar preferências, mapas, recordes, carreira e rivalidades; testar recuperação de backups.
- Não adicionar modificadores de gameplay não aprovados. Não expor serviços LAN à internet por padrão.
- Publicar somente após aprovação e validação; registrar alterações e limitações.

### Organização futura

Proposta: ROADMAP.md, CHANGELOG.md, CONTRIBUTING.md, docs/planejamento/, docs/testes/, docs/arquitetura/ e GitHub Issues com etiquetas de versão, prioridade, pesquisa, correção, recurso e desempenho. Preservar o histórico de PROGRESSO.md e MEMORIA.md; GUIA_14.md deve descrever recursos disponíveis, não promessas. Este documento centraliza o planejamento até aprovação dessas mudanças adicionais.

### Critério de sucesso da Native LAN

Dois PCs exibem os modelos originais, colidem e mantêm resultados físicos coerentes; troca de carro, danos e reconexão não corrompem progresso. Só depois expandir para seis jogadores. Caso a autenticação ou compatibilidade impeça o avanço, manter Classic LAN e registrar o bloqueio.

---

**Status:** planejamento aprovado. Nenhum recurso futuro está garantido; dificuldades são estimativas. Não houve compilação, teste em pista ou auditoria integral de todos os arquivos do TurboRivals nesta etapa.
