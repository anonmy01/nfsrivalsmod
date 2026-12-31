<div align="center">

# RIVALSMOD — Guia de pista

**MANUAL DO PILOTO · 15.90**

![Versão](https://img.shields.io/badge/VERS%C3%83O-15.90-E63946?style=flat-square)
![LAN](https://img.shields.io/badge/LAN-at%C3%A9%206%20pilotos-087F68?style=flat-square)

[Guia da LAN 15.90](docs/LAN_1590.md) · [README e instalação](../README.md) · [Baixar mod](../RivalsMod.zip)

</div>

---

Este manual reúne os controles, modos de jogo, navegação, provas solo, multiplayer e procedimentos de validação. Para instalar ou atualizar, consulte o [README](../README.md).

## Navegação do manual

| Jogar | Testar o mod |
| --- | --- |
| [Começo rápido](#começo-rápido) | [Física e telemetria](#teste-da-física-e-telemetria) |
| [Modos de jogo](#modos-de-jogo) | [Fantasma](#conferir-o-fantasma) |
| [Mapa inteligente](#mapa-inteligente) | [Desempenho](#conferir-o-desempenho) |
| [Primeira volta sozinho](#primeira-volta-sozinho) | |
| [Jogar com um amigo](#jogar-com-um-amigo) | |
| [Transferir gravações](#transferir-gravações) | |

## Começo rápido

1. Abra o jogo e entre no mundo livre.
2. Pressione **Insert**. O menu abre e o mouse é liberado. Se nada aparecer, pressione **F1** antes.
3. Para ver os instrumentos na pista, vá em **Início → Arcade → Telemetria** e ative **Mostrar física, RPM, marcha e nitro na pista**.
4. Para jogar em rede, abra **Sala LAN** e escolha um apelido. Um cria a sala e o outro entra.
5. Pressione **Insert** de novo para fechar o menu e voltar a dirigir.

| Tecla | Função |
| --- | --- |
| **Insert** | Abrir ou fechar o menu |
| **F1** | Ocultar ou mostrar a interface (a LAN e a telemetria continuam ativas) |
| **M** | Mapa ampliado (pode também acionar uma função do jogo) |

## Modos de jogo

### Sozinho — em Início → Arcade → Provas

| Modo | Objetivo | Como funciona |
| --- | --- | --- |
| **Arrancada** | Fazer o menor tempo | 400, 800 ou 1.000 m |
| **Drift** | Somar derrapagens | Dura um minuto |
| **Fugitivo** | Continuar em fuga | 70 km/h a até 150 m de uma viatura |
| **Exploração** | Visitar os pontos salvos | Qualquer ordem |
| **Contrarrelógio** | Superar uma volta gravada | Pontos em ordem |

### Em rede — na Sala LAN

| Modo | Pilotos | Como se ganha |
| --- | --- | --- |
| **Caçada** | Até 6 | A polícia vence se capturar todos em até 90 s |
| **Corrida** | Até 6 | O último ponto marcado é a chegada |
| **Rei da estrada** | Até 6 | Liderar por mais tempo |
| **Duelo** | 2 | O primeiro a somar duas vitórias |

## Mapa inteligente

### Montar o mapa

1. Dirija no mundo livre por duas ruas que se cruzam.
2. Espere pelo menos cinco segundos depois de percorrê-las.
3. Pressione `M`. O traçado deve aparecer.
4. Feche e reinicie o jogo. O traçado deve continuar lá.

### Navegar

- **Mover e ampliar:** arraste com o botão esquerdo; use a roda ou `+` e `–`.
- **Centralizar:** volta a seguir o carro.
- **Girar com o carro:** usa a orientação do veículo, quando disponível.
- **Fechar:** `M` fecha o mapa e `F1` oculta a interface. O mouse deve voltar para o jogo.

Clique em uma estrada para traçar a rota. O caminho conhecido aparece em laranja no mapa e, com o traçado ativado, no radar. Sem ligação conhecida, o painel mostra a distância em linha reta.

### Salvar locais

1. Pare ao lado da oficina, do esconderijo ou do ponto de encontro.
2. Use **Minha posição**, dê um nome e escolha o tipo.
3. Clique em **Salvar local**.

Com o traçado ativo, o HUD mostra o local salvo mais próximo, a menos de 55 m e com até 5 m de diferença de altura. Clique no nome na lista para voltar a ele. Os locais oficiais do jogo não vêm cadastrados.

### Rota com várias paradas

1. Clique em um destino.
2. Escolha **Percurso do Início → Arcade → Adicionar destino**. Repita até nove vezes, com pelo menos 60 m entre paradas.
3. Clique em **Navegar**. A rota avança quando você chega a até 25 m de cada parada.

**Desfazer** retira o último ponto e **Limpar** cancela a navegação. As quatro vagas de arquivo ficam em **Início → Arcade → Provas → Exploração e percursos**.

### Compartilhar estradas

Antes de entrar na sala, percorram caminhos diferentes. **Compartilhar estradas** vem ligada e envia também os trechos anteriores. Favoritos e nomes ficam só no seu PC. Desative antes de entrar se não quiser enviar nem receber. Desativar depois não apaga o que já foi trocado.

### Limites

- O cálculo usa os trechos percorridos nos dois sentidos e não conhece regras de trânsito.
- As células medem 8 m no plano e 3 m em altura. Vias muito próximas podem se misturar, e o clique escolhe a mais próxima no plano.
- O arquivo `%LOCALAPPDATA%\RivalsMod\interface.dat.mapa` comporta 150 mil trechos e 128 locais.
- O mod salva a cada cinco segundos e ao editar locais, com cópia `.bak`. Um fechamento brusco pode perder os últimos segundos.
- A volta carregada aparece em roxo.

![Prévia do mapa inteligente](build/ESP_TESTS/mapa-15-10.png)

*Prévia do mapa com dados simulados.*

## Primeira volta sozinho

### Carreira

Em **Início → Arcade → Carreira**, escolha seu apelido. Cada 1.000 XP valem um nível, e os créditos pertencem ao mod. São duas missões por dia, cada uma com 200 XP: percorrer 5 km e atingir 1.000 pontos. O dia segue o relógio do computador.

### Arrancada

1. Em **Provas**, pare o carro.
2. Escolha a distância e clique em **Arrancada**.
3. Acelere acima de 5 km/h, de preferência em uma reta, pois a distância é calculada pela velocidade.

O tempo aparece em **Carreira → Conquistas e recordes**.

### Drift e Fugitivo

- **Drift:** conta as derrapagens estimadas durante um minuto.
- **Fugitivo:** mantenha 70 km/h a até 150 m de uma viatura. Após 3 segundos fora dessa condição, a tentativa termina. A proximidade é só uma estimativa de perseguição.

### Exploração

1. Em **Provas → Exploração e percursos**, adicione pelo menos duas posições, a 60 m ou mais uma da outra.
2. Salve a rota.
3. Visite os pontos em qualquer ordem. `M` mostra os que faltam.

### Contrarrelógio

1. Em **Início → Arcade → Fantasma**, escolha uma vaga, grave e salve na chegada.
2. Carregue a volta.
3. Volte a menos de 20 m da largada e acelere.
4. Passe pelos pontos roxos em ordem.

As parciais mostram a diferença em segundos. Valor negativo significa vantagem. A precisão depende da frequência das amostras e do raio de cada ponto.

## Jogar com um amigo

### Preparar

1. Com o jogo fechado nos dois PCs, façam backup da DLL e do catálogo.
2. Extraiam o `RivalsMod.zip` ao lado de `NFS14.exe`, mantendo as pastas. Usem a 15.90 nos dois.
3. Conectem os PCs à mesma rede privada de confiança.

> [!WARNING]
> A sala **não tem senha nem criptografia**. Ela troca nome, posição, orientação, efeitos, carro, velocidade, equipe, XP e dados da prova.

### Entrar na sala

1. Entrem no mundo livre e abram **Insert → LAN** com apelidos diferentes.
2. Um clica em **Criar sala**.
3. O outro clica em **Procurar partida → Entrar na partida**, ou digita o IPv4 do anfitrião e clica em **Entrar por IP**.

Para só andar junto, basta entrar. Se falhar, confiram a rede privada e as portas UDP 39715 (sala) e 39716 (descoberta).

### Caçada (boa para o primeiro teste)

1. Um marca **Polícia** e o outro fica como corredor.
2. Os dois clicam em **Estou pronto**.
3. O anfitrião inicia a contagem de cinco segundos.
4. Fiquem parados, com o jogo em foco. Avançar mais de 10 m antes da largada pode cancelar a prova.

A polícia vence se capturar todos em até 90 s, ficando a menos de 18 m de cada um por dois segundos seguidos.

### Corrida e Rei da estrada

1. O anfitrião marca de um a nove pontos na pista. O último é a chegada.
2. Os convidados recebem o percurso e podem copiá-lo para Exploração.
3. Alinhem os carros, a pelo menos 80 m do primeiro ponto.
4. Confirmem **Estou pronto** depois de qualquer edição no percurso.

No **Rei da estrada**, vence quem liderar por mais tempo até o primeiro cruzar a chegada ou até completar 60 segundos.

### Duelo

Fiquem só os dois e marquem o percurso como na Corrida. A cada rodada os pontos se invertem, até alguém somar duas vitórias. Empate não conta. O histórico guarda os tempos de corridas e duelos concluídos pelos dois.

Usem **Próxima rodada** para continuar. O anfitrião guarda os pontos por apelido entre salas. Os carros remotos são projeções, sem colisão, e cada PC mantém o próprio tráfego.

### Se a conexão cair

> [!IMPORTANT]
> A retomada vale para corridas com dois pontos ou mais, depois do primeiro ponto.

1. Parem os carros e deixem a sala e o jogo abertos.
2. A reconexão é automática.
3. Ao voltar, confiram o próximo ponto, a equipe e o tempo.

O cronômetro pausa por até 15 segundos somados por prova, inclusive na contagem. Se o anfitrião sair de vez, escolham um único convidado para clicar em **Assumir como anfitrião** após cerca de cinco segundos. Isso cria outra sala com o percurso e a modalidade. A prova é cancelada e os outros pilotos precisam entrar de novo.

### Campeonato

1. Terminem a prova e esperem o resultado aparecer nos dois PCs.
2. Recriem a sala no mesmo PC, com os mesmos apelidos.
3. Em **Sala LAN → Campeonato e rivalidades**, confiram os pontos e o confronto direto.

Cada PC guarda até 32 apelidos em `%LOCALAPPDATA%\RivalsMod\interface.dat.liga`. **Nova temporada** zera o placar local e mantém as rivalidades. Trocar de anfitrião muda o placar em uso.

## Transferir gravações

1. Em **Início → Arcade → Fantasma → Compartilhar gravação**, exporte.
2. Copie `%LOCALAPPDATA%\RivalsMod\interface.dat.troca.volta` para a mesma pasta do outro PC.
3. Importe, escolha uma vaga e clique em **Copiar para a vaga escolhida**.

---

## Validação técnica

As seções abaixo são para quem está **testando o mod**. Os procedimentos são verificações em pista, não uma garantia de funcionamento em todos os computadores.

## Teste da física e telemetria

Ative os instrumentos em **Início → Arcade → Telemetria** e feche o menu.

| Faça | Confira |
| --- | --- |
| Acelere em reta e freie | A frenagem (queda da velocidade) e a força lateral em g. O HUD mostra a desaceleração com sinal negativo |
| Dê ré | O indicador segue o sentido do deslocamento. A marcha para frente é estimada e o neutro ainda não é identificado |
| Derrape a 70 km/h ou mais, entre 20° e 75°, por 0,4 s | Ganho de 100 pontos, com intervalo de 1,5 s entre prêmios |
| Compare uma subida e uma rampa | Salto e queda são estimados pela velocidade vertical |
| Troque de marcha | RPM e trocas comparados com o painel do jogo |
| Use nitro em três pulsos e uma vez até esgotar, em dois carros | Taxa negativa no consumo e positiva na recuperação |
| Em **Veículo e radar**, ative **Traçado, desnível e risco de colisão** e faça curvas | A projeção usa 1,5 s de movimento e o aviso considera até 2 s. Mudanças bruscas podem alterar a previsão |

## Conferir o fantasma

Precisa de dois PCs.

![Prévia simulada do fantasma](build/ESP_TESTS/fantasma-15-00.png)

*Prévia simulada; o alinhamento em pista ainda precisa de validação.*

1. Desative **Estimar pelo carro se faltar câmera (~)**.
2. Deixe um carro parado ao lado de uma placa, com o jogo em foco.
3. No outro PC, confira em **Carros e conexão** se o XYZ do piloto parado não muda.
4. Observe o alinhamento com a placa a 90, 69 e 22 m.
5. Passe por ele e olhe para trás. O modelo deve sumir fora do campo de visão e voltar junto à placa.

Depois troquem de posição e testem curva, frenagem e rampa. Observem inclinação, rodas, lanternas, fumaça de drift e suspensão no salto (rodas e efeitos são estimados). Se o modelo se deslocar, anotem a distância, o XYZ e o campo **Câmera**, junto com um print.

Radar e mapa usam o mesmo ponto. Uma amostra com idade estimada a partir de 250 ms deixa de aparecer.

**Campo Câmera, na Sala LAN:**

- A matriz do jogo tem prioridade.
- **Pose + FOV do jogo** reconstrói a perspectiva e ainda precisa de validação em pista. A escala é ajustada em **Câmera e posição → Zoom da projeção**.
- **Sem câmera / só radar:** espere em pista, com o jogo em foco.
- A estimativa pelo carro é manual e pode deslocar o desenho em curvas ou ao olhar para trás. O desenho não detecta paredes nem obstáculos.

## Conferir o desempenho

1. Em **Desempenho → Diagnóstico do mod e comparação de FPS**, zere as medições.
2. Faça um percurso com o menu fechado.
3. Repita o percurso com a interface oculta (**F1**).

A diferença mostra o custo de exibir a interface com o mod carregado.

As preferências ficam em `%LOCALAPPDATA%\RivalsMod`. O mod tenta recuperar a cópia `.bak` se o arquivo principal não puder ser lido. As estatísticas são gravadas de tempos em tempos: espere pelo menos 15 s após uma mudança antes de fechar o jogo.

---

[Voltar ao topo](#rivalsmod--guia-de-pista) · [README](../README.md) · [Progresso técnico](PROGRESSO.md)
