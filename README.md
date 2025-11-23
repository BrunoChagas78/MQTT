# HealthIoT – Monitoramento de Sinais Vitais com MQTT

Projeto desenvolvido para a disciplina **Objetos Inteligentes Conectados (IoT) – Mackenzie**, alinhado ao **ODS 3 – Saúde e Bem-Estar**.

O protótipo simula um dispositivo vestível que:
- lê **temperatura** (BME280),
- lê um “**batimento cardíaco**” (potenciômetro simulando BPM),
- envia os dados pela internet via **MQTT**,
- aciona um **buzzer** quando os valores saem da faixa segura.

Toda a solução foi implementada e testada no simulador **Wokwi** com um **ESP32 DevKit** virtual.

---

## 1. Hardware (simulado no Wokwi)

- **ESP32 DevKit V1**
- **BME280 (I2C)** – SDA em GPIO 21, SCL em GPIO 22, alimentação 3V3 e GND  
- **Potenciômetro** – sinal em GPIO 34, alimentação 3V3 e GND  
- **Buzzer** – sinal em GPIO 26, GND no GND do ESP32  

Conexões completas estão descritas no arquivo `diagram.json`.

---

## 2. Software

- Linguagem: **Arduino C/C++**
- Placa: **ESP32 Dev Module**
- Bibliotecas principais:
  - `WiFi.h` – conexão Wi-Fi
  - `PubSubClient.h` – cliente MQTT
  - `Wire.h` – I2C
  - `Adafruit_BME280.h`, `Adafruit_Sensor.h` – leitura do BME280

O código-fonte está no arquivo `sketch.ino`.

---

## 3. Comunicação MQTT

O ESP32 atua como cliente MQTT e utiliza, por padrão, um broker público  
(ex.: `broker.hivemq.com:1883` ou `test.mosquitto.org:1883`).

**Tópicos de publicação**

- `iot/health/temp`  
  - `{"value": <temperatura_celsius>}`
- `iot/health/bpm`  
  - `{"value": <bpm_estimado>}`
- `iot/health/alert`  
  - Ex.: `{"tempHigh": true}`, `{"bpmHigh": true}`, ou ambos

**Controle do buzzer**

- Assinatura: `iot/health/buzzer/cmd` (`"ON"`, `"OFF"`, `"1"`, `"0"`)  
- Publicação de estado: `iot/health/buzzer/state` (`"ON"` / `"OFF"`)

---

## 4. Lógica de funcionamento

1. ESP32 conecta à rede `Wokwi-GUEST` e ao broker MQTT.
2. A cada ~5 s:
   - lê temperatura do BME280;
   - lê o valor analógico do potenciômetro (0–4095) e mapeia para **50–140 BPM**;
   - publica os valores em `iot/health/temp` e `iot/health/bpm`.
3. Se temperatura > **37,8 °C** ou BPM > **110**:
   - o buzzer emite múltiplos bipes de alerta;
   - é publicado um JSON de alerta em `iot/health/alert`.
4. O buzzer também pode ser ligado/desligado remotamente via `iot/health/buzzer/cmd`.

---

## 5. Como executar no Wokwi

1. Abrir o projeto no Wokwi:  
   `https://wokwi.com/projects/446107294468892673`
2. Conferir os arquivos:
   - `sketch.ino` – firmware do ESP32
   - `diagram.json` – diagrama do circuito
   - `libraries.txt` – bibliotecas usadas
3. Clicar em **Play** para iniciar a simulação.
4. Ajustar o potenciômetro para simular variação de BPM e observar o acionamento do buzzer  
   (o Wokwi mostra um ícone de nota musical quando o atuador é ativado).

---

## 6. Visualizar mensagens MQTT (opcional)

Quando a rede permitir, utilizar um cliente MQTT (por exemplo, HiveMQ Web Client ou outro):

- Conectar ao broker configurado no código (`broker.hivemq.com:1883` ou `test.mosquitto.org:1883`);
- Assinar `iot/health/#` para ver temperatura, BPM e alertas;
- Publicar em `iot/health/buzzer/cmd` para ligar/desligar o buzzer remotamente.

---

## 7. Estrutura do repositório

```text
.
├─ sketch.ino       # Código-fonte do ESP32
├─ diagram.json     # Diagrama do circuito (Wokwi)
├─ libraries.txt    # Bibliotecas utilizadas
└─ README.md
