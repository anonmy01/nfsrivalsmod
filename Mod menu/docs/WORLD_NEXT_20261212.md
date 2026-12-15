# World next — investigação offline x64, 12/12/2026

Resultado: metadados concretos para configuração dos poderes, slots e nomes/modelos de veículos; âncoras nominais para perseguicão, poderes e checkpoints. Não foi obtido contador atual de captura/cooldown nem instância de posto/reparo. Nenhum processo foi aberto ou iniciado. DLLs, saves, configurações e código de produção existentes foram preservados; somente arquivos novos `world_next_*` e este relatório foram criados.

Alvo: `NFS14.exe`, SHA-256 `CF186CD4D3CC0A6A2626CB2DB3983689A63F7E0EAC4FE014C58141F7F6796839`, ImageBase preferencial `0x140000000`, SizeOfImage `0x20BE000`. Endereços de código/metadados abaixo são **RVA**; `+offset` é relativo ao tipo indicado. VA preferencial não é endereço observado em execução.

Skill `reverse-engineer-anything` aplicada como metodologia. Conforme instrução recebida, REA ausente não foi instalado/configurado. Fontes são parser PE/SHA e dumpbin locais reutilizados de `tools/probe_esp_20261211.py`; não são REA Evidence IDs.

## Evidência e reprodução

- `world_next_inventory_20261212.json/.txt`: 426 candidatos de descritor, 1.743 campos e 916 strings focadas; inclui infraestrutura compartilhada que não deve ser automaticamente atribuída ao gameplay de Rivals.
- **Usar `world_next_focus_verified_20261212.json/.txt` para structs**: segunda passagem com 368 descritores, 154 strings focadas, 19 desmontagens, zero erros de parsing de campos. JSON guarda bytes, RVA, FO, cadeias de tipo, comandos e saída dumpbin.
- `world_next_witnesses_20261212.json`: conferência independente de **6.308 registros de localização/bytes** dos dois inventários finais contra o PE; quatro testemunhas adicionais. As três saídas de ferramentas concluíram com sucesso.
- `world_next_focus_20261212.json/.txt` é a primeira passagem preservada: usou hipótese incorreta de array de campos de struct em +0x20 e registrou 11 erros. **Superado pelo arquivo `_verified_`**; não usar seus campos de struct. A correção observada é +0x28, não +0x20.
- Scripts novos: `tools/world_next_inventory_20261212.py`, `world_next_focus_20261212.py`, `world_next_witnesses_20261212.py`. Recusam sobrescrever saídas; para reproduzir, escolher nomes de saída novos antes de executar. O inventário amplo levou mais de um minuto; não envolve runtime.

Descritor de classe flags `0x35`: nome +0, tamanho u16 +0xA, alinhamento +0x18, quantidade de campos u8 +0x19, fábrica +0x28, array de campos +0x30. Struct flags `0x29`: mesmos tamanho/count, array de campos **+0x28**. Campo stride 0x18: nome +0, flags u16 +8, offset u16 +0xA, ponteiro de informação de tipo +0x10. Este formato é observação dos registros decodificados, não promessa de cobrir todos os formatos.

Parte dos ponteiros de tipo aponta para região virtual `.data` sem backing de arquivo ou informação ainda não inicializada em disco. `type.name=null` significa não resolvido offline; não é tipo `void`, tamanho zero nem autorização para presumir ponteiro/array. Campos Float32/Uint32/CString citados têm resolução explícita.

## Poderes e cooldown: parâmetros comprovados, estado atual pendente

`UpgradableVehicleWeaponProperties`: struct descritor **0x2005750**, tamanho **0x58**, 13 campos; array de campos **0x20862E0**. Proveniência: JSON `_verified_`, `descriptors[name=UpgradableVehicleWeaponProperties]`.

| Campo | Tipo | Offset no struct | RVA registro de campo |
|---|---|---:|---:|
| BuildupTime | Float32 | +0x0 | 0x20862E0 |
| BurnoffTime | Float32 | +0x4 | 0x20862F8 |
| CooldownTime | Float32 | +0x8 | 0x2086310 |
| TimeUntilMaxCharge | Float32 | +0xC | 0x2086328 |
| MinCharge | Float32 | +0x10 | 0x2086340 |
| ReplenishTime | Float32 | +0x14 | 0x2086358 |
| ReplenishAmount | Uint32 | +0x18 | 0x2086370 |
| StartingAmmo | Uint32 | +0x1C | 0x2086388 |
| MaxAmmo | Uint32 | +0x20 | 0x20863A0 |

