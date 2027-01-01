<div align="center">

# RIVALSMOD

**NEED FOR SPEED RIVALS · PC MOD · 16.40**

Personalize a interface, explore Redview County e dispute provas com seus amigos.

![Versão](https://img.shields.io/badge/VERS%C3%83O-16.40-E63946?style=flat-square)
![Plataforma](https://img.shields.io/badge/Windows-x64-0078D4?style=flat-square)
![C++](https://img.shields.io/badge/C%2B%2B-17-00599C?style=flat-square)
![LAN](https://img.shields.io/badge/LAN-at%C3%A9%206%20pilotos-087F68?style=flat-square)

[![Baixar mod para jogar](https://img.shields.io/badge/BAIXAR-RivalsMod.zip-E63946?style=for-the-badge)](https://github.com/anonmy01/nfsrivalsmod/raw/refs/heads/main/RivalsMod.zip)

[Guia de pista](Mod%20menu/GUIA_14.md) · [Histórico técnico](Mod%20menu/MEMORIA.md) · [Progresso](Mod%20menu/PROGRESSO.md)

</div>

---

## Novidades da 16.40

Encontre salas pelo nome, acompanhe sua aceleração em tempo real e use o GPS para voltar às oficinas e aos esconderijos que você salvou. Em **Ajustes**, experimente os temas Gelo, Lima e Rubi.

**[Notas de atualização](CHANGELOG.md)** · [Guia da 16.40](Mod%20menu/VERSOES_16.md) · [Como jogar em LAN](Mod%20menu/docs/LAN_1590.md)

O download contém a DLL e o catálogo. Os links acompanham a branch `main`. Se o repositório estiver privado, entre no GitHub com uma conta que tenha acesso.

## Sumário

- [O que o mod faz](#o-que-o-mod-faz)
- [Compatibilidade](#compatibilidade)
- [Instalar e atualizar](#instalar-e-atualizar)
- [Remover](#remover)
- [Controles padrão](#controles-padrão)
- [Mapa inteligente](#mapa-inteligente)
- [Sala LAN](#sala-lan)
- [Problemas comuns](#problemas-comuns)
- [Desenvolver em outro PC](#desenvolver-em-outro-pc)

## O que o mod faz

| Recurso | O que você ganha |
| --- | --- |
| **Radar** | Veículos próximos, alerta traseiro e diferença de altura |
| **Mapa inteligente** | Estradas percorridas, rotas e locais salvos |
| **Arcade** | Carreira, provas solo, drift e gravação de fantasmas |
| **Telemetria** | Velocidade, RPM, marcha, nitro e frenagem |
| **Desempenho** | Diagnóstico do mod e comparação de FPS |
| **Sala LAN** | Até seis pilotos em rede local, com provas e campeonato |

## Compatibilidade

> [!IMPORTANT]
> Feito para o `NFS14.exe` **1.4.0.0 de 64 bits**, no Windows. Não funciona com o `NFS14_x86.exe`. Em outra versão do executável, radar, telemetria e outros dados lidos do jogo podem não aparecer.

## Instalar e atualizar

1. Feche o jogo.
2. Abra a pasta que contém `NFS14.exe` e guarde, fora dela, cópias da DLL e do catálogo anteriores. Se outro mod já usa `dxgi.dll`, verifique a compatibilidade antes de substituir o arquivo.
3. Extraia [RivalsMod.zip](RivalsMod.zip) na pasta do jogo. O pacote contém só os dois arquivos do mod:

   ```text
   Pasta do jogo/
   ├── NFS14.exe                      ← jogo instalado separadamente
   ├── dxgi.dll
   └── Mod menu/
       └── offsets/
           └── telemetry_catalog.ini
   ```

4. Abra o jogo e pressione **Insert**. Se a interface estiver oculta, pressione **F1** primeiro.

## Remover

Feche o jogo, retire os dois arquivos instalados e restaure suas cópias anteriores. As preferências e os dados de carreira ficam em `%LOCALAPPDATA%\RivalsMod`. O arquivo `.reg` histórico é opcional e não faz parte da instalação.

## Controles padrão

| Tecla | Função |
| --- | --- |
| **Insert** | Abrir ou fechar o menu e liberar ou devolver o mouse |
| **F1** | Ocultar ou restaurar toda a interface do mod, mantendo a LAN ativa |
| **M** | Alternar o mapa ampliado (pode também acionar o mapa do jogo) |
| **F6** | Alternar veículos próximos |
| **F7** | Alternar diagnóstico |
| **F8** | Alternar desempenho |

No menu:

- **Ajustes** permite mudar cores, transparência, posições e ativar a janela móvel por sessão.
- **Radar** controla alcance e filtros. **Mapa** abre a navegação. **Telemetria** reúne veículo, desempenho e dados avançados.
- **Início** reúne Arcade, resumo e dinheiro. **LAN** abre a sala e as opções de rede.

O [guia de pista](Mod%20menu/GUIA_14.md) detalha as provas e os testes.

## Mapa inteligente

Pressione **M**, arraste o mapa e use a roda ou **+ / –** para ampliar. Clique na estrada para calcular uma rota em laranja. Se faltar ligação entre os trechos, o mapa mostra apenas a distância direta.

- **Percursos:** em **Percurso do Arcade**, adicione até nove paradas e pressione **Navegar**.
- **Locais:** use **Minha posição**, escolha o tipo e pressione **Salvar local**. Oficinas, esconderijos e encontros dependem do cadastro manual. O mod avisa quando você volta a passar perto. Nomes e favoritos ficam neste PC.
- **Compartilhamento:** na **Sala LAN**, a troca de estradas começa ativada e inclui trajetos anteriores. Desmarque **Compartilhar estradas** antes de entrar para ficar de fora.

![Prévia do mapa no ImGui com estradas e locais simulados](Mod%20menu/build/ESP_TESTS/mapa-15-10.png)

*Prévia da interface com dados simulados.*

## Sala LAN

> [!WARNING]
> A sala troca posição e dados da partida **sem senha e sem criptografia**. Use apenas em rede de confiança.

Atualize **todos os PCs para a 16.40**. As salas são incompatíveis com a 15.30. Na mesma rede privada, entrem no mundo livre e abram **Insert → LAN** com apelidos diferentes.

| Quem | O que fazer |
| --- | --- |
| Anfitrião | Selecionar **Criar sala** |
| Convidado | Selecionar **Procurar partida → Entrar na partida** |
| Convidado sem descoberta | Informar o IPv4 local do anfitrião e escolher **Entrar por IP** |

Já dá para dirigir juntos assim que a sala conectar. Para disputar uma prova, configurem a corrida, confirmem **Estou pronto** e aguardem a largada do anfitrião. A sala suporta até seis pilotos; o **Duelo** é só para dois.

**Queda de rede:** parem os carros e mantenham a sala aberta. O cronômetro pausa por até 15 segundos acumulados por prova. O convidado tenta voltar automaticamente, com seus pontos e checkpoints, na mesma conexão. A física do jogo continua ativa durante a pausa.

**Campeonato e rivalidades:** usem os mesmos apelidos e o mesmo PC como anfitrião para continuar a temporada. Em **Sala LAN → Campeonato e rivalidades**, cada PC mostra suas provas organizadas e confrontos diretos. **Nova temporada** mantém o histórico das rivalidades.

![Prévia simulada do fantasma com faróis, frenagem, drift e salto](Mod%20menu/build/ESP_TESTS/fantasma-15-00.png)

*Prévia simulada.* O modelo usa o último XYZ válido do outro PC e acompanha a inclinação do carro. Rodas, frenagem, drift e saltos usam estimativas de telemetria. Cada jogo mantém seu próprio trânsito e sua física, sem colisões entre pilotos remotos. O alinhamento com a câmera em dois PCs ainda precisa de [validação em pista](Mod%20menu/GUIA_14.md#conferir-o-fantasma).

## Problemas comuns

| Problema | O que conferir |
| --- | --- |
| O menu não aparece | Pressione **F1** (a interface pode estar oculta) e depois **Insert** |
| A sala não é encontrada | Rede privada, firewall e portas UDP **39715** (sala) e **39716** (descoberta). Ou use **Entrar por IP** |
| Aparece no radar, mas sumiu da pista | O campo **Câmera** na sala. Sem câmera válida, o piloto fica só no radar e no mapa. A estimativa manual em **Câmera e posição** é marcada com `~` e a projeção ainda precisa de validação em dois PCs |

---

## Desenvolver em outro PC

A pasta [skills](skills/) acompanha o clone e o ZIP do projeto, com instruções, scripts e referências opcionais. O pacote `RivalsMod.zip` continua contendo apenas a DLL e o catálogo.

### Requisitos

- Git.
- Visual Studio ou Build Tools com **Desenvolvimento para desktop com C++**: MSVC x64, SDK do Windows e ferramentas CMake.

ImGui e MinHook já estão em `Mod menu/deps`, com as licenças. A compilação e os testes locais funcionam sem o jogo ou o TurboRivals instalados.

### Compilar

No PowerShell, escolha uma pasta gravável, de caminho curto e separada da instalação do jogo:

```powershell
git clone https://github.com/anonmy01/nfsrivalsmod.git
cd nfsrivalsmod
& '.\Mod menu\COMPILAR_LAN.cmd'
```

O script detecta o Visual Studio, compila o alvo `dxgi_lan` em Release x64 e roda os testes de velocidade, sessão e LAN local. Aguarde `[OK] Testes concluidos`. A nova DLL fica em `Mod menu/build/LAN_1640/dxgi.dll`. A DLL da raiz continua sendo a versão publicada, e o jogo não é alterado.

Para trabalhar com um agente, abra a raiz clonada e peça para ler [a memória](Mod%20menu/MEMORIA.md) e [o progresso](Mod%20menu/PROGRESSO.md). O histórico descreve o PC de origem. Arquivos do jogo, logs brutos, backups pessoais e caches de compilação ficam fora do Git.

| Para mexer em | Comece em `Mod menu/` |
| --- | --- |
| Menu, mouse, atalhos e HUD | `overlay.cpp`, `ui/hud_editor.h`, `ui/hud_settings.h` |
| Radar, câmera e fantasma | `core/radar.h`, `ui/panels_esp_live.cpp`, `ui/lan_ghost.h` |
| Sala, pilotos e provas | `modules/grid.h`, `modules/lan_race.cpp`, `ui/grid_panel.h` |
| Arcade e carreira | `core/arcade.h`, `core/career.h`, `ui/arcade_panel.h` |
| Física e telemetria | `core/driving.h`, `modules/telemetry_service.cpp`, `offsets/telemetry_catalog.ini` |
| Compilação e testes | `CMakeLists.txt`, `tests/`, `tools/`, `build/gen/`, `build/ESP_TESTS/` |

### Testar uma alteração

Depois de compilar, rode os testes de entrada e renderização em uma sessão gráfica do Windows. O último é opcional, usa Python 3 e testa os cálculos de câmera.

```powershell
& '.\Mod menu\build\ESP_TESTS\check_panel_input.bat'
& '.\Mod menu\build\ESP_TESTS\render_hud.bat'
py -3 '.\Mod menu\tests\test_camera_projection_rebuild.py'
```

Preserve `build/gen` e `build/ESP_TESTS`. Para refazer o cache local, use uma pasta nova de compilação ou remova apenas `build/lan-native`, com os processos de compilação fechados.

### Alternar de PC e publicar

1. Antes de começar em outra máquina, confira `git status` e rode `git pull --ff-only` com a árvore limpa. Se houver alterações locais, concilie-as com a `main` antes.
2. Ao concluir uma mudança, rode os testes relevantes, registre os resultados na memória e atualize o progresso. Mantenha este README alinhado aos controles e modos disponíveis.
3. Para uma nova versão, confira a versão no CMake e no catálogo antes de compilar. Depois dos testes, rode **na raiz do clone** os comandos abaixo. Eles atualizam a DLL distribuída e geram um ZIP com a DLL e o catálogo conferidos por SHA-256.

   ```powershell
   Copy-Item -LiteralPath '.\Mod menu\build\LAN_1640\dxgi.dll' -Destination '.\dxgi.dll'
   & '.\Mod menu\tools\empacotar.ps1' -Dll 'dxgi.dll'
   ```

4. Acrescente a nota da versão no início de [CHANGELOG.md](CHANGELOG.md) com data, novidades, ajustes e orientações para atualizar. Destaque as mudanças no README e inclua o resumo na tag anotada.
5. Revise `git status`, selecione os arquivos da entrega e confira `git diff --cached --stat`. Faça o commit, envie com `git push origin main` e confirme o envio antes de trocar de PC.

O verificador de atualização consulta o catálogo sem login e pode ficar indisponível se o repositório for privado; nesse caso, confira a versão no GitHub autenticado. As atualizações são enviadas ao concluir cada entrega, sem monitoramento automático das pastas.

---

<div align="center">

**RIVALSMOD · 16.40**

Projeto independente de modificação para Need for Speed Rivals.

[Voltar ao topo](#rivalsmod) · [Abrir guia de pista](Mod%20menu/GUIA_14.md)

</div>

## Futuro atual do projeto

Confira o planejamento das próximas atualizações,
novas funcionalidades e pesquisas do RivalsMod.

[**Acompanhar o futuro do projeto →**](futuro.md)
