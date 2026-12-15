# RivalsMod 15.00 — guia de pista

## Teste da física e telemetria

1. Em `Insert → Arcade → Telemetria`, ative **Mostrar física, RPM, marcha e nitro na pista**. Feche o menu com `Insert`.
2. Acelere em reta e depois freie. A aba mostra a redução da velocidade horizontal como frenagem e a aceleração lateral em g. O HUD mostra a desaceleração com sinal negativo.
3. Dê ré. O indicador usa o sentido do deslocamento. A marcha exibida para frente é estimada. O código do neutro continua em aberto.
4. Para marcar 100 pontos, derrape a partir de 70 km/h com ângulo entre 20° e 75° por 0,4 s. O intervalo entre prêmios é de 1,5 s. Compare uma subida comum e uma rampa. Salto e queda são estimados pela variação da velocidade vertical.
5. Compare RPM e trocas com o painel. Use nitro em três pulsos e uma vez até esgotar. Confira se a taxa em pontos percentuais por segundo fica negativa no consumo e positiva na recuperação. Repita com outro carro.
6. Em **Veículo e radar**, ative **Traçado, desnível e risco de colisão**. Observe os traçados em curvas. A projeção usa 1,5 s de movimento e o aviso considera até 2 s. Mudanças bruscas de direção podem alterar a previsão.

Abra o menu com `Insert`. `F1` oculta a interface e mantém a partida LAN e a telemetria ativas. `M` alterna o mapa ampliado. A tecla do mapa também pode acionar uma função do próprio jogo.

## Primeira volta sozinho

1. No mundo livre, abra **Arcade → Carreira** e escolha seu apelido. Cada 1.000 XP dão um nível. Os créditos pertencem ao mod. As duas missões diárias são percorrer 5 km e atingir 1.000 pontos. Cada uma rende 200 XP. O dia segue o relógio local do computador.
2. Em **Provas**, pare o carro, escolha 400, 800 ou 1.000 m e clique em **Arrancada**. Acelere acima de 5 km/h. A distância é integrada a partir da velocidade, então use uma reta. O tempo aparece em **Carreira → Conquistas e recordes**.
3. **Drift** conta as derrapagens estimadas durante um minuto. Em **Fugitivo**, mantenha 70 km/h perto de uma viatura a até 150 m. Após 3 segundos fora dessa condição, a tentativa termina. A proximidade serve como estimativa de perseguição.
4. Para **Exploração**, adicione pelo menos duas posições em **Provas → Exploração e percursos**. Deixe 60 m ou mais entre pontos consecutivos. Salve a rota e visite os pontos em qualquer ordem. Pressione `M` para conferir os locais restantes. O mapa usa a trajetória percorrida na sessão e a gravação carregada. O destino personalizado fica em **Veículo e radar → Marcar posição atual**.
5. Em **Arcade → Fantasma**, escolha uma vaga, grave e salve na chegada. Para o **Contrarrelógio**, carregue a volta, volte a menos de 20 m da largada e acelere. Passe pelos pontos roxos em ordem. As parciais mostram a diferença acumulada em segundos. Um valor negativo indica vantagem. A precisão depende da frequência das amostras e do raio de cada ponto.

## Jogar com seu pai

1. Com o jogo fechado nos dois PCs, faça backup da DLL e do catálogo anteriores. Extraia `RivalsMod.zip` do repositório ao lado de `NFS14.exe`, mantendo a estrutura das pastas. A LAN da 15.00 exige atualizar ambos. Na mesma rede privada de confiança, entrem no mundo livre e escolham apelidos distintos em **Insert → Sala LAN**. A sala usa nome, posição, orientação, efeitos, carro, velocidade, equipe, XP e dados da prova. Não há senha de sala.
2. Em um PC, clique em **Criar sala**. No outro, clique em **Procurar partida → Entrar na partida** ou digite o IPv4 do anfitrião e clique em **Entrar por IP**. Ambos levam à mesma sala. Para andar livremente basta entrar. Se falhar, confira a rede privada, UDP 39715 para a sala e UDP 39716 para descoberta.
3. Para o primeiro teste, escolham **Caçada**. Um marca **Polícia** e o outro fica como corredor. Os dois clicam em **Estou pronto**. O anfitrião inicia a contagem de cinco segundos. Fiquem parados e mantenham o jogo em foco. Avançar mais de 10 m antes da largada pode cancelar a prova. A polícia vence se capturar todos em até 90 s, ficando a menos de 18 m de cada um por dois segundos seguidos.
4. Na **Corrida**, o anfitrião marca de um a nove pontos na pista. O último é a chegada. Os convidados recebem o percurso e podem copiá-lo para Exploração. Alinhem os carros juntos, a pelo menos 80 m do primeiro ponto. Confirmem que estão prontos após editar o percurso. No **Rei da estrada**, vence quem liderar por mais tempo até o primeiro cruzar a chegada ou até completar 60 segundos.
5. Usem **Próxima rodada** para continuar. O anfitrião guarda os pontos por apelido entre salas. Os carros remotos são projeções sem colisão física e cada PC mantém seu próprio tráfego.
6. Para o **Duelo**, fiquem em dois e marquem o percurso como na Corrida. A próxima rodada inverte os pontos até um dos pilotos somar duas vitórias. Empate não soma vitória. O histórico guarda os tempos das corridas e duelos concluídos pelos dois.