São propriedades de upgrade/configuração, não ammo atual nem cronômetro decrescente. Os campos restantes referenciam efeitos/projétil e dano configurado; tipos compostos não resolvidos ficam explícitos no JSON.

`VehicleWeaponEntityData`: descritor **0x2005A18**, tamanho **0xB0**; `ShortStringId` CString +0x80 (registro 0x2086090), `ExternalPreventFiringCooldownTime` Float32 **+0x94** (0x20860D8), `UpgradeLevels` +0x98 (0x20860F0, tipo não resolvido), `HoldAndRelease` Boolean +0xA4, `ExternalPreventFiring` Boolean +0xA5. Factory **0xAB71A0** aloca 0xB0 e chama **0x137EFF0**. Em **0x137F02C**, `mov dword[rbx+94h],40A00000h` inicializa **5.0**; vtable Data **0x16072F8** é instalada em 0x137F000/007. Fontes: `_verified_` factory e `_witnesses_` ctor. Este valor padrão não prova duração efetiva de cada poder em jogo.

`VehicleWeaponSystemConfiguration`: struct **0x20056F0**, tamanho 0x40, `Top +0`, `Right +0x10`, `Bottom +0x20`, `Left +0x30` (registros 0x2085FD0/5FE8/6000/6018). `RaceVehicleWeaponSlot`: struct **0x2005720**, tamanho 0x10; `Blueprint +0` (tipo não resolvido, 0x2086150), `UpgradeLevel` Uint32 +8 (0x2086168), `AutoFire` Boolean +0xC (0x2086180). A coincidência de stride/tamanho sustenta a receita candidata de slots, mas os tipos das referências devem ser resolvidos antes de dereferenciar Blueprint.

Receita de vínculo, ainda por fechar: veículo nominalmente validado → componente `ClientVehicleWeaponSystemComponent` no container já documentado → identificar quais membros referenciam slots/armas → validar `ClientVehicleWeaponEntity` por getType → identificar sua referência Data → validar vtable Data 0x16072F8 → percorrer `UpgradeLevels` somente após resolver representação/count. Não somar +0x94 ou +8 diretamente ao veículo/componente atual. O presente trabalho fornece âncoras e parâmetros; **não comprovou os offsets intermediários nem contador atual**.

## Nomes/modelos: descritores e referência de asset

`RaceVehicleEntityData`: descritor **0x1FF4A20**, tamanho **0x150**, Data vtable **0x15F2470**, getter **0x1368960**, ClassInfo **0x1FF5090**.

| Campo | Tipo declarado | Offset Data | RVA registro |
|---|---|---:|---:|
| ControllableType | CString | +0xC0 | 0x207D670 |
| VehicleBundleHash | não resolvido | +0xC8 | 0x207D688 |
| Mesh / CockpitMesh / WreckedMesh | não resolvido | +0xD0 / D8 / E0 | 0x207D6A0 / 6B8 / 6D0 |
| NameSid | CString | +0xF0 | 0x207D718 |
| RaceVehicleName | CString | +0x130 | 0x207D7D8 |
| RaceVehicleNameId | CString | +0x138 | 0x207D7F0 |

Factory **0xA8A7E0** aloca 0x150 e chama ctor **0x13668D0**. Em 0x13668F6/FD instala vtable Data; em **0x1366942**, **0x136698B**, **0x1366992** grava o mesmo ponteiro padrão nos três campos de nome (+F0/+130/+138). Isso corrobora armazenamento qword/CString, mas não recupera nome real de carro: defaults não são assets carregados. Mesh é referência candidata a modelo visual; não foi resolvido asset/LOD/modelo comercial.

