# Estudo — aproveitamento dos offsets dos estudos REA (`nfs14estudos`)

**19/12/2026** · Alvo: `NFS14.exe` x64 1.4.0.0, SHA-256 `CF186CD4…` (idêntico em todos os relatórios) · Somente leitura, sempre.

Fontes varridas: `MOD_MENU_OFFSETS_REFERENCE.md` (referência-mestra), `dadosparamandar/` (WORLD_NEXT, COMPONENTS_NEXT, NOS_ESTADO, MONEY_FOLLOWUP, HEALTH/POWER/CAMERA/SPEED/RADAR follow-ups), `components_next_static_v2_20261212.json` (228 descritores) e `20_game_patterns.json` / `08_known_offsets.json`. Cruzado com `Mod menu/core/esp_offsets.h` e o que a 15.20 usa em produção.

## A. Já aproveitado pelo mod (não repetir)

Dinheiro (catálogo C/P com whitelist), velocidade física (cadeia Q/H/R/K + ×3,6/×2,237), escala do ESP (1 unidade = 1 m; row 2 = frente), câmera (diagnóstico FOV/near/far/aspect; VP dirty descartada), saúde (+0x20/+0x24, genérico preferido), nitro (quantidade/consumo/recarga/estado + capacidade + pesos do buildup), poderes (coleção W+0x2B8..0x2C0 com portão da vtable Data), nomes (+0x130/+0x138).

**Correção ao registro de 19/12:** os links `S+0x2B8`/`S+0x2C0` do nitro **têm agora prova direta de código** — `COMPONENTS_NEXT_20261212.md:23`: em `0x820445` o jogo grava `[D+0x80]` em `[S+0x2B8]` (Config) e em `0x82044C/0x820453` grava `[D+0x88]` em `[S+0x2C0]` (Buildup), a partir de `D=[S+0x10]`. A ressalva de "link não documentado" na memória pode ser rebaixada.

## B. Aproveitável agora — estático, baixo risco (candidatos para a 15.30)

| # | O que | Evidência | Uso no mod |
|---|---|---|---|
| 1 | **Nitro em uso: `S+0x4C0`** (0/1) | `NOS_ESTADO_20261214.md`: reproduziu o estado `S+0x2E0` em 1.542 observações, **zero divergências** (233 estado 1) | Mostrar "nitro ativo" no painel; gate: só com NOS válido. Falta só correlacionar com o efeito visível (roteiro de validação pronto no estudo: 3 usos curtos + 1 contínuo + 1 com reserva vazia, 2 modelos) |
| 2 | **Multiplicador de resultado: `S+0x2F4`** | `COMPONENTS_NEXT:41` — init 1; `0x821244` recebe retorno do virtual `+0x718`; `81D9A9` multiplica o delta por ele | Exibir "fator de torque atual" (telemetria) |
| 3 | **Config NOS extra**: `TorqueBoost +0x38`, `GripIncrease +0x3C` | `COMPONENTS_NEXT:25` — acessos **escalares** comprovados | Ficha do nitro por carro. **Não ler como escalar**: `RechargeRate +0x20`, `FlowRate +0x28`, `ForceVsSpeed +0x30` (o jogo passa os endereços a helpers de curva `81EF70`) |
| 4 | **Portão nominal do Data NOS**: validar `D=[S+0x10]` contra vtable `0x160B6A0` (NOSComponentData, descritor `0x200A520`, getter `0x13861F0`) | `COMPONENTS_NEXT:23` | Endurece o painel de nitro com o mesmo padrão do portão de armas da 15.20 |
| 5 | **Saúde alternativa: `S+0x2D0`** guarda componente de saúde | `COMPONENTS_NEXT:29` (`0x82060F`) | Rota de fallback se o genérico/papel falhar em algum modelo |
| 6 | **Arma: `VehicleWeaponType +0x88`**, `HoldAndRelease +0xA4`, `ExternalPreventFiringCooldownTime +0x94` (Data) | `WORLD_NEXT:135` — consumidor `0x77AE10` lê `[Data+0xA4]` (prova de acesso); `COMPONENTS_NEXT:61` | Identidade extra do poder + flag "segurar e soltar" no painel |
| 7 | **Estatística de arma**: `ClientVehicleWeaponStats` descritor `0x1FAC090`, getter `0x879530`, vtable `0x15518D8`; `ClientWeaponStatisticsEntity` `0x1FAC020` | JSON v2 | Candidato a desempenho por arma/nível (cadeia a mapear) |

## C. Aproveitável com REA médio — cadeias novas (tudo leitura)

8. **Ficha técnica do carro — o maior prêmio.** Descritores de configuração catalogados com getter e campos nomeados:

| Config | Descritor | Tamanho | Observações |
|---|---|---|---|
| Engine | `0x1F87DF0` | 128 | EngineFrictionTorque, EngineResistance, EngineBrakingVsGear, antibog |
| Transmission | `0x1F832D8` | 200 | TransmissionInertia, TransmissionUpgrades |
| Steering | `0x1F836C8` | 168 | SteeringVsSlipAngle, SteeringVsAngularVelocity, range on/off throttle |
| Brakes | `0x1F87AA8` | 80 | BrakeType, dead zone, skid |
| Suspension | `0x1F830E0` | 168 | molas/amortecedores por eixo |
| Tire | `0x1F83118` | 104 | Pacejka MF5.2 (`RaceVehiclePacejkaMF52ConfigData`) |
| Chassis | `0x1F87F40` | 160 | WheelBase, cambers, massas |
| Aerodynamics | `0x1F87E98` | 104 | |
| Drift | `0x1F87A38` | 288 | |
| ESC/TCS/ABS | `0x1F87A00`/`0x1F83620`/`0x1F87AE0` | 88/40/48 | TCS getter `0x1309E70`, ABS `0x130E170` |
| ForcedInduction | `0x1F87FE8` | 64 | turbo |
| DamageMultipliers | `0x1FFEB98` | 56 | |
| PowerTrain | `0x1F87FB0` | 16 | getter `0x130E250`, vtable Data `0x14CD208` |

   Padrão de acesso = o mesmo do NOS (componente → `D=[S+0x10]` → campos). **Falta**: layout interno de Automation/Brake/Physics/Damage (campos não extraídos no JSON) → desmontar os construtores/getters (`0x81EBA0`, `0x81EBC0`, `0x8D41B0`, `0x8D4160`) ou captura dirigida. Cuidado campo a campo: conferir se o acesso do jogo é escalar ou curva (lição do item 3).