### Retomar uma prova e conferir o campeonato

- Depois do primeiro ponto de uma corrida com pelo menos dois pontos, parem os carros. Se o convidado perder a rede por alguns segundos, deixem a sala e o jogo abertos. Ao recuperar a mesma conexão, confiram o número do próximo ponto, a equipe e o tempo. A reconexão é automática.
- A pausa do cronômetro soma até 15 segundos por prova, inclusive na contagem. Os carros continuam se movendo no jogo. Depois desse limite o relógio volta a correr. Fechar o jogo ou a sala, trocar de anfitrião ou mudar o endereço ou a porta do convidado pode impedir a retomada.
- Terminem a prova e esperem os dois PCs exibirem o resultado. Recriem a sala no mesmo PC com os mesmos apelidos. Em **Sala LAN → Campeonato e rivalidades**, confiram os pontos do anfitrião e o confronto direto em cada PC. Empates entre dois pilotos não contam como vitória de um sobre o outro.
- Cada PC guarda até 32 apelidos em `%LOCALAPPDATA%\RivalsMod\interface.dat.liga`. **Nova temporada** zera o placar local da temporada e preserva as rivalidades. Trocar de anfitrião muda o placar em uso.

### Conferir o fantasma

Desative **Estimar pelo carro se faltar câmera (~)**. Deixe um carro parado ao lado de uma placa, com o jogo em foco. No outro PC, confira em **Carros e conexão** se o XYZ do piloto parado permanece igual. Observe o alinhamento com a placa a 90, 69 e 22 m. Passe por ele e olhe para trás. O modelo deve sair da imagem quando estiver fora do campo de visão e voltar junto à placa quando a câmera apontar para ela. Radar e mapa continuam usando o mesmo ponto. Uma amostra com idade estimada a partir de 250 ms deixa de aparecer.

Troquem de posição e testem uma curva, uma frenagem e uma rampa. Observem inclinação, rodas, lanternas, fumaça de drift e suspensão durante o salto. A rotação das rodas e os efeitos são estimados a partir da telemetria. Se o modelo se deslocar em relação à placa, registrem a distância, o XYZ e o campo **Câmera** junto com o print.

Em **Sala LAN**, confira o campo **Câmera**. A matriz do jogo tem prioridade. **Pose + FOV do jogo** reconstrói a perspectiva e precisa de validação em pista. Ajuste a escala em **Câmera e posição → Zoom da projeção**. Se aparecer **Sem câmera / só radar**, aguarde em pista com o jogo em foco. A opção **Estimar pelo carro se faltar câmera (~)** é manual e pode deslocar o desenho em curvas ou ao olhar para trás. O desenho não detecta paredes ou outros obstáculos.

## Transferir gravações e conferir desempenho

- Em **Arcade → Fantasma → Compartilhar gravação**, exporte, copie `%LOCALAPPDATA%\RivalsMod\interface.dat.troca.volta` para a mesma pasta do outro PC e importe. Escolha uma vaga e clique em **Copiar para a vaga escolhida** para manter a gravação.
- Em **Desempenho → Diagnóstico do mod e comparação de FPS**, zere as medições e faça o mesmo percurso duas vezes com o menu fechado. Use `F1` na segunda passagem. A comparação mede o custo de exibir a interface com o mod carregado.
- Em **Arcade → Telemetria**, habilite os instrumentos e observe aceleração, trocas de marcha, consumo e recarga do nitro. Compare com o painel do jogo. A marcha é estimada e ainda precisa de validação visual. Ré e neutro ainda não foram identificados.
- As preferências ficam em `%LOCALAPPDATA%\RivalsMod`. O mod tenta recuperar a cópia anterior `.bak` quando o arquivo principal não pode ser lido. As estatísticas são gravadas periodicamente. Aguarde pelo menos 15 s após uma alteração antes de encerrar o jogo.