`RaceVehicleInfo`: struct **0x1FF45D8**, tamanho **0x38**, `VehicleName` CString +0 (registro **0x207DC30**), `RaceVehicleNameId` CString +8 (**0x207DC48**), `VehicleBaseHeat` Uint32 +0x28 (0x207DC90), `RideHeight` Float32 +0x2C (0x207DCA8). `RaceVehicleReference` descritor **0x1FF46D8**, tamanho 0x90, declara `VehicleInfo +0x18` (registro **0x207D920**, tipo ainda não resolvido). Não assumir que VehicleInfo seja ponteiro, struct embutido ou array apenas pelo nome.

Receita concreta para continuar: identificar o Data nominal a partir de uma entidade validada; procurar o consumidor da referência Data no código específico do veículo e comprovar seu offset. O histórico já mostra `0x7BF950` lendo `[arg+0x30]+0xC8`, porém isso sozinho não prova que +0x30 seja RaceVehicleEntityData nessa instância. **D=[vehicle+0x30] é hipótese de vínculo, não offset publicado como confirmado.** Só depois de `D.vptr=M+0x15F2470` ou cadeia nominal equivalente, capturar as três CStrings com limite de comprimento; preservar IDs de localização separadamente do texto exibido. Resolver Mesh/hash via recurso externo requer outra etapa; strings de marcas em disco não são inventário dos veículos ativos.

## Perseguição/captura e checkpoints

Âncoras abaixo têm registro nominal e getters LEA/RET conferidos por dumpbin em `_verified_`. `Tabela→getter` é ponteiro em disco; sem store de construtor específico, chamá-la de **tabela candidata**, não vptr primário de toda instância/derivação.

| Tipo | Descritor | ClassInfo | Getter | Tabela candidata |
|---|---:|---:|---:|---:|
| ClientPursuitGameModeEntity | 0x1FAFBA0 | 0x1FAFFF0 | 0x8AB230 | 0x155DD20 |
| ClientVehicleWeaponSystemComponent | 0x1FA1418 | 0x1FA1730 | 0x778ED0 | 0x1521E50 |
| ClientVehicleWeaponEntity | 0x1FB53F8 | 0x1FB5930 | 0x8FC3C0 | 0x1571330 |
| ClientRaceVehicleCustomizationComponent | 0x1FB2BC8 | 0x1FB2EA0 | 0x8D4150 | 0x1566480 |
| ClientUICheckpointPointOfInterestProviderEntity | 0x1FC1B98 | 0x1FC2600 | 0x993200 | 0x15A0DB0 |

`PursuitGameModeEntityData` **0x200B260**, tamanho 0x90: `IntroStateSequence +0x80` (0x2087E70), `KilledSequence +0x88` (0x2087E88), tipos não resolvidos. Factory **0xABF960** instala vtable **0x160C408** e zera os dois campos. Isso não é estado atual de perseguição. Launcher Data **0x200B148** declara `PursuitStartRange` Float32 +0x38 (0x2087D70), `CriticalPursuitRadius` +0x3C (0x2087D88), `MaxRelativeSpeed` +0x40 (0x2087DA0).

`EscapeGameModeEntityData` **0x1FFD890**, tamanho 0xA0: `CriticalPursuitRadius` Float32 +0x80 (0x2082AF0), `EscapeTimer` Float32 **+0x84** (0x2082B08), duas sequências +0x88/+0x90. Esse timer pertence ao Data declarado; **não demonstrado como tempo restante atual**. `ClientEscapeGameModeEntity` existe nominalmente, descritor 0x1FBAE40, tamanho 0x630, sem campos refletidos nesta extração.

`CheckpointRaceBehaviorEntityData` **0x1F9D650**, tamanho 0x50: `CurrentCheckpointIndex` Uint32 **+0x18** (0x2070FF0), `UpcomingCheckpoint` Vec3 **+0x20** (0x2071008), `FollowingCheckpoint` Vec3 **+0x30** (0x2071020). Preservar a distinção Data/instância mesmo com nomes aparentemente dinâmicos; não identificada instância ativa nem ligação ao modo atual. `CheckpointRaceBehaviorEntity` nominal **0x1FA4CE0**, tamanho 0x400. Provider UI serve como âncora alternativa de consumidor, não prova de trigger físico.

