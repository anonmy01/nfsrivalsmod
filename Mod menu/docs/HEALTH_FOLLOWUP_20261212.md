# Health follow-up — 2026-12-12

## Escopo e conclusão

Escopo da análise original: leitura offline de capturas já gravadas, documentação e evidência estática local. Ela não abriu processo nem coletora e não alterou DLL, fonte compartilhada ou save. As capturas dos adendos foram executadas separadamente. O script `tools/health_followup_20261212.py` apenas lê JSON/JSONL arquivado.

O usuário confirma que, no caso observado em jogo, a barra visual correspondeu à leitura. Nos snapshots filtrados, `Health` é o componente com vtable RVA `0x1566E80`; `+0x20` é o candidato a atual e `+0x24` o candidato a máximo/cache. A identificação e a ligação por instância são apoiadas pelo código e pelas capturas citadas abaixo, mas a validação visual relatada não deve ser extrapolada para todo carro, facção, estado de transição ou partida.

**Não fixar máximo por facção.** Há Racer com máximo candidato 75 e Racer com 100 no mesmo conjunto: o veículo selecionado `Car_Koenigsegg_One1_2014` aparece com `98.7101/100`, enquanto outros modelos Racer aparecem com `.../75`. Os Police observados neste conjunto têm máximo candidato 100. Portanto, `100` é evidência para esses modelos/instâncias Police capturados, não uma constante global da facção; a própria variação entre Racer demonstra que o componente deve ser lido por instância e modelo/configuração.

## Fontes e filtros

| Fonte | Uso | Filtros/limites |
|---|---|---|
| `docs/logs/monitor_20261211_2334.jsonl` | Série nomeada com modelos, componentes, valores Health e marcadores de estabilidade | 1.274 amostras; todas com `manager_stable=true`. Foram mantidas apenas observações em que veículo `stable=true`; 667 observações Health. |
| `docs/logs/research_20261211_233245.json` e `_summary.json` | Cruzamento adicional de nomes e vtables em captura focada concluída | 10 amostras, `manager_stable=true`; veículos `stable=true` no filtro; confirma spot-checks dos modelos e máximos abaixo. O componente não tem marcador de lifetime próprio; o summary sozinho não é fonte de estabilidade. |
| `docs/HEALTH_RUNTIME_2026-12-11.md` | Referência de papéis e valores por slot | Captura anterior: Racer `87.381/100` e outro Racer `75/75`; Traffic `500/500`. O relatório diz que alvo/container permaneceram iguais na verificação. |
| `docs/logs/vehicle_roles_2026-12-11T192414072447_0000.json` | Vínculo explícito do componente de papel e Health na mesma entidade | Exemplo `stable=true`: Racer `18.1046/75`, Police `94.9708/100`, Traffic `486.667/500`. É uma amostra, não distribuição. |
| `docs/logs/monitor_20261212_133615.json` e `.jsonl` | Captura concluída de 561 amostras; status `completed`, handle fechado. | Incluída no adendo abaixo; não integra os totais históricos da tabela anterior. |
| `docs/logs/monitor_20261212_134955.json` e `.jsonl` | 662 amostras preservadas; status `failed` após o processo sair, handle fechado. | Captura incompleta em duração, disponível com `--include-incomplete`; janela sobreposta deve ficar separada. |

Classificação de papel foi positiva, pela presença na tabela de componentes do vtable documentado: Racer `0x15415D0`, Cop/Police `0x154F250`, Traffic `0x1568420`; Health `0x1566E80`. Não foi inferida uma facção pela ausência de outro tipo nem apenas pelo nome do carro. A documentação estática observa que presença de tipo não implica exclusividade.

Os filtros `manager_stable` e `vehicle.stable` reduzem leituras durante troca do manager, owner, veículo ou armazenamento de componentes. **A captura não tem um marcador independente de vida útil do componente**: o ponteiro/vtable Health não é revalidado depois das leituras de `+0x20/+0x24`. Portanto, endereço de componente é uma chave de agrupamento local à captura, não identidade permanente; valores de endereços absolutos não são offsets reutilizáveis.

## Correlação observada no monitor concluído

