# Miku Presença: detector de presença que toca música (ESP32)

Projeto final da disciplina, UTFPR. Um ESP32 detecta pessoas com um sensor PIR, toca uma melodia no buzzer, mostra um rosto no OLED e envia o estado por MQTT. O Node-RED guarda os eventos em SQLite e mostra tudo em um dashboard.

## Vídeo de apresentação
LINK_DO_VIDEO

## Componentes
- ESP32 DevKit (ESP32-WROOM-32)
- Sensor de presença PIR HC-SR501
- Buzzer passivo
- 2 botões (MUDO e PARAR)
- Display OLED SSD1306 128x64 (I2C)

## Ligações (bancada)

| Componente | Pino do componente | Pino do ESP32 |
|---|---|---|
| PIR | VCC / OUT / GND | VIN (5V) / D34 / GND |
| Buzzer | + / − | D26 / GND |
| Botão MUDO | perna / perna diagonal | D32 / GND |
| Botão PARAR | perna / perna diagonal | D33 / GND |
| OLED | VCC / SDA / SCL / GND | D14 / D27 / D13 / GND |

Na bancada, o OLED é alimentado pelo GPIO D14. Na simulação, pelo pino 3V3.

## Critérios atendidos
1. **Entrada e saída:** PIR e botões (entrada); buzzer, OLED e LED da placa (saída).
2. **Periférico e interrupção:** PWM (LEDC) no buzzer, timer de hardware de 1 ms e interrupção externa no PIR.
3. **MQTT com Node-RED:** estado em `utfpr/FERNANDA/PR`, comandos em `utfpr/Ferzinha/Ola` (broker público HiveMQ).
4. **SQLite com Node-RED:** eventos gravados com data/hora, presença, música e mudo.
5. **Simulação no Wokwi:** `diagram.json` e `wokwi.toml`, ambiente `wokwi`.
6. **Bancada:** protótipo montado (ver `docs/`).
7. **Dashboard:** `http://localhost:1880/ui`.

## Como rodar
1. Instale no VS Code as extensões PlatformIO IDE e Wokwi Simulator.
2. Copie `src/secrets.example.h` para `src/secrets.h` e preencha o Wi-Fi (2,4 GHz).
3. Use o ambiente `esp32dev` para gravar na placa e `wokwi` para simular.
4. No Node-RED, instale `node-red-dashboard`, `node-red-node-sqlite`, `node-red-contrib-ui-led` e `node-red-node-ui-table`.
5. Importe `nodered/flows.json` e faça o Deploy. O banco fica em `C:/nr/miku.db`.

## Mensagens MQTT
- Estado: `{"presenca":1,"tocando":1,"mudo":0}`
- Comandos: `mudo_on`, `mudo_off`, `parar`

## Observações
- O HC-SR501 pode exigir ajuste dos potenciômetros de tempo e sensibilidade.
- A melodia é uma aproximação simples, não a transcrição de Ievan Polkka.

## Evidências
Prints e foto em `docs/`.