Correção importante ao histórico: `SessionStatsEntityData::BustScore +0x8C`, registro **0x2084598**, resolve como **Int32** nesta extração. A escrita qword de zero junto de `CurrentSpeed +0x88` não transforma BustScore em Float32. A descrição anterior em `ATRIBUTOS_BINARIO_2026-12-10.md:124` generalizou os dois como Float32; usar a resolução individual de tipo. `BustScore` estatístico também não comprova medidor atual de captura.

Receita para perseguicão: partir do ClassInfo nominal 0x1FAFFF0, seguir consumidores/constructores do tipo e provar referência ao jogador/veículo antes de interpretar membros. A receita histórica de lista por contexto (`ESP_ENTIDADES_CONTINUACAO_2026-12-11.md`) foi comprovada para ClientRaceVehicleEntity; **não transplantar node-0x40 ou heads +0x60 automaticamente para GameModeEntity**. Usar getters/tabelas acima para classificar candidatos posteriormente; falta estado enum, ownership e consumidores de transições captura/fuga.

## Postos/reparo: negativo delimitado

A busca ASCII terminada em NUL no PE incluiu Repair, Refuel, GasStation, Petrol, FuelStation, ServiceStation, Resupply, PitStop, SafeHouse e Hideout. Há ícones/UI como `UIHudIcon_Repair` (string RVA **0x1494810**), sem vínculo de tipo/entidade de estação demonstrado. A presença desses nomes não estabelece reparo funcional e sua ausência em descritores não demonstra ausência de postos: lógica e instâncias podem estar em assets externos ou entidades genéricas. Nenhum offset de posto foi fabricado. Próximo vínculo útil: resolver asset/blueprint de um ponto conhecido → sua identidade de entidade/trigger → consumidor do evento, antes de extrair posição/estado. Não expandida análise de health/consumo nem câmera.

## Reuso histórico e pendências

`ESP_COMPONENT_LINK_FOCUS_2026-12-11.md` e `logs/enemy_classification_research.md` sustentam container candidato do veículo: P=[V+0x38], count=u8[P+8], entrada=P+0x10+0x10*i, tipo=u16[entrada], componente=[entrada+8]. ClassInfo+0x28/+0x2A são limites inicializados em runtime, não IDs em disco para congelar. Aplicar ao vínculo de poderes/customização exige validação nominal específica; não pressupõe que toda arma seja componente direto desse container.

Questões respondidas parcialmente: parâmetros de cooldown/recarga, slots, nomes/IDs/modelos de asset, perseguicão/captura e checkpoints. Não resolvidos: estado atual, autoridade cliente/servidor, contador atual, instâncias ativas/ownership, vínculo Data definitivo, nomes localizados carregados, mesh comercial e entidades de postos. Nenhuma cadeia operacional de runtime é alegada nesta entrega. Dumpbin pode incluir funções leaf vizinhas e recorte terminar no meio de instrução; conclusões limitadas aos blocos/instruções explicitamente citados, nunca aos bytes finais truncados.

## Continuação operacional — captura histórica e vínculo Data/modelos

Esta seção atualiza o estado anterior: **o armazenamento da referência Data em vehicle+0x30 foi agora demonstrado estaticamente pela cadeia de construtores**, sem abertura de processo. A identidade nominal do objeto apontado ainda deve ser conferida na captura centralizada. Não foi observado nome/modelo real nesta frente.

Fontes novas: `world_next_operational_20261212.json/.txt`, `world_next_operational_links_20261212.json/.txt`, `world_next_operational_final_20261212.json/.txt`, `world_next_model_link_20261212.json/.txt`, `world_next_model_base_20261212.json`, `world_next_model_store_20261212.json`, `world_next_model_store_base_20261212.json`, `world_next_model_store_entity_20261212.json`, `world_next_model_store_data_20261212.json`. Todos são PE/dumpbin locais, SHA do alvo igual ao início deste relatório. Os JSONs preservam comandos/saída; os arquivos model_store são desmontagens diretas pelo helper PE, com comandos completos e intervalos. Sem reexecução do inventário completo, alterações de configuração ou runtime novo.

### Referência Data: prova de armazenamento e consumidor