Valores abaixo são Float32 candidatos (`mínimo..máximo` observado em `+0x20` / `+0x24` candidato), após os filtros acima. `n` conta observações, não veículos únicos. O monitor também registra nomes recuperados da entidade e componentes no mesmo snapshot.

| Papel | Modelo registrado | n | Atual observado | Máximo observado | Nota |
|---|---|---:|---:|---:|---|
| Racer | `Car_Koenigsegg_One1_2014` | 121 | `0..98.7101` | 100 | Veículo selecionado; demonstra que Racer não implica máximo 75. Um zero isolado ao fim da série. |
| Racer | `Ferrari Enzo` | 20 | `75..75` | 75 | Capturado em quatro identidades de veículo. |
| Racer | `Ferrari F12 Berlinetta` | 46 | `0..75` | 75 | Zero isolado ao fim da série para uma identidade. |
| Racer | `Lamborghini Veneno` | 3 | `58.5565..75` | 75 | Uma identidade. |
| Racer | `McLaren P1` | 6 | `29.0072..75` | 75 | Uma identidade. |
| Racer | `Pagani Huayra` | 39 | `0..75` | 75 | Duas identidades; zero isolado ao fim para uma. |
| Police | `BMW M6 Coupe (F13)` | 6 | `100..100` | 100 | Duas identidades. |
| Police | `Bentley Continental GT V8` | 20 | `74.2138..100` | 100 | Quatro identidades. |
| Police | `Chevrolet Camaro ZL1` | 32 | `72.0965..100` | 100 | Quatro identidades. |
| Police | `Dodge Charger SRT8` | 11 | `66.1862..100` | 100 | Uma identidade. |
| Police | `Ford Shelby GT500` | 3 | `100..100` | 100 | Uma identidade. |
| Police | `Lamborghini Gallardo LP560-4` | 24 | `38.2227..100` | 100 | Quatro identidades. |
| Police | `Mercedes Benz C63 AMG Coupe Black Series` | 11 | `98.3696..100` | 100 | Duas identidades. |
| Police | `Porsche 911 Turbo` | 38 | `71.1548..100` | 100 | Quatro identidades. |
| Police | `SRT Viper GTS` | 11 | `83.2529..100` | 100 | Duas identidades. |
| Traffic | `Audi A3` | 54 | `500..500` | 500 | 22 pares de endereços veículo/componente observados. |
| Traffic | `Car_Ford_F150SVTRaptor_2011` | 49 | `500..500` | 500 | 18 pares observados. |
| Traffic | `Chevrolet Cobalt` | 76 | `482..500` | 500 | 19 pares observados. |
| Traffic | `Dodge Caliber` | 47 | `488.994..500` | 500 | 21 pares observados. |
| Traffic | `Ford Explorer 2011` | 50 | `494.164..500` | 500 | 21 pares observados. |

Totais pós-filtro: Racer 235, Police 156, Traffic 276 observações Health. Mudanças de `+0x20` aparecem em amostras repetidas com o mesmo par veículo/componente e máximo estável; isso é compatível com estado corrente dinâmico, não com um valor de configuração fixo. Os dados, por si, não identificam o evento causador de cada mudança.

O focused research concluído fornece spot-checks: Koenigsegg Racer `98.7101/100` (10 observações), Veneno Racer `75/75` (2), Bentley Police `100/100` (2), Viper Police `100/100` (1), além de vários Traffic `500/500`. O cruzamento não transforma esses exemplos em defaults por papel ou catálogo completo.

## Zeros e transições

No monitor concluído, foram registrados três zeros **isolados**, cada qual na última observação disponível para aquela identidade nessa série: Koenigsegg `0/100` após `0.6751/100`; Pagani `0/75` após `5.0208/75`; Ferrari F12 `0/75` após `10.7319/75`. Manager e entidade passaram as verificações da captura, e modelo/papel/máximo permaneceram coerentes na observação anterior. Não há amostra posterior daquela mesma identidade no arquivo. Isso sustenta “campo atual candidato chegou a zero nesta leitura”, mas não distingue zero mantido de fim de vida/transição, remoção posterior ou substituição de componente depois da última leitura; não declarar morte/destruição apenas com esses registros.

