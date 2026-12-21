# JJ SmartPrice R · Firmware 0.1

Alvo: placa com tela integrada **ESP32-2432S028R** (ESP32-WROOM-32,
ILI9341, 320 × 240 na horizontal) e leitor **GM-861S** UART.
O firmware usa a tela sem touch. Confira o controlador da sua revisão.
Placas ST7789 ou ESP32-S3 exigem adaptar o driver e a pinagem.

## Ligações do leitor

| GM-861S | ESP32-2432S028R, revisão com GPIOs expostos |
| --- | --- |
| TXD, pino 5 | GPIO22 (RX do ESP32) |
| RXD, pino 4 | GPIO27 (TX do ESP32, opcional para somente receber) |
| GND, pino 3 | GND comum |
| VCC, pino 6 | 3,3 V regulados |
| D+ e D−, pinos 1 e 2 | Deixe livres |

Confira a revisão e os rótulos dos conectores antes de energizar.
O GM-861S usa 3,3 V. Não ligue o VCC do leitor ao pino de 5 V. Se
a placa não expuser 3,3 V adequados ao leitor, use alimentação
regulada separada de 3,3 V com GND comum. Configure o scanner por
seu manual em UART TTL, 9600 bps, 8N1, leitura automática e sufixo
CR ou LF (CRLF também é aceito). O firmware preserva zeros à esquerda.

## Gravar pela Arduino IDE

1. Extraia o ZIP. Abra `JJSmartPriceR/JJSmartPriceR.ino`.
2. Pelo Gerenciador de Placas, instale **esp32 by Espressif Systems**.
3. No Gerenciador de Bibliotecas, instale **Adafruit ILI9341**,
   **Adafruit GFX Library** e suas dependências, **ArduinoJson 7**
   e **TJpg_Decoder** (Bodmer). WiFi, WebServer, HTTPClient,
   Preferences e LittleFS vêm com o pacote ESP32.
4. Escolha **ESP32 Dev Module**, memória flash **4 MB**, uma
   partição com sistema de arquivos (por exemplo **Default 4MB with
   spiffs**, usada aqui pelo LittleFS), e a porta USB da placa.
5. Compile e envie. Use um cabo USB de dados.

## Configurar

1. Na inicialização sem configuração, a tela mostra o Wi‑Fi de
   configuração e uma senha própria do aparelho.
2. Conecte o celular a essa rede. Se o celular avisar que a rede
   não tem internet, permaneça conectado. Abra **http://192.168.4.1**.
3. Informe o Wi‑Fi de 2,4 GHz da loja, a senha, o endereço do
   servidor (ex.: **192.168.1.10:8780**) e o nome do terminal.
4. Se quiser, envie até três artes JPG baseline **320 × 192 px**,
   com até **64 KiB** cada. Use o restante da tela para a faixa
   “Passe o produto”. Onde faltar imagem, aparece uma mensagem.
5. Toque em **Salvar e reiniciar**. Para reabrir o portal,
   mantenha **BOOT** pressionado por três segundos com o terminal
   já ligado. Não segure BOOT enquanto liga ou reinicia a placa.

As imagens e o texto são gerenciados pelo portal de cada terminal.
O terminal alterna o carrossel a cada seis segundos. A fonte
embutida apresenta texto sem acentos. Imagens podem trazer
os acentos desenhados na própria arte.

## Teste com o JJ SmartPrice

O servidor usa HTTP na rede local. O ESP verifica `/api/status` e
envia leituras a `/api/price?code=...&id=...&terminal=...`. A
identificação é estável por placa e entra no registro do servidor
ao consultar. Use licença que permita estações de consulta pela API
HTTP e tenha vaga disponível. A modalidade exclusiva para
protocolos de terminais físicos pode recusar essa rota.
O terminal não mantém preços em cache quando fica offline.

Teste: passe o produto de demonstração **78911000**, depois um
código inexistente e desligue a conexão para conferir “Terminal
offline”. Para etiqueta de balança, configure o formato no servidor
e teste um produto pesável.

O código foi comparado com as rotas atuais do servidor e a compilação
para a placa e os testes em hardware ainda precisam ser realizados.
