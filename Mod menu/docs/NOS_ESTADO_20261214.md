# Estado do nitro nas capturas de 11 e 12 de dezembro de 2026

As oito capturas foram gravadas em 11 e 12 de dezembro e analisadas em 14/12/2026. A referência de cada deslocamento é o início do bloco `S` de `ClientNOSComponent` descrito em `NITRO_FOLLOWUP_20261212.md`. Os valores são específicos do material arquivado do Rivals x64.

## Resultado

O campo `float32 S+0x4C0` reproduziu como `0.0` ou `1.0` o estado inteiro `S+0x2E0` nas 1.542 observações estáveis. Foram 233 casos de estado 1 e 1.309 de estado 0. É um candidato a indicador de uso do nitro. A coincidência entre campos internos ainda precisa de comparação com o efeito na pista.

| Conjunto | Observações estáveis | Estado 1 | Divergências em +0x4C0 | Divergências usando +0x2E8 > 0 |
| --- | ---: | ---: | ---: | ---: |
| Monitor, veículo selecionado | 481 | 46 | 0 | 0 |
| Monitor, demais veículos | 903 | 168 | 0 | 5 |
| Cinco capturas anteriores `research` | 158 | 19 | 0 | 1 |

O candidato apareceu ao comparar os campos do veículo selecionado nos três monitores. As demais observações serviram para conferir a relação. Os três monitores incluem 26 nomes de modelos. As 481 observações selecionadas são todas do Koenigsegg One:1. Os números contam observações repetidas por veículo, sem estimar quantas ativações distintas ocorreram.

Em quatro observações estáveis dos monitores, o estado era 1 com reserva zero. Em 522, o acumulador `+0x2EC` era positivo mesmo com a reserva cheia e estado 0. Evitar inferir efeito físico ou recarga efetiva só por esses sinais. A fração `+0x510` coincidiu com `+0x2F0 / 15` dentro de `1e-5` em todo o conjunto. A capacidade de outros veículos e configurações pode variar.

## Reprodução

Na raiz do jogo, em PowerShell 7.2 ou superior, executar `& '.\Mod menu\tools\conferir_estado_nos.ps1' | Format-Table`. O script lê apenas arquivos locais de `docs/logs` e aceita `-Pasta` para outro conjunto. Usa os monitores JSONL para evitar contar também suas cópias JSON. Filtra por `vtable_rva 0x1540750`, gerenciador e veículo estáveis e bloco de 1.384 bytes. Foram excluídas 12 observações. O monitor 134955 foi interrompido e contribui apenas com linhas preservadas.

Os monitores usados foram `20261211_2334`, `20261212_133615` e `20261212_134955`. As capturas `research_20261211` com blocos elegíveis foram `221318`, `221444`, `221606`, `222611` e `233245`.

## Próxima validação individual

Comparar a barra e o efeito visual do carro selecionado com os campos no mesmo relógio. Fazer três usos curtos separados, um uso contínuo até esgotar e uma tentativa com a reserva vazia. Repetir com outro modelo. Nos três monitores o menor intervalo entre observações consecutivas válidas do mesmo carro selecionado e componente foi de cerca de 1,87 s. Isso deixa usos curtos entre leituras sem registro. A duração e o instante exato de ativação continuam em aberto.
