# RivalsMod • 15.20

Menu em português para **Need for Speed Rivals no Windows x64**. Ajuste o HUD, acompanhe os veículos pelo radar, registre voltas e encontre outros pilotos na rede local. O **LAN 4.0** traz um novo fantasma, reconexão durante a prova e um campeonato que continua entre partidas.

[![Baixar mod para jogar](https://img.shields.io/badge/Baixar_mod-DLL_e_cat%C3%A1logo-087F68?style=for-the-badge)](https://github.com/anonmy01/nfsrivalsmod/raw/refs/heads/main/RivalsMod.zip)
[![Baixar DLL atual](https://img.shields.io/badge/S%C3%B3_DLL-main-175EA8?style=for-the-badge)](https://github.com/anonmy01/nfsrivalsmod/raw/refs/heads/main/dxgi.dll)
[![Baixar projeto completo](https://img.shields.io/badge/Projeto-c%C3%B3digo_fonte-394458?style=for-the-badge)](https://github.com/anonmy01/nfsrivalsmod/archive/refs/heads/main.zip)

Faça login no GitHub com uma conta que tenha acesso ao repositório privado. Os links acompanham a `main`. Use o **primeiro botão** para instalar ou atualizar o mod. Para continuar programando em outro PC, siga a [configuração de desenvolvimento](#desenvolver-em-outro-pc).

## Instalar e atualizar

1. Feche o jogo. Abra a pasta que contém `NFS14.exe` e guarde cópias da DLL e do catálogo anteriores fora dela. Se outro mod já usa `dxgi.dll`, verifique a compatibilidade antes de substituir o arquivo.
2. Extraia [RivalsMod.zip](RivalsMod.zip) na pasta do jogo. O pacote contém só os dois arquivos do mod. Confira os caminhos abaixo.
3. Abra o jogo e pressione **Insert**. Se a interface estiver oculta, pressione **F1** primeiro.

```text
Pasta do jogo/
├── NFS14.exe                      ← jogo instalado separadamente
├── dxgi.dll
└── Mod menu/
    └── offsets/
        └── telemetry_catalog.ini
```

Para remover o mod, feche o jogo, retire os dois arquivos instalados e restaure suas cópias anteriores. As preferências e os dados de carreira ficam em `%LOCALAPPDATA%\RivalsMod`. O arquivo `.reg` histórico é opcional e não faz parte da instalação.

## Controles padrão

| Tecla | Função |
| --- | --- |
| **Insert** | Abrir ou fechar o menu e liberar ou devolver o mouse |
| **F1** | Ocultar ou restaurar toda a interface do mod, mantendo a LAN ativa |
| **M** | Alternar o mapa ampliado, podendo também acionar o mapa do jogo |
| **F6 / F7 / F8** | Alternar veículos próximos, diagnóstico e desempenho, respectivamente |

Em **Interface**, ajuste posição, tamanho, cores e transparência. Em **Veículo e radar**, configure o alcance e os filtros. Em **Arcade**, acompanhe a carreira, treine drift, grave fantasmas e confira a telemetria. O [guia de pista](Mod%20menu/GUIA_14.md) detalha as provas e os testes.

## Mapa inteligente

Pressione **M**, arraste o mapa e use a roda ou **+ / –** para ampliar. Clique na estrada para calcular uma rota em laranja. Se faltar ligação entre os trechos, o mapa mostra apenas a distância direta. Em **Percurso do Arcade**, adicione até nove paradas e pressione **Navegar**.

Use **Minha posição**, escolha o tipo de local e pressione **Salvar local**. Oficinas, esconderijos e encontros dependem do cadastro manual. O mod avisa quando você voltar a passar perto. Os nomes e favoritos ficam neste PC. Em **Sala LAN**, a troca de estradas começa ativada e inclui trajetos anteriores. Desmarque **Compartilhar estradas** antes de entrar para ficar de fora.

![Prévia do mapa no ImGui com estradas e locais simulados](Mod%20menu/build/ESP_TESTS/mapa-15-10.png)

## Sala LAN

Atualize **todos os PCs para a 15.20** para trocar estradas. As salas da 14.60 são incompatíveis. Em uma rede privada de confiança, entre no mundo livre e abra **Insert → Sala LAN** com apelidos diferentes.

| Quem | O que fazer |
| --- | --- |
| Anfitrião | Selecionar **Criar sala** |
| Convidado | Selecionar **Procurar partida → Entrar na partida** |
| Convidado sem descoberta | Informar o IPv4 local do anfitrião e escolher **Entrar por IP** |

Já dá para dirigir juntos assim que a sala conectar. Para disputar uma prova, configure a corrida, confirme **Estou pronto** e aguarde a largada do anfitrião. Há suporte a até seis pilotos, com **Duelo** reservado a dois. Se a busca falhar, confira o firewall na rede privada e as portas UDP **39715** (sala) e **39716** (descoberta). A sala troca posição e dados da partida sem senha ou criptografia. Use apenas em rede de confiança.

**Queda de rede** — Parem os carros e mantenham a sala aberta. O cronômetro pausa por até 15 segundos acumulados por prova. O convidado tenta voltar automaticamente com seus pontos e checkpoints na mesma conexão. A física do jogo continua ativa durante a pausa.

**Campeonato e rivalidades** — Usem os mesmos apelidos e o mesmo PC como anfitrião para continuar a temporada. Em **Sala LAN → Campeonato e rivalidades**, cada PC mostra suas provas organizadas e confrontos diretos. **Nova temporada** mantém o histórico das rivalidades.

![Prévia simulada do fantasma com faróis, frenagem, drift e salto](Mod%20menu/build/ESP_TESTS/fantasma-15-00.png)

*Prévia simulada.* O modelo usa o último XYZ válido do outro PC e acompanha a inclinação do carro. A rotação das rodas, a frenagem, o drift e os saltos usam estimativas de telemetria. Cada jogo mantém seu próprio trânsito e sua física, sem colisões entre pilotos remotos. O alinhamento com a câmera em dois PCs ainda precisa de [validação em pista](Mod%20menu/GUIA_14.md#conferir-o-fantasma).

**Aparece no radar, mas sumiu da pista?** Confira **Câmera** na sala. Sem uma câmera válida, a exibição fica no radar e no mapa. A estimativa manual em **Câmera e posição** é identificada por `~`. A projeção ainda precisa de validação em dois PCs na pista.

## Desenvolver em outro PC

A pasta [skills](skills/) acompanha o clone e o ZIP do projeto. Ela reúne instruções, scripts e referências opcionais para desenvolvimento. O pacote `RivalsMod.zip` continua contendo apenas a DLL e o catálogo.

Instale Git e Visual Studio ou Build Tools com **Desenvolvimento para desktop com C++**, compilador MSVC x64, SDK do Windows e ferramentas CMake. ImGui e MinHook já estão em `Mod menu/deps`, com as licenças. A compilação e os testes locais funcionam sem instalar o jogo ou o TurboRivals.

No PowerShell, escolha uma pasta gravável de caminho curto, separada da instalação do jogo. Use uma conta com acesso ao repositório.

```powershell
git clone https://github.com/anonmy01/nfsrivalsmod.git
cd nfsrivalsmod
& '.\Mod menu\COMPILAR_LAN.cmd'
```

O script detecta o Visual Studio, compila o alvo `dxgi_lan` em Release x64 e roda os testes de velocidade, sessão e LAN local. Aguarde `[OK] Testes concluidos`. A nova DLL fica em `Mod menu/build/B2V13_LAN/dxgi.dll`. A DLL da raiz continua sendo a versão publicada. O jogo permanece intacto.

Abra a raiz clonada no Codex e peça para ler [a memória](Mod%20menu/MEMORIA.md) e [o progresso](Mod%20menu/PROGRESSO.md). O histórico descreve o PC de origem. Os arquivos de jogo, logs brutos, backups pessoais e caches de compilação ficam fora do Git.

| Para mexer em | Comece em `Mod menu/` |
| --- | --- |
| Menu, mouse, atalhos e HUD | `overlay.cpp`, `ui/hud_editor.h`, `ui/hud_settings.h` |
| Radar, câmera e fantasma | `core/radar.h`, `ui/panels_esp_live.cpp`, `ui/lan_ghost.h` |
| Sala, pilotos e provas | `modules/grid.h`, `modules/lan_race.cpp`, `ui/grid_panel.h` |
| Arcade e carreira | `core/arcade.h`, `core/career.h`, `ui/arcade_panel.h` |
| Física e telemetria | `core/driving.h`, `modules/telemetry_service.cpp`, `offsets/telemetry_catalog.ini` |
| Compilação e testes | `CMakeLists.txt`, `tests/`, `tools/`, `build/gen/`, `build/ESP_TESTS/` |

### Testar uma alteração

Depois da compilação, execute os testes de entrada e renderização em uma sessão gráfica do Windows. O último comando é opcional e usa Python 3 para testar os cálculos de câmera.

```powershell
& '.\Mod menu\build\ESP_TESTS\check_panel_input.bat'
& '.\Mod menu\build\ESP_TESTS\render_hud.bat'
py -3 '.\Mod menu\tests\test_camera_projection_rebuild.py'
```

Preserve `build/gen` e `build/ESP_TESTS`. Se precisar refazer o cache local, use uma pasta nova de compilação ou remova apenas `build/lan-native` com os processos de compilação fechados.

### Alternar de PC e publicar

1. Antes de começar em outra máquina, confira `git status` e rode `git pull --ff-only` com a árvore limpa. Se houver alterações locais, concilie-as com a `main` antes de continuar.
2. Ao concluir uma mudança, rode os testes relevantes, registre os resultados na memória e atualize o progresso. Mantenha o README alinhado aos controles e modos disponíveis.
3. Para uma nova versão, confira a versão no CMake e no catálogo antes de compilar. Depois dos testes, rode os comandos abaixo **na raiz do clone de desenvolvimento**. Eles atualizam a DLL distribuída e geram um ZIP com a DLL e o catálogo conferidos por SHA-256.

```powershell
Copy-Item -LiteralPath '.\Mod menu\build\B2V13_LAN\dxgi.dll' -Destination '.\dxgi.dll'
& '.\Mod menu\tools\empacotar.ps1' -Dll 'dxgi.dll'
```

4. Revise `git status`, selecione os arquivos da entrega e confira `git diff --cached --stat`. Faça o commit e envie com `git push origin main`. Confirme o envio antes de trocar de PC.

O verificador de atualização consulta o catálogo sem login e pode ficar indisponível em repositórios privados. Confira a versão no GitHub autenticado. As atualizações do projeto são enviadas ao concluir cada entrega, sem monitoramento automático das pastas.
