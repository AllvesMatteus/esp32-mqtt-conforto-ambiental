<p align="center">
  <img src="assets/MCK_horizontal_vermelho.png" alt="Universidade Presbiteriana Mackenzie" width="260" />
</p>

<h1 align="center">Monitoramento de Conforto Ambiental com ESP32 e MQTT</h1>

<p align="center">
  <b>Protótipo de Internet das Coisas (IoT) para apoio à saúde respiratória alinhado ao ODS 3 (Saúde e Bem-Estar)</b>
</p>

<p align="center">
  <img src="https://img.shields.io/badge/ESP32-DevKit_V1-E4022D?style=for-the-badge&logo=espressif&logoColor=white" alt="ESP32 DevKit V1" />
  <img src="https://img.shields.io/badge/C%2B%2B-Arduino-E4022D?style=for-the-badge&logo=arduino&logoColor=white" alt="C++ Arduino" />
  <img src="https://img.shields.io/badge/MQTT-v3.1.1-E4022D?style=for-the-badge&logo=mqtt&logoColor=white" alt="MQTT v3.1.1" />
  <img src="https://img.shields.io/badge/Broker-HiveMQ-E4022D?style=for-the-badge&logo=hivemq&logoColor=white" alt="HiveMQ Broker" />
  <img src="https://img.shields.io/badge/Sensor-DHT22-E4022D?style=for-the-badge&logo=esphome&logoColor=white" alt="Sensor DHT22" />
  <img src="https://img.shields.io/badge/Simulador-Wokwi-E4022D?style=for-the-badge" alt="Simulador Wokwi" />
  <img src="https://img.shields.io/badge/ONU-ODS_3-E4022D?style=for-the-badge&logo=unitednations&logoColor=white" alt="ODS 3" />
</p>

---

## Sobre o Projeto

Protótipo desenvolvido para a disciplina **Objetos Inteligentes Conectados** do curso de **Análise e Desenvolvimento de Sistemas** da **Universidade Presbiteriana Mackenzie**.

O sistema monitora temperatura e umidade relativa do ar em ambientes fechados por meio de um **ESP32** e um sensor digital **DHT22**. Em modo automático (`AUTO`), aciona um módulo relé (que simula um umidificador ou ventilador através de um LED verde indicador) sempre que a umidade relativa cair abaixo de **40%** ou a temperatura ultrapassar **28 °C**, contribuindo para a prevenção de desconforto respiratório e calor excessivo (**ODS 3, Metas 3.4 e 3.9**). As leituras são enviadas em tempo real pela internet via **MQTT**, com suporte a comandos manuais remotos.

| Informação | Detalhe |
| :--- | :--- |
| **Instituição** | Universidade Presbiteriana Mackenzie (UPM) |
| **Curso / Disciplina** | Análise e Desenvolvimento de Sistemas (Objetos Inteligentes Conectados) |
| **Autor** | Mateus Alves (RA: 10730716) |
| **Professor Tutor** | André Luís de Oliveira |
| **Alinhamento** | ODS 3: Saúde e Bem-Estar (Metas 3.4 e 3.9) |

---

## Principais Funcionalidades

- **Leitura Contínua Não Bloqueante:** coleta temperatura e umidade do DHT22 a cada 2 segundos usando `millis()`, sem travar a escuta de mensagens MQTT.
- **Acionamento Automático (ODS 3):** liga o relé automaticamente em estado `ALERTA` (`umidade < 40%` ou `temperatura > 28 °C`) e desliga ao retornar para a faixa confortável (`NORMAL`).
- **Telemetria em Tempo Real (JSON):** publica imediatamente quando há variação significativa (`>= 0,5 °C`, `>= 1%` de umidade ou mudança no atuador) ou periodicamente a cada 5 segundos.
- **Controle Remoto via MQTT:** aceita comandos `LIGAR`, `DESLIGAR` (modo `MANUAL`) e `AUTO` pela internet, respondendo imediatamente com confirmação no tópico de status.
- **Reconexão Automática:** recupera Wi-Fi e sessão MQTT automaticamente com `Client ID` único e tópicos isolados pelo RA.

---

## Hardware e Componentes

Montagem validada no simulador **Wokwi** seguindo as especificações físicas reais para reprodução em bancada:

| Componente | Especificação | Conexão no ESP32 |
| :--- | :--- | :--- |
| **ESP32 DevKit V1** | `board-esp32-devkit-c-v4`, alimentação 5 V (USB), lógica 3,3 V, Wi-Fi 802.11 b/g/n | Plataforma principal |
| **Sensor DHT22 (AM2302)** | Faixa -40 °C a 80 °C (±0,5 °C) e 0% a 100% UR (±2% UR) | `VCC → 3V3`, `GND → GND`, `SDA → GPIO 15` |
| **Módulo Relé 1 Canal 5 V** | Atuador eletromecânico com contatos `COM`, `NO` e `NC` | `VCC → 5V`, `GND → GND`, `IN → GPIO 4` |
| **Carga Simulada** | LED verde 5 mm + resistor de 220 Ω (representa umidificador/ventilador) | `5V → COM`, `NO → LED → 220 Ω → GND` |
| **Caixa Protetora (Física)** | Referência sugerida para montagem em bancada com abertura ventilada para o DHT22 | `100 mm x 70 mm x 45 mm` |

---

## Comunicação e Protocolo MQTT

- **Rede e Transporte:** Wi-Fi (`Wokwi-GUEST`) sobre TCP/IP.
- **Protocolo:** MQTT v3.1.1 (biblioteca `PubSubClient`).
- **Broker Público:** `broker.hivemq.com`, porta TCP `1883` (ESP32) e WebSocket SSL `8884` (cliente web).

| Tópico MQTT | Direção (ESP32) | Formato / Mensagens | Finalidade |
| :--- | :--- | :--- | :--- |
| `mackenzie/ods3/10730716/telemetria` | **Publish** | JSON (`temperatura`, `umidade`, `risco_saude`, `modo`, `atuador`, `uptime_ms`) | Envio contínuo das leituras do DHT22 e estado do sistema |
| `mackenzie/ods3/10730716/status` | **Publish** | JSON (`evento`, `modo`, `atuador`, `uptime_ms`) | Confirmação de conexão `ONLINE` e execução de comandos |
| `mackenzie/ods3/10730716/comando` | **Subscribe** | Texto puro: `LIGAR`, `DESLIGAR` ou `AUTO` | Controle remoto do relé e retorno ao modo automático |

Exemplo de payload recebido em `mackenzie/ods3/10730716/telemetria`:

```json
{"temperatura":24.0,"umidade":30.0,"risco_saude":"ALERTA","modo":"AUTO","atuador":"LIGADO","uptime_ms":7435}
```

---

## Estrutura do Repositório

```text
esp32-mqtt-conforto-ambiental/
├── assets/
│   └── MCK_horizontal_vermelho.png  # Logotipo oficial Mackenzie usado no README
├── diagram.json                     # Esquema de componentes e ligações para o Wokwi
├── libraries.txt                    # Bibliotecas utilizadas (DHT sensor library for ESPx e PubSubClient)
├── sketch.ino                       # Firmware C++ (Arduino) para ESP32 com regras ODS 3 e MQTT
└── README.md                        # Documentação do projeto
```

---

## Como Reproduzir no Wokwi

1. Acesse [wokwi.com/projects/new/esp32](https://wokwi.com/projects/new/esp32) para abrir um novo projeto **ESP32 (Arduino)**.
2. Copie o conteúdo de `diagram.json` para a aba **`diagram.json`** do Wokwi.
3. Na aba **`Library Manager`**, adicione as duas bibliotecas listadas em `libraries.txt`:
   - `DHT sensor library for ESPx`
   - `PubSubClient`
4. Copie o conteúdo de `sketch.ino` para a aba **`sketch.ino`** e clique em **Play**, aguardando a confirmação de Wi-Fi e MQTT no Monitor Serial (`115200 bps`).
5. Em outra janela, abra o [HiveMQ WebSocket Client](https://www.hivemq.com/demos/websocket-client/), conecte em **`broker.hivemq.com`** (porta `8884`, SSL ativado) e assine `mackenzie/ods3/10730716/#`.
6. Clique no **DHT22** no Wokwi para variar temperatura/umidade e publique `LIGAR`, `DESLIGAR` ou `AUTO` no tópico `mackenzie/ods3/10730716/comando`.
