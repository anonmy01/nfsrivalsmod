# RivalsMod 16.00 a 16.40

As cinco versões são cumulativas. A branch dev/16.40 é para desenvolvimento. A instalação local continua na 15.90. O alerta do Defender sobre o ZIP anterior ainda precisa ser esclarecido. Mantenha o arquivo em quarentena.

## 16.00 — LAN 5.0
A posição dos pilotos no radar e na visualização 3D usa a mesma interpolação. O tempo de suavização se adapta ao intervalo e à variação entre pacotes. A lista da sala mostra essas medidas. A representação remota continua sendo a do mod.

## 16.10 — Salas
Dê um nome à sala e filtre as partidas encontradas. Se o anfitrião reiniciar e abrir outra sala no mesmo IP, confirme a troca em **Entrar na nova sala**. A troca limpa o estado de pronto. A prova anterior não é transferida.

## 16.20 — Interface 4.0
Em **Ajustes**, escolha Gelo, Lima ou Rubi, personalize as cores e reduza as animações da navegação e do interruptor. O zoom do menu vale para a sessão, de 82% a 125%, respeitando os limites de tela.

## 16.30 — Telemetria
Em **Gráficos ao vivo**, passe o mouse para conferir velocidade e aceleração nos últimos 30 segundos. A série reinicia ao trocar de veículo ou perder continuidade. Compare os recordes salvos por modelo em velocidade máxima, 0–100, 0–200, 100–200 e distância de frenagem de 100 a 0.

## 16.40 — GPS e exploração
Em **Mapa → GPS e exploração**, use **Salvar aqui** ao visitar uma oficina ou esconderijo. Os pontos são manuais. **Ir** escolhe o local salvo mais próximo em linha reta daquela categoria. OFI e ESC indicam os pontos ao alcance do radar. A distância exibida é em linha reta. O traçado segue a rede conhecida quando há conexão. Sem rota, GPS direto indica apenas o destino. Avisos de colisão e aproximação têm prioridade.

**Explorar fim de trecho** procura a ponta conectada mais próxima a pelo menos 150 m. Ela pode ser um beco sem saída. A quilometragem soma os trechos únicos do mapa, inclusive os compartilhados.

## Validação
Em Windows x64 com Visual Studio C++, SDK do Windows e CMake, COMPILAR_LAN.cmd compila em build/LAN_1640 e executa testes de velocidade, sessão e LAN. Os testes locais usam dados simulados, renderização DirectX e rede de loopback. Ainda falta conferir em pista com dois PCs, inclusive perda de conexão, troca de sala e orientação do GPS.