1. Construtor **0x7B54E0**, em **0x7B550D**, preserva R8 em R14; RCX=this preservado em RDI. Chama **0x7B3B00** em 0x7B5516. Depois instala a vtable concreta **0x152E290** em **0x7B55A0/0x7B55A7**. Mesma vtable/getter já estabelecida para ClientRaceVehicleEntity. Fonte: `world_next_operational_20261212.json`, chave `disassembly[0x7b54e0]`.
2. **0x7B3B00 → 0x7B3A70 → 0x2F7250 → 0x772A20 → 0x2B70C0 → 0x3A1CE0 → 0x24F6D0 → 0x247B40**. Os prólogos preservam R8 recebido antes das chamadas relevantes, ou o encaminham diretamente; não ocorre ajuste de this nessa cadeia. 0x3A1CE0 ajusta RDX (argumento de criação) em +0x10, **não R8**. Fontes links/final/model_link/model_base/model_store*.
3. Em **0x247B5D**, RSI=R8; RBX=this em 0x247B63. Após chamada base, **0x247BED**, bytes **48 89 73 30**, grava RSI em **[this+0x30]**. **0x247BF1**, `lock inc dword[rsi+8]`, corrobora retenção de objeto referenciado. Assim o terceiro argumento original do construtor concreto é armazenado em V+0x30.
4. O construtor concreto consome o mesmo argumento preservado: **0x7B56A6** lê `[rsi+0xD0]` onde RSI é argumento de criação (não Data), enquanto **0x7B5B82**, **0x7B5BDC**, **0x7B5C8E** leem respectivamente **[R14+0xD0/+0xD8/+0xE0]**; R14 é o terceiro argumento/Data preservado. Esses três offsets correspondem aos campos refletidos Mesh/CockpitMesh/WreckedMesh de RaceVehicleEntityData. O primeiro acesso com RSI não deve ser confundido com essa corroboração.
5. Consumidor adicional independente **0x7BF950**: `mov rax,[rcx+30h]; mov ecx,[rax+C8h]; ... ret`, usa a referência e offset compatível com VehicleBundleHash. Este consumidor isolado não dava tipo nominal; agora a cadeia de construção mais metadados sustenta a referência Data.

**Precisão da conclusão:** armazenamento de referência em V+0x30 comprovado para o caminho de construção concreto; associação nominal RaceVehicleEntityData fortemente corroborada pelos campos/constructores, e verificável pelo vptr Data **M+0x15F2470**. Não supor esse vptr em todos os derivados nem aceitar qualquer endereço plausível. A passagem focada de loads +0x130/+0x138 não fechou um consumidor direto de nomes: seus seis candidatos limitados eram majoritariamente outros layouts/containers; nenhum é promovido a prova de nome.

### Menor captura centralizada para modelos/nomes

Com V já validado como ClientRaceVehicleEntity no ciclo atual:

| Ordem | Leitura exata | Bytes | Condição/uso |
|---|---|---:|---|
| 1 | Q[V+0x30] → D | 8 | Referência agora sustentada pelo ctor; zero interrompe |
| 2 | Q[D] | 8 | Exigir **M+0x15F2470** para interpretar este layout; divergência fica não classificada |
| 3 | D+0x130 | 16 | Dois qwords CString: RaceVehicleName e RaceVehicleNameId |
| 4 | Cada CString não nula | até 96 cada | Ler até NUL/limite, preservar raw, truncamento e erro; não chamar localizador do jogo |
| 5, opcional | Q[D+0xF0] e CString | 8 + até 96 | NameSid para fallback/localização; ID não equivale ao texto exibido |

Núcleo: **32 bytes fixos + até 192 bytes de strings por veículo**, além da releitura de identidade/referência ao final. Capturar inicialmente só o selecionado; não reutilizar os endereços históricos. Se qwords/strings forem nulos ou iguais a defaults, registrar isso. Esses campos fornecem nome técnico/ID de modelo candidato; nome comercial/localizado requer correlação com a seleção visível. Mesh não precisa ser lido para esse núcleo e não se publica como nome de modelo.

Para km/h, nenhuma nova unidade/velocidade física foi comprovada por esta continuação. Deslocamento dos transforms históricos permite u/s; multiplicar por 3,6 exige primeiro demonstrar metros por unidade. `RaceVehicleEntityControllerData::LinearVelocity +0x60` é um campo refletido Data sem vínculo ao controlador ativo, e `RoadSpeedMPH` de ExternalDrivingControllerEntityData não fornece velocidade real do V. Portanto o núcleo de modelos acima não deve adquirir um campo de km/h inventado.