Na leitura inicial, ainda durante a coleta `monitor_20261212_133615.jsonl`, uma identidade Lamborghini Aventador LP720-4 50th Anniversario Racer apareceu `0/75` em duas amostras consecutivas separadas por cerca de 5,55 s, com manager e veículo estáveis e mesmo par veículo/componente. O JSON final confirma 561 amostras e conclusão da coleta; não há observação posterior dessa identidade no arquivo. Isso sustenta zero persistente nesses dois pontos, mas não identifica evento de dano, destruição ou lifetime do componente. Outros zeros isolados continuam ambíguos.

### Capturas ampliadas de 12/12

Em `monitor_20261212_133615`, o filtro estável mantém 257 observações selecionadas de `Car_Koenigsegg_One1_2014`, em duas identidades veículo/componente. O máximo candidato foi 100 em todas; `+0x20` variou de 0 a 100, com um zero terminal sem leitura posterior da mesma identidade.

Em `monitor_20261212_134955`, há 103 observações selecionadas do mesmo modelo em duas identidades. O máximo candidato foi 100; `+0x20` variou de 0 a 100. O zero ocorreu às 16:50:47 UTC após `24.1015/100`. A próxima observação selecionada ocorreu às 16:53:05 UTC, cerca de 2 min 18 s depois, com outra identidade e `100/100`; não é recuperação comprovada da anterior nem zero persistente.

Nenhuma dessas capturas tem evento humano ou barra visual sincronizados. Os arquivos se sobrepõem e não devem ser somados; os candidatos continuam por instância, sem regra geral de máximo por facção.

Critério para futuras leituras: zero com a mesma entidade, mesmo componente tipado, manager e storage estáveis em amostras posteriores → zero persistente com confiança maior; zero só na última amostra ou junto a troca de owner/veículo/storage/endereço/vtable → tratar como transição/objeto substituído ou inconclusivo. Para separar definitivamente, a coleta precisa revalidar o slot do componente e sua vtable depois de ler os campos, guardar série antes/depois da transição e correlacionar visualmente a barra/evento no mesmo intervalo.

## Base estática e lacunas

- `docs/CAMPOS_SAUDE_CODIGO_X64_2026-12-10.md` e `.evidencia.json`: Health Client vtable `0x1566E80`; getter atual em `+0x20` e setter; `+0x24` candidato a máximo/cache inicializado conforme Data/perfil. `Data+0x70` é configuração nomeada `MaxHealth`, não deve substituir o valor da instância.
- `docs/logs/enemy_classification_research.md`: vtables dos componentes Racer, Cop e Traffic e cautela contra inferir a facção ausente. Papel identificado por componentes na entidade.
- `docs/HEALTH_RUNTIME_2026-12-11.md`: histórico explicita que ainda faltava correlação repetível entre dano/reparo e barra visual; esta nota acrescenta a confirmação visual relatada pelo usuário, sem transformar as capturas históricas em evento sincronizado.
- Os dados nomeados não fornecem simultaneamente screenshot/barra, timestamp de dano/reparo e valores em todas as amostras. A confirmação visual mencionada aqui é do usuário, não um artefato visual anexado ao conjunto pesquisado.
- O nome/modelo não codifica o papel neste método de análise; classificar a instância pelo componente de papel positivo observado no mesmo snapshot, não pelo nome isoladamente.
- Os máximos candidatos e escalas podem depender de perfil/configuração. Não converter `current/max` em percentual de UI sem validação específica por instância.

## Reprodução

No diretório do jogo:

```powershell
python "Mod menu\tools\health_followup_20261212.py"
```

Isso resume por papel/modelo/máximo e lista zeros com vizinhos da mesma identidade, usando os arquivos concluídos, incluindo `monitor_20261212_133615.json`. Para incluir a captura interrompida `monitor_20261212_134955.json`:

```powershell
python "Mod menu\tools\health_followup_20261212.py" --include-incomplete
```

Ou informar arquivos arquivados explícitos como argumentos. O script não abre processo, não faz attach/scan, não grava dados e não lê DLL/saves.
