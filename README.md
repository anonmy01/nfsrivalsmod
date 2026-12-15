# Need for Speed Rivals · Mod LAN

Veja corredores e policiais no radar, personalize os painéis do jogo e dispute uma corrida com outro piloto na mesma rede local.

[![Baixar DLL — última versão](https://img.shields.io/badge/Baixar_DLL-%C3%9Altima_vers%C3%A3o-16803D?style=for-the-badge&logo=github&logoColor=white)](https://github.com/anonmy01/nfsrivalsmod/raw/refs/heads/main/dxgi.dll)
[![Baixar ZIP — mod completo](https://img.shields.io/badge/Baixar_ZIP-Mod_completo-0969DA?style=for-the-badge&logo=github&logoColor=white)](https://github.com/anonmy01/nfsrivalsmod/archive/refs/heads/main.zip)

**[Traduções para o jogo](https://www.mediafire.com/file/cww992qknoh94wx/Loc.rar/file)** (Loc.rar no MediaFire)

**Primeira instalação?** Baixe o **ZIP**. Ele inclui a DLL e o catálogo de telemetria nas pastas corretas. Você precisa ter o jogo para Windows 64 bits instalado separadamente.

**Já usa o mod?** O botão **Baixar DLL** aponta para a `dxgi.dll` mais recente publicada na branch `main`. Se o catálogo também mudou ou você estiver em dúvida, use o ZIP para atualizar os dois arquivos juntos.

## Instalação e atualização

1. Feche o jogo e abra a pasta que contém `NFS14.exe`.
2. Se já houver uma `dxgi.dll` ou um `telemetry_catalog.ini`, guarde uma cópia de cada arquivo fora da pasta do jogo. Se a DLL pertencer a outro mod, verifique a compatibilidade antes de substituí-la.
3. **Com o ZIP**, extraia o arquivo, abra a pasta `nfsrivalsmod-main` e copie `dxgi.dll` e a pasta `Mod menu` para a pasta do jogo. **Com a DLL avulsa**, substitua somente a `dxgi.dll` ao lado de `NFS14.exe`.
4. Confira se os arquivos ficaram assim e abra o jogo normalmente. Pressione **Insert** para abrir o menu do mod.

```text
Pasta do jogo/
├── NFS14.exe                 (já instalado)
├── dxgi.dll
└── Mod menu/
    └── offsets/
        └── telemetry_catalog.ini
```

> A pasta `nfsrivalsmod-main` serve apenas para a extração. Se ela estiver entre `NFS14.exe` e `dxgi.dll`, mova o conteúdo dela um nível acima.

## Controles e painéis

| Tecla | O que faz |
| --- | --- |
| **Insert** | Abre ou fecha o menu do mod. |
| **F1** | Oculta toda a interface do mod e fecha o menu. Pressione de novo para restaurar os painéis. |
| **F6** | Mostra ou oculta a lista de veículos próximos. |
| **F7** | Mostra ou oculta o diagnóstico. |
| **F8** | Mostra ou oculta os painéis de desempenho. |

Em **Interface → Editar posições**, arraste um painel para movê-lo ou puxe o canto inferior direito para mudar o tamanho. Selecione **Concluir** para voltar ao menu. A página **Interface** também permite ajustar cores e transparência. As preferências visuais são salvas automaticamente em cada PC.

Em **Veículo e radar**, escolha a orientação, o alcance e os filtros para corredores e policiais. A lista completa fica nessa página. Durante a corrida, o painel compacto mostra os veículos mais próximos.

## Corrida LAN em dois PCs

Instale a mesma versão do mod nos dois computadores, conecte-os à mesma rede privada e entre no mundo livre com os dois carros. Em cada PC, abra **Insert → Corrida LAN** e selecione **Atualizar endereços** para consultar o IPv4 local.

| Computador | Papel | Campo **IP do outro PC** |
| --- | --- | --- |
| PC 1 | Anfitrião | IPv4 do PC 2 |
| PC 2 | Convidado | IPv4 do PC 1 |

Clique em **Conectar** nos dois PCs. Quando aparecer **Outro piloto conectado**, procure o ponto LAN no radar.

### Ver o outro piloto na pista

Ative **Carro fantasma na pista** nos dois PCs e use a câmera externa atrás do carro. Se aparecer `LAN ~`, a posição é aproximada. Em **Ajustar carro fantasma**, regule o campo de visão, a altura e a inclinação para a sessão atual.

O fantasma é uma silhueta translúcida do outro piloto. Cada jogo simula seu próprio trânsito, polícia e física. O modelo original do carro e as colisões entre os pilotos não são sincronizados.

### Iniciar uma corrida

1. O anfitrião dirige até o destino e seleciona **Marcar chegada aqui**.
2. Os dois voltam ao ponto de largada e param a menos de **40 m** um do outro e a pelo menos **100 m** da chegada.
3. O anfitrião seleciona **Largar em 5 segundos**. Aguardem a contagem antes de acelerar.

## Dúvidas frequentes

**O menu não abre com Insert.** Pressione **F1** para voltar a exibir a interface e tente **Insert** novamente. Enquanto a interface está oculta, os atalhos **Insert** e **F6** a **F8** ficam bloqueados. Confira também a posição da DLL na pasta do jogo.

**Aparece “Aguardando o outro PC”.** Confira os endereços e os papéis na tabela. A conexão usa **UDP 39714**. Se o Firewall do Windows solicitar acesso, permita o jogo apenas na rede privada. Use uma rede de confiança, pois os dados da corrida são transmitidos sem autenticação ou criptografia.

**O outro piloto aparece no radar, mas o fantasma não aparece.** Confira se os dois estão dirigindo, se usam a mesma versão e se a opção do fantasma está marcada. Se a câmera estiver indisponível, ative **Ajustar carro fantasma → Estimar câmera quando indisponível**.

**Como desinstalo?** Feche o jogo, retire a `dxgi.dll` deste mod da pasta do jogo e restaure os arquivos anteriores, se houver. Se o catálogo foi instalado apenas para este mod, retire também `Mod menu/offsets/telemetry_catalog.ini`.