### Componentes históricos e armas: resultado preservado para depois dos modelos

Fonte somente histórica: `docs/logs/research_20261211_221318.json`, resumo e `world_runtime_matches_20261212.json`. Para V histórico **0xA81681A0**, componente armas W=**0xA816E140**, customização C=**0xA818A0B0**, 40 amostras cada: **um único bloco raw de 128 bytes distinto por componente**, confirmado em `world_next_operational_links_20261212.json/historical`. Estabilidade dessa janela não prova ausência de atividade ou semântica de campos fora dos 128 bytes.

- Ctor armas **0x7738B0** instala vptr primário **0x1521E50** em **0x7738E3/EA**, secundários **0x1522050 em W+0x38**, **0x1522070 em W+0x50**. Os três aparecem exatamente no raw histórico. Isso corrobora identidade/layout de W, além do mero ponteiro de tabela/getter.
- Ctor customização **0x8CCB80** instala primário **0x1566480** em **0x8CCBC9/D0**, secundário **0x1566680 em C+0x38**, também presentes. Lê Data=[C+0x10], referência=[Data+0x70], grava-a em **C+0x50** em **0x8CCD26**, retendo referência; raw histórico C+0x10=0xA1F58190, C+0x50=0x17B97AC0. O pointee não foi capturado, então tipo/identidade não foram observados. `C+0x68=0x645A6200` é outro objeto alocado no ctor (0x8CCD8B); não é nome de carro por aparência de ponteiro.
- W+0x60=0x178BC780 e W+0x68=0x178BC5A0 no histórico. O ctor registra callbacks com `W+0x60` em **0x773A03/07** e **0x773A54/58**; tratá-los como armas equipadas seria incorreto.
- Coleção relevante no componente: **begin=Q[W+0x2B8], end=Q[W+0x2C0]**, stride **8**. Ctor inicializa ambos para **W+0x2E0** (0x773902/20/27) e fim de capacidade W+0x300 (0x77392E/32). Consumidor completo **0x77AC10..0x77ACA1** percorre qwords, lê **u32[arma+0x6E8]**, usa esse valor para indexar flags de quatro slots em W+0x300/+0x304/+0x308. Consumidor **0x77AE10** usa as mesmas referências e chama **0x8F9320**, além de ler **[Q[arma+0x30]+0xA4]**, compatível com HoldAndRelease de VehicleWeaponEntityData. Remoção **0x77D0A0..0x77D0F8** procura ponteiro, desloca entradas e decrementa end em 8. Esses vínculos são estáticos, não coleção observada nesta captura (offsets excedem raw128).
- Não confundir com outra coleção base **W+0x170/+0x178**, stride **16**, cujo consumidor 0x779F40 chama virtual+0xB0 no primeiro ponteiro de cada registro. Não foi identificada como slots de armas.
- Ctor `ClientVehicleWeaponEntity` **0x8F4D50** instala vptr primário **0x1571330** em **0x8F4E09/10**. No mesmo caminho **0x8F5313..0x8F532F**, lê Data=[arma+0x30], array=[Data+0x98], índice upgrade=u32[arma+0x328], multiplica índice por **0x58**, lê Float32[array+índice*0x58+8] e grava em **arma+0x6F8**. Isso vincula UpgradableVehicleWeaponProperties::CooldownTime à cache inicial da arma. **+0x6F8 ainda não é cronômetro atual confirmado**.

Captura mínima opcional de armas, só depois dos nomes: **W+0x2B8,16 bytes** → validar end>=begin, diferença múltipla de 8, teto externo de quatro referências nesta primeira sondagem → cada referência não nula capturar **vptr (8), +0x30 (8), +0x328 (4), +0x6E8 (4)**. Validar vptr **M+0x1571330** antes de interpretar arma/Data; para Data exigir **M+0x16072F8** antes de ler **Data+0x80,8 bytes** (ShortStringId) e CString até 96 bytes. Guardar identificador de slot bruto, sem atribuir Top/Right/Bottom/Left até mapear enum/consumidor. Não incluir +0x6F8 na primeira captura de identidade e não congelar endereços históricos.