9. **Câmera: portar o builder `0x5A0530`.** A lista completa de argumentos está documentada (`MOD_MENU_OFFSETS_REFERENCE:179-190`): EDX=mode, XMM2=fov, XMM3=aspect, pilha com scales/near/far, ponteiros para os pares `Q+0x40/0x48`, vetor `Q+0x50..0x5F`, flags `Q+0x88/0x89`. Reproduzir o ramo perspectiva + oblíquo reativaria a VP reconstruída removida na 15.20, agora sem projeção errada. Requer desmontagem do builder.
10. **Modos do veículo (garagem/pausa — Ordem #4).** `RaceVehicleEntityControllerData` (`0x1FF4978`, 272 B) tem `VehicleMode +0x98`, `VehicleState +0xA8`, `VehicleModeChangeTimer` — mas são campos de **Data** (defaults); a instância viva do controlador precisa ser localizada (Automation é a candidata; o speed chain já usa um estado vivo em `K+0x32`).

## D. Bloqueado por instância viva — Fase D (jogo aberto, captura dirigida)

11. **Perseguição/fuga** — receita documentada (`WORLD_NEXT:84`): partir do ClassInfo nominal (`0x1FAFFF0` Pursuit, `0x1FC2600` escape/UI) → consumidores/constructores → provar referência ao jogador. Configs conhecidas: `PursuitStartRange +0x38`, `CriticalPursuitRadius +0x3C`, `MaxRelativeSpeed +0x40`; escape `CriticalPursuitRadius +0x80`, `EscapeTimer +0x84` (**Data**, não cronômetro vivo). Vedado transplantar listas do ESP para GameModeEntity.
12. **Checkpoints** — `CheckpointRaceBehaviorEntity` nominal `0x1FA4CE0` (0x400); Data: `CurrentCheckpointIndex +0x18`, `Upcoming/Following` Vec3 `+0x20/+0x30`. Se a instância ativa for localizada → **marcar próximo checkpoint no radar/mapa** (feature de alto valor).
13. **SessionStats** — `BustScore +0x8C` (**Int32**, não float), `CurrentSpeed +0x88` (float).
14. **Munição viva** — dwords `+0x638/+0x63C`, floats `+0x640..0x64C` em `ClientVehicleWeaponEntity`: `this` não resolvido (`RCX-A8`/`RBX-B0` em `900EE0`/`8FCB90`); strings `mWeaponAAmmo/mWeaponBAmmo` em `.rdata` sem campo demonstrado. Não capturar sem resolver.
15. **Entrada viva (acelerador/freio/direção — Ordem #6)** — `20_game_patterns` "input" só tem imports XInput/Gamepad; `InputSteering +0x18`, `InputThrottle +0x80`, `InputBrake +0x84`, `InputHandbrake +0x88` são do controller **Data**, não leitura viva. Alvo prioritário de captura: `ClientRaceVehicleAutomationComponent` (vtable `0x1541B80`, 520 B — é a IA que dirige; exporia também as manobras dos oponentes).
16. **Heat do modelo** — `VehicleBaseHeat +0x28` / `RideHeight +0x2C` em RaceVehicleInfo; `RaceVehicleReference 0x1FF46D8` → `VehicleInfo @ +0x18` tipo não resolvido (sem vínculo da entidade).

## E. Material ainda não minerado

`03_strings.json` (43 MB), `05_patterns.json` (4,6 MB), `18_rtti_vtables.json` (173 vtables / 13.837 refs de classe), categorias `vehicle_physics`/`vehicle_types`/`network_proto` de `20_game_patterns.json`. Úteis para as próximas frentes: rodas/suspensão vivas, replay, rede.

Mapeamento com a "Ordem sugerida": #3 perseguição → D; #4 modos → C.10; #5 inclinação → transform row 2 (feito) + `AngularVelocity +0x70` do controller vivo; #6 entrada → D.15; #7 eventos/checkpoints → D.12.

## F. Plano recomendado

1. **Já (Fase B/C da 15.30):** itens B.1–B.6 — indicador de nitro em uso, fator de torque, TorqueBoost/GripIncrease, portão do Data NOS, HoldAndRelease. Pequenos, gated, só leitura.
2. **Próxima rodada de REA (Fase C/D):** desmontar ctors de Automation/Brake/Physics/Damage para mapear os links Data → habilitar a ficha técnica (C.8); desmontar `0x5A0530` para a câmera (C.9).
3. **Sessão interativa (Fase D):** captura dirigida com o monitor existente (padrão `conferir_estado_nos.ps1`) para perseguição, checkpoints, entrada viva e munição — com você ao volante.

*Estudo gerado em 19/12/2026 a partir dos relatórios existentes; nenhuma leitura de processo nova foi feita.*
