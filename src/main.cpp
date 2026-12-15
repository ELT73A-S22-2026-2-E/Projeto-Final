#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#if defined(SIMULACAO)
  #define WIFI_SSID "Wokwi-GUEST"
  #define WIFI_PASS ""
#else
  #include "secrets.h"
#endif

// ===== PINOS =====
#define PIR_PIN    34
#define BUZZER_PIN 26
#define BTN_MUTE   32
#define BTN_STOP   33
#define LED_PIN     2
#define OLED_VCC   14
#define OLED_SDA   27
#define OLED_SCL   13

// ===== MQTT (troque SEUNOME por algo único seu) =====
const char* MQTT_HOST    = "broker.hivemq.com";
const int   MQTT_PORT    = 1883;
const char* TOPIC_ESTADO = "utfpr/FERNANDA/PR";
const char* TOPIC_CMD    = "utfpr/Ferzinha/Ola";

const uint32_t TIMEOUT_MS = 10000;   // sem movimento por 10 s = ninguém (aumente depois)

// ===== MELODIA (placeholder: troque pelas notas reais) =====
#define NOTE_C5 523
#define NOTE_D5 587
#define NOTE_E5 659
#define NOTE_A4 440
#define NOTE_P  0
struct Nota { uint16_t freq; uint16_t dur_ms; };
const Nota melodia[] = {
  {NOTE_E5,200},{NOTE_P,40},{NOTE_E5,200},{NOTE_D5,200},{NOTE_C5,200},
  {NOTE_A4,400},{NOTE_P,300},
};
const int N_NOTAS = sizeof(melodia) / sizeof(melodia[0]);

// ===== OBJETOS / ESTADO =====
WiFiClient wifi;
PubSubClient mqtt(wifi);
Adafruit_SSD1306 tela(128, 64, &Wire, -1);
hw_timer_t* timer = nullptr;

volatile uint32_t msTick = 0;        // contador de ms (timer de hardware)
volatile bool pirDisparou = false;   // setado pela interrupção do PIR

bool presenca = false, tocando = false, mudo = false;
int notaAtual = 0;
uint32_t fimNota = 0, ultimaPresenca = 0;

void IRAM_ATTR onTimer() { msTick++; }
void IRAM_ATTR onPir()   { pirDisparou = true; }

// ===== TELA =====
void desenhaTela() {
  tela.clearDisplay();
  tela.drawCircle(32, 30, 22, WHITE);
  tela.fillCircle(24, 23, 3, WHITE);
  tela.fillCircle(40, 23, 3, WHITE);
  if (presenca) tela.drawCircleHelper(32, 32, 10, 0x4 | 0x8, WHITE);
  else          tela.drawLine(24, 42, 40, 42, WHITE);
  tela.setTextSize(1);
  tela.setTextColor(WHITE);
  tela.setCursor(62, 22); tela.print(presenca ? "Pessoa" : "Sem");
  tela.setCursor(62, 34); tela.print(presenca ? "detectada" : "ninguem");
  if (mudo) { tela.setCursor(0, 56); tela.print("MUDO"); }
  tela.display();
}

// ===== MQTT =====
void publicaEstado() {
  if (!mqtt.connected()) return;
  char buf[80];
  snprintf(buf, sizeof(buf), "{\"presenca\":%d,\"tocando\":%d,\"mudo\":%d}",
           presenca, tocando, mudo);
  mqtt.publish(TOPIC_ESTADO, buf, true);
  Serial.printf("MQTT -> %s\n", buf);
}

void atualizaSaidas() {
  digitalWrite(LED_PIN, presenca);
  desenhaTela();
  publicaEstado();
}

void iniciaMusica() {
  if (mudo) return;
  tocando = true; notaAtual = 0; fimNota = 0;
}

void paraMusica() {
  tocando = false;
  ledcWriteTone(BUZZER_PIN, 0);
}

void onMsg(char* topic, byte* p, unsigned int len) {
  String m;
  for (unsigned i = 0; i < len; i++) m += (char)p[i];
  Serial.printf("MQTT <- %s\n", m.c_str());
  if (m == "mudo_on")  { mudo = true; paraMusica(); }
  if (m == "mudo_off") { mudo = false; }
  if (m == "parar")    { paraMusica(); }
  atualizaSaidas();
}

void mqttReconecta() {
  static uint32_t ultima = 0;
  if (mqtt.connected() || WiFi.status() != WL_CONNECTED) return;
  if (ultima != 0 && msTick - ultima < 5000) return;
  ultima = msTick ? msTick : 1;
  String id = "esp32-miku-" + String((uint32_t)ESP.getEfuseMac(), HEX);
  if (mqtt.connect(id.c_str())) {
    mqtt.subscribe(TOPIC_CMD);
    Serial.println("MQTT conectado");
    publicaEstado();
  } else {
    Serial.printf("MQTT falhou, rc=%d\n", mqtt.state());
  }
}

// ===== SETUP =====
void setup() {
  Serial.begin(115200);
  pinMode(PIR_PIN, INPUT);
  pinMode(BTN_MUTE, INPUT_PULLUP);
  pinMode(BTN_STOP, INPUT_PULLUP);
  pinMode(LED_PIN, OUTPUT);

  pinMode(OLED_VCC, OUTPUT);
  digitalWrite(OLED_VCC, HIGH);
  delay(300);
  Wire.begin(OLED_SDA, OLED_SCL);
  tela.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  desenhaTela();

  ledcAttach(BUZZER_PIN, 2000, 10);                // PWM
  attachInterrupt(PIR_PIN, onPir, RISING);         // interrupção externa
  timer = timerBegin(1000000);                     // timer de hardware 1 MHz
  timerAttachInterrupt(timer, &onTimer);
  timerAlarm(timer, 1000, true, 0);                // 1 ms

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setCallback(onMsg);
}

// ===== LOOP =====
void loop() {
  mqttReconecta();
  mqtt.loop();
  uint32_t agora = msTick;

  bool pir = digitalRead(PIR_PIN);
  if (pirDisparou || pir) {
    pirDisparou = false;
    ultimaPresenca = agora;
    if (!presenca) {
      presenca = true;
      iniciaMusica();
      atualizaSaidas();
    }
  }
  if (presenca && agora - ultimaPresenca > TIMEOUT_MS) {
    presenca = false;
    paraMusica();
    atualizaSaidas();
  }

    // botões (debounce 250 ms)
  static uint32_t ultimoBtn = 0;
  if (agora - ultimoBtn > 250) {
    if (!digitalRead(BTN_MUTE)) {
      Serial.println("BOTAO MUDO apertado");
      mudo = !mudo;
      if (mudo) paraMusica(); else if (presenca) iniciaMusica();
      atualizaSaidas();
      ultimoBtn = agora;
    } else if (!digitalRead(BTN_STOP)) {
      Serial.println("BOTAO PARAR apertado");
      paraMusica();
      atualizaSaidas();
      ultimoBtn = agora;
    }
  }

  // player de melodia, não bloqueante
  if (tocando && agora >= fimNota) {
    ledcWriteTone(BUZZER_PIN, melodia[notaAtual].freq);
    fimNota = agora + melodia[notaAtual].dur_ms;
    notaAtual = (notaAtual + 1) % N_NOTAS;
  }
}