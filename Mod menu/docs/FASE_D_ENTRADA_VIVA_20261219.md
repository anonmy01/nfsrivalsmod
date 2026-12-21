# Fase D 19/12 — entrada viva e física ao vivo (jogo aberto)

**Método**: captura somente-leitura com um handle (`python_menu.Process`), correlação
offline dos bytes brutos contra sinais derivados do próprio vetor de velocidade
(`R+0x230`), sem nenhuma escrita. Correlação não prova semântica sozinha; as faixas
observadas e as repetições entre capturas são o suporte adicional. Ferramentas:
`tools/fase_d_probe_20261219.py`, `fase_d_refs_20261219.py`,
`fase_d_componentes_20261219.py`, `fase_d_viva_20261219.py`,
`fase_d_correlacao_20261219.py`, `fase_d_correlacao_v2_20261219.py`,
`fase_d_verificacao_20261219.py`. Capturas em `docs/logs/fase_d_*.json`.

## 1. Validado ao vivo (nitro — do estudo ESTUDO_APROVEITAMENTO item B.1)

`S+0x4C0` acompanhou o estado `S+0x2E0` em **todas** as 12 amostras da captura
17:38 (inclusive transições de início/fim de uso com o tanque esgotando) e nas
duas capturas seguintes (2/60 e 0/62 ticks de uso com recarga 1,80→2,85).
Config NOS escalar confirmado: `capacity=15.0`, `torque_boost=1.05`,
`grip_increase=0.0`; Recharge/Flow/ForceVsSpeed em `+0x20/+0x28/+0x30` do config
lêem denormal/lixo ao vivo → **são curvas**, não floats. Buildup lido limpo:
drift 1,05 · draft 0,70 · near-miss 0,90 · oncoming 1,20 · colisão 3,0 ·
alta velocidade 1000 · takedown 1,20. `S+0x2D0` aponta o HealthGeneric.
Candidatos de munição `+0x638..64C` deram ponteiro/denormal (bloqueio mantido).

## 2. Topologia viva da física (corrigindo a premissa do array de componentes)

O componente "Physics" do array (`ClientRaceVehiclePhysicsComponent`,
vtable `0x1567600`) ficou **byte a byte congelado** durante 40 s de pilotagem —
é casca, não estado. O estado vivo segue a cadeia que o mod 15.20 já usa em
produção: `race/NOS +0x258/+0x2D8 → B (vtable 0x14D0790, getter +0x580 =
0x579FB0) → Q=B+0x168 → H=Q+0xF8 → R=H+0x30 → K=R+0x128`, vetor em `R+0x230`.

## 3. Mapa de campos vivos (correlação × sinais: velocidade, aceleração, yaw, frenagem)

Velocidades de referência das capturas: 418 km/h (cap. 1, com nitro) e
345,6 km/h (cap. 2, slalom).

| Campo | Classe | r | Faixa observada | Leitura provável |
|---|---|---|---|---|
| `R+0x170`, `R+0x198` | DIREÇÃO | 0,82 (yaw) | -0,83…+0,99 | **Esterço normalizado ±1** (duas cópias) |
| `R+0x184` | FREIO | 0,93 | 0,06…1,0 | **Entrada de freio 0–1**; =1,0 com carro parado freando |
| `R+0x1D4`, `R+0x1E4` | ACEL. | 0,74 | -0,96…+0,76 | Eixo combinado acelerador(+)/freio(−) |
| `B+0x294`, `+0x298`, `+0x2C0` | VEL. | **1,00** | 0…116,2 | **Velocidade escalar m/s** (116,2 = 418 km/h exato) |
| `B+0x2A0`, `+0x2D8` | VEL. | 0,99 | -5,2…116,1 | Velocidade com sinal (ré negativa) |
| `R+0x230` (= `B+0xF0` = `B+0x2E0`) | VEL. | 0,97 | vetorial | Vetor de velocidade no mundo (3 cópias) |
| `R+0x1A0/1B0/1C0` | VEL. | 0,90 | -5707…-5521 | Rotação do motor (~5.700 a 345 km/h) |
| `R+0x1A4/1B4/1C4` | VEL. | 0,85 | 372…376 | Árvore/roda (~96 m/s × ~3,9) |
| `R+0x54`, `+0x64` | VEL. | 0,84 | 0,35…12 / 115…120 | Velocidades por eixo (com sobre-giro) |
| `B+0x2D4` | FREIO | 0,92 | -33,5…0,95 | Força longitudinal de frenagem (~3,4 g) |
| `B+0x104/0x108/0x124/0x128` | FREIO | 0,82–0,88 | -9,9…0,7 | Forças de pneu/trenagem |
| `R+0x1AC` | — | — | 29,91…30,15 | ~30,0 constante em velocidades diferentes (a identificar) |
| `K+0xF4` | VEL. | 0,75 | 0…254,5 | Candidato (unidade desconhecida) |

Semântica candidata, **não confirmada**: falta a prova de comando (esterço total
nos dois lados → ±1,0; freio total → 1,0; acelerador → eixo +1). Sonda pronta:
`python tools\fase_d_verificacao_20261219.py` (16 s, roteiro no cabeçalho).
A tentativa de 17:52 ficou inválida — carro parado o tempo todo (v=0,
`brake=1,0`, congelados).

## 4. Perseguição/checkpoints — bloqueio confirmado por outro ângulo

- Varredura de ~2 GB de memória privada comprometida com você **em perseguição**:
  0 instâncias com vptr `0x155DD20` (ClientPursuitGameModeEntity) — a tabela do
  estudo é "candidata", não vptr de instância viva (já avisado em WORLD_NEXT:66).
- Encontrada 1 instância do **Data** de perseguição (`0x6901DAC0`, vtable
  `0x160C408` da factory `0xABF960`, `+0x28`=1.0) e **uma única referência** a ela,
  em `0x14200B6A0` — dentro do módulo, junto do registro estático do descritor
  (`0x200B260`); não é consumidor vivo.
- Provider de checkpoint (`0x15A0DB0`): 1 instância por varredura (âncora de UI).
- Caminho para destravar: REA offline dos consumidores do ClassInfo
  `0x1FAFFF0`/da factory `0xABF960` até achar onde o ponteiro da entidade viva é
  armazenado — pendência registrada.

## 5. Câmera (insumo do builder 0x5A0530) capturado ao vivo

FOV 1,1368–1,3 rad, near 0,05, far 10000, aspect 1,333, `+0x88`=0, `+0x89`=1,
scales 1,0, `dirty_90` variando (29…), VP primeira linha `[1,0,0,0]` quando suja —
confirma o comportamento que levou a 15.20 a descartar a VP em cache. Tudo que o
port do builder precisa está amostrado; port continua pendente (Fase C/D).

## 6. Mapa type_id→vtable vivo (One:1, 31 componentes)

Casou com os descritores do JSON v2 (RaceVehicle 254, NOS 258, Transmission 173,
WeaponSystem 177, HealthRacer 167, HealthGeneric 368, Customization 196,
Automation 264, Brake 250, Physics 342, Damage 153, Lockdown 242, Audio 262…).
Saúde do papel (Racer) deu `max=0` ao vivo — reforça a escolha do genérico pela
15.20. Componentes Brake/Physics/Damage do array são cascas estáticas; os vivos
são os objetos da cadeia B/Q/H/R/K e os campos do RaceVehicle/NOS.

*Somente leitura durante toda a sessão; nenhum valor foi escrito no processo.*
