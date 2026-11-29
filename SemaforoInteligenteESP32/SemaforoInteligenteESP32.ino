// Projeto academico FCSC - ECT/UFRN (2026).
// ESP32 Dev Module, programado na Arduino IDE.
// Transcrito do Apendice A; autoria coletiva registrada no README.

#include <Wire.h>
#include "Adafruit_VL53L0X.h"

#include <ThreeWire.h>
#include <RtcDS1302.h>

#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

// ===============================
// WIFI + API RENDER
// ===============================

#if __has_include("config.h")
#include "config.h"
#else
#include "config.example.h"
#endif

// Envio para API a cada 500 ms
unsigned long tempoUltimoEnvioAPI = 0;
const unsigned long INTERVALO_ENVIO_API = 500;

// Estados numéricos enviados para a API
// 1 = verde
// 2 = amarelo
// 3 = vermelho
int estadoNumericoC1 = 3;
int estadoNumericoC2 = 3;

// ===============================
// CÓDIGO DO SEMÁFORO
// COM 2 SENSORES ToF VL53L0X + RTC DS1302
// ESP32 DEV MODULE
// ===============================
//
// ToF 1:
// VIN   -> 3V3
// GND   -> GND
// SDA   -> GPIO21
// SCL   -> GPIO22
// XSHUT -> GPIO18
//
// ToF 2:
// VIN   -> 3V3
// GND   -> GND
// SDA   -> GPIO21

// SCL   -> GPIO22
// XSHUT -> GPIO19
//
// RTC DS1302:
// VCC -> 3V3
// GND -> GND
// CLK -> GPIO16
// DAT -> GPIO17
// RST -> RX0 / GPIO3
//
// Botões:
// P1 -> GPIO4
// P2 -> GPIO5

// ===============================
// DEFINIÇÃO DOS PINOS
// ===============================

// Semáforo de carros C1 - sentido oeste
#define PIN_C1_VERDE     27
#define PIN_C1_AMARELO   26
#define PIN_C1_VERMELHO  25

// Semáforo de carros C2 - sentido norte
#define PIN_C2_VERDE     13
#define PIN_C2_AMARELO   12
#define PIN_C2_VERMELHO  14

// Semáforo de pedestre P1
#define PIN_P1_VERDE     33
#define PIN_P1_VERMELHO  32

// Semáforo de pedestre P2
#define PIN_P2_VERDE     15
#define PIN_P2_VERMELHO  2

// Botões de pedestre
#define PIN_BOTAO_P1     4
#define PIN_BOTAO_P2     5

// Buzzer geral
#define PIN_BUZZER_GERAL 23

// I2C dos sensores ToF
#define PIN_I2C_SDA      21
#define PIN_I2C_SCL      22

// XSHUT dos sensores ToF
#define PIN_XSHUT_TOF1   18
#define PIN_XSHUT_TOF2   19

// RTC DS1302
#define PIN_RTC_CLK      16 // TX2
#define PIN_RTC_DAT      17 // RX2
#define PIN_RTC_RST      3   // RX0 / GPIO3

// Endereços dos sensores ToF
#define ENDERECO_TOF1    0x30
#define ENDERECO_TOF2    0x31

// ===============================
// OBJETOS DOS SENSORES ToF
// ===============================

Adafruit_VL53L0X tof1 = Adafruit_VL53L0X();
Adafruit_VL53L0X tof2 = Adafruit_VL53L0X();

bool tof1Ok = false;
bool tof2Ok = false;

// ===============================
// OBJETO DO RTC DS1302
// ===============================

// Ordem da biblioteca:
// ThreeWire(DAT, CLK, RST)
ThreeWire rtcWire(PIN_RTC_DAT, PIN_RTC_CLK, PIN_RTC_RST);
RtcDS1302<ThreeWire> rtc(rtcWire);

bool rtcOk = false;

// ===============================
// TEMPOS DO SISTEMA
// ===============================

const unsigned long TEMPO_AMARELO = 2000;
const unsigned long TEMPO_PEDESTRE = 5000;
const unsigned long TEMPO_MINIMO_CARRO_ANTES_PEDESTRE = 3000;

const unsigned long TEMPO_BUZZER = 1000;

// Debug no Serial Monitor
unsigned long tempoUltimoDebug = 0;

// Antirruído simples dos botões
unsigned long ultimoCliqueP1 = 0;
unsigned long ultimoCliqueP2 = 0;
const unsigned long TEMPO_DEBOUNCE = 250;

// ===============================

// MÁQUINA DE ESTADOS
// ===============================

enum EstadoSemaforo {
  C1_ABERTO,
  C1_ATENCAO,
  C2_ABERTO,
  C2_ATENCAO,
  PEDESTRE_ABERTO
};

EstadoSemaforo estadoAtual = C1_ABERTO;
EstadoSemaforo proximoEstadoAposPedestre = C2_ABERTO;

// Declaracao explicita para o preprocessador da Arduino IDE.
void iniciarTravessia(EstadoSemaforo proximoEstado);

// ===============================
// VARIÁVEIS DE CONTROLE
// ===============================

unsigned long tempoAnterior = 0;
unsigned long intervaloAtual = 5000;

volatile bool pedidoP1 = false;
volatile bool pedidoP2 = false;

bool travessiaP1 = false;
bool travessiaP2 = false;

// ===============================
// INTERRUPÇÕES DOS BOTÕES
// ===============================

void IRAM_ATTR detectaBotaoP1() {
  pedidoP1 = true;
}

void IRAM_ATTR detectaBotaoP2() {
  pedidoP2 = true;
}

// ===============================
// SETUP
// ===============================

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println();
  Serial.println("Iniciando sistema com ToF + RTC DS1302 + WiFi + API...");

// Conecta no Wi-Fi
  conectarWiFi();

  // I2C dos sensores ToF
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);

  // Inicializa RTC DS1302
  inicializarRTC();

  // Inicializa sensores ToF
  inicializarSensoresToF();

  // Semáforo C1
  pinMode(PIN_C1_VERDE, OUTPUT);
  pinMode(PIN_C1_AMARELO, OUTPUT);
  pinMode(PIN_C1_VERMELHO, OUTPUT);

  // Semáforo C2
  pinMode(PIN_C2_VERDE, OUTPUT);
  pinMode(PIN_C2_AMARELO, OUTPUT);
  pinMode(PIN_C2_VERMELHO, OUTPUT);

  // Semáforo de pedestre P1
  pinMode(PIN_P1_VERDE, OUTPUT);
  pinMode(PIN_P1_VERMELHO, OUTPUT);

  // Semáforo de pedestre P2
  pinMode(PIN_P2_VERDE, OUTPUT);
  pinMode(PIN_P2_VERMELHO, OUTPUT);

  // Buzzer
  pinMode(PIN_BUZZER_GERAL, OUTPUT);
  noTone(PIN_BUZZER_GERAL);

  // Botões com pull-up interno
  pinMode(PIN_BOTAO_P1, INPUT_PULLUP);
  pinMode(PIN_BOTAO_P2, INPUT_PULLUP);

  attachInterrupt(digitalPinToInterrupt(PIN_BOTAO_P1), detectaBotaoP1, FALLING);
  attachInterrupt(digitalPinToInterrupt(PIN_BOTAO_P2), detectaBotaoP2, FALLING);

  apagarTudo();

  tempoAnterior = millis();

  Serial.println("Sistema iniciado.");
}

// ===============================
// LOOP PRINCIPAL

// ===============================

void loop() {
  unsigned long tempoAtual = millis();

  tratarDebounceBotoes(tempoAtual);

  bool modoEscolar = verificaHorarioEscolar();

  int filaC1 = lerSensorToF(1);
  int filaC2 = lerSensorToF(2);

  bool pedestreAguardando = existePedidoPedestre();

  // Atualiza os estados numéricos antes de enviar para a API
  atualizarEstadosNumericos();

  // Envia dados para a API no intervalo definido
  if (tempoAtual - tempoUltimoEnvioAPI >= INTERVALO_ENVIO_API) {
    tempoUltimoEnvioAPI = tempoAtual;
    enviarDadosParaAPI(filaC1, filaC2, pedestreAguardando);
  }

  // Mostra informações no Serial Monitor a cada 1 segundo
  if (tempoAtual - tempoUltimoDebug >= 1000) {
    tempoUltimoDebug = tempoAtual;

    Serial.print("ToF 1 / C1: ");
    Serial.print(filaC1);
    Serial.print(" cm | ToF 2 / C2: ");
    Serial.print(filaC2);
    Serial.print(" cm | Modo escolar: ");

    if (modoEscolar) {
      Serial.print("ATIVO");
    } else {
      Serial.print("DESATIVADO");
    }

    Serial.print(" | C1 estado: ");
    Serial.print(estadoNumericoC1);
    Serial.print(" | C2 estado: ");
    Serial.print(estadoNumericoC2);

    if (rtcOk) {
      RtcDateTime agora = rtc.GetDateTime();

      Serial.print(" | RTC: ");
      imprimirDoisDigitos(agora.Hour());
      Serial.print(":");

imprimirDoisDigitos(agora.Minute());
      Serial.print(":");
      imprimirDoisDigitos(agora.Second());
    } else {
      Serial.print(" | RTC: ERRO");
    }

    Serial.println();
  }

  switch (estadoAtual) {

    // ===============================
    // C1 ABERTO
    // ===============================
    case C1_ABERTO:
      acendeLuzes(PIN_C1_VERDE, PIN_C2_VERMELHO, false, false);

      intervaloAtual = calcularTempoVia(filaC1, modoEscolar);

      if (tempoAtual - tempoAnterior >= intervaloAtual) {
        tempoAnterior = tempoAtual;
        estadoAtual = C1_ATENCAO;
      }

      else if (existePedidoPedestre() &&
               modoEscolar &&
               tempoAtual - tempoAnterior >=
TEMPO_MINIMO_CARRO_ANTES_PEDESTRE) {
        tempoAnterior = tempoAtual;
        estadoAtual = C1_ATENCAO;
      }

      break;

    // ===============================
    // C1 AMARELO
    // ===============================
    case C1_ATENCAO:
      acendeLuzes(PIN_C1_AMARELO, PIN_C2_VERMELHO, false, false);

      if (tempoAtual - tempoAnterior >= TEMPO_AMARELO) {
        if (existePedidoPedestre()) {
          iniciarTravessia(C2_ABERTO);
        } else {
          tempoAnterior = tempoAtual;
          estadoAtual = C2_ABERTO;
        }
      }

break;

    // ===============================
    // C2 ABERTO
    // ===============================
    case C2_ABERTO:
      acendeLuzes(PIN_C1_VERMELHO, PIN_C2_VERDE, false, false);

      intervaloAtual = calcularTempoVia(filaC2, modoEscolar);

      if (tempoAtual - tempoAnterior >= intervaloAtual) {
        tempoAnterior = tempoAtual;
        estadoAtual = C2_ATENCAO;
      }

      else if (existePedidoPedestre() &&
               modoEscolar &&
               tempoAtual - tempoAnterior >=
TEMPO_MINIMO_CARRO_ANTES_PEDESTRE) {
        tempoAnterior = tempoAtual;
        estadoAtual = C2_ATENCAO;
      }

      break;

    // ===============================
    // C2 AMARELO
    // ===============================
    case C2_ATENCAO:
      acendeLuzes(PIN_C1_VERMELHO, PIN_C2_AMARELO, false, false);

      if (tempoAtual - tempoAnterior >= TEMPO_AMARELO) {
        if (existePedidoPedestre()) {
          iniciarTravessia(C1_ABERTO);
        } else {
          tempoAnterior = tempoAtual;
          estadoAtual = C1_ABERTO;
        }
      }

      break;

    // ===============================
    // PEDESTRE ABERTO
    // ===============================
    case PEDESTRE_ABERTO:
      acendeLuzes(PIN_C1_VERMELHO, PIN_C2_VERMELHO, travessiaP1,
travessiaP2);

      if (tempoAtual - tempoAnterior < TEMPO_BUZZER) {

if (travessiaP1 || travessiaP2) {
          tone(PIN_BUZZER_GERAL, 1000);
        } else {
          noTone(PIN_BUZZER_GERAL);
        }
      } else {
        noTone(PIN_BUZZER_GERAL);
      }

      if (tempoAtual - tempoAnterior >= TEMPO_PEDESTRE) {
        noTone(PIN_BUZZER_GERAL);

        travessiaP1 = false;
        travessiaP2 = false;

        tempoAnterior = tempoAtual;
        estadoAtual = proximoEstadoAposPedestre;
      }

      break;
  }
}

// ===============================
// CONEXÃO WIFI
// ===============================

void conectarWiFi() {
  if (SSID_WIFI[0] == '\0') {
    Serial.println("Wi-Fi desativado: configure config.h para conectar.");
    return;
  }
  Serial.println("Conectando ao Wi-Fi...");

  WiFi.mode(WIFI_STA);
  WiFi.begin(SSID_WIFI, SENHA_WIFI);

  unsigned long inicioTentativa = millis();

  while (WiFi.status() != WL_CONNECTED && millis() - inicioTentativa < 15000) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("Wi-Fi conectado!");
    Serial.print("IP do ESP32: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("Nao foi possivel conectar ao Wi-Fi agora.");
  }
}

// ===============================
// ENVIO PARA API DO RENDER
// ===============================

void enviarDadosParaAPI(int fila1, int fila2, bool pedestreAguardando) {
  if (SSID_WIFI[0] == '\0' || URL_API[0] == '\0') return;
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[HTTP] Wi-Fi desconectado. Tentando reconectar...");
    WiFi.disconnect();
    WiFi.begin(SSID_WIFI, SENHA_WIFI);
    return;
  }

  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient http;

  if (!http.begin(client, URL_API)) {
    Serial.println("[HTTP] Falha ao iniciar conexao com a API.");
    return;
  }

  http.addHeader("Content-Type", "application/json");
  http.setTimeout(5000);

  // Monta o JSON compatível com o backend
  String jsonPayload = "{";
  jsonPayload += "\"via1\":{\"filaMetros\":" + String(fila1) + ",\"estado\":" +
String(estadoNumericoC1) + "},";
  jsonPayload += "\"via2\":{\"filaMetros\":" + String(fila2) + ",\"estado\":" +
String(estadoNumericoC2) + "},";
  jsonPayload += "\"pedestresAguardando\":";
  jsonPayload += (pedestreAguardando ? "true" : "false");
  jsonPayload += "}";

  Serial.print("[HTTP] Enviando JSON: ");
  Serial.println(jsonPayload);

  int httpResponseCode = http.POST(jsonPayload);

  if (httpResponseCode > 0) {
    String response = http.getString();

    Serial.print("[HTTP] Codigo resposta: ");
    Serial.println(httpResponseCode);

    Serial.print("[HTTP] Resposta recebida: ");
    Serial.println(response);

// Aqui futuramente dá para tratar comandos vindos da API,
    // como modoEscolar ou abrirSemaforoPedestre.
  } else {
    Serial.print("[HTTP] Erro no envio POST: ");
    Serial.println(httpResponseCode);
  }

  http.end();
}

// ===============================
// ATUALIZA ESTADOS NUMÉRICOS
// ===============================
//
// 1 = verde
// 2 = amarelo
// 3 = vermelho

void atualizarEstadosNumericos() {
  switch (estadoAtual) {
    case C1_ABERTO:
      estadoNumericoC1 = 1;
      estadoNumericoC2 = 3;
      break;

    case C1_ATENCAO:
      estadoNumericoC1 = 2;
      estadoNumericoC2 = 3;
      break;

    case C2_ABERTO:
      estadoNumericoC1 = 3;
      estadoNumericoC2 = 1;
      break;

    case C2_ATENCAO:
      estadoNumericoC1 = 3;
      estadoNumericoC2 = 2;
      break;

    case PEDESTRE_ABERTO:
      estadoNumericoC1 = 3;
      estadoNumericoC2 = 3;
      break;
  }
}

// ===============================
// TRATAMENTO SIMPLES DOS BOTÕES
// ===============================

void tratarDebounceBotoes(unsigned long tempoAtual) {
  static bool ultimoEstadoP1 = HIGH;
  static bool ultimoEstadoP2 = HIGH;

  bool leituraP1 = digitalRead(PIN_BOTAO_P1);
  bool leituraP2 = digitalRead(PIN_BOTAO_P2);

  if (ultimoEstadoP1 == HIGH && leituraP1 == LOW) {
    if (tempoAtual - ultimoCliqueP1 >= TEMPO_DEBOUNCE) {
      pedidoP1 = true;
      ultimoCliqueP1 = tempoAtual;
    }
  }

  if (ultimoEstadoP2 == HIGH && leituraP2 == LOW) {
    if (tempoAtual - ultimoCliqueP2 >= TEMPO_DEBOUNCE) {
      pedidoP2 = true;
      ultimoCliqueP2 = tempoAtual;
    }
  }

  ultimoEstadoP1 = leituraP1;
  ultimoEstadoP2 = leituraP2;
}

// ===============================
// INICIALIZAÇÃO DO RTC DS1302
// ===============================

void inicializarRTC() {
  Serial.println("Inicializando RTC DS1302...");

  rtc.Begin();

  RtcDateTime compilado = RtcDateTime(__DATE__, __TIME__);

  if (rtc.GetIsWriteProtected()) {
    Serial.println("RTC estava protegido contra escrita. Removendo protecao...");
    rtc.SetIsWriteProtected(false);
  }

  if (!rtc.GetIsRunning()) {
    Serial.println("RTC estava parado. Iniciando RTC...");
    rtc.SetIsRunning(true);
  }

  RtcDateTime agora = rtc.GetDateTime();

  if (!agora.IsValid()) {

Serial.println("Horario do RTC invalido. Ajustando para horario da compilacao...");
    rtc.SetDateTime(compilado);
    rtcOk = true;
  } else {
    if (agora < compilado) {
      Serial.println("RTC atrasado. Ajustando para horario da compilacao...");
      rtc.SetDateTime(compilado);
    }

    rtcOk = true;
  }

  Serial.println("RTC DS1302 inicializado.");
}

// ===============================
// INICIALIZAÇÃO DOS 2 ToF
// ===============================

void inicializarSensoresToF() {
  Serial.println("Inicializando sensores ToF...");

  pinMode(PIN_XSHUT_TOF1, OUTPUT);
  pinMode(PIN_XSHUT_TOF2, OUTPUT);

  // Desliga os dois sensores primeiro
  digitalWrite(PIN_XSHUT_TOF1, LOW);
  digitalWrite(PIN_XSHUT_TOF2, LOW);
  delay(20);

  // Liga somente o ToF 1
  digitalWrite(PIN_XSHUT_TOF1, HIGH);
  delay(20);

  if (!tof1.begin(ENDERECO_TOF1, false, &Wire)) {
    Serial.println("ERRO: ToF 1 nao encontrado!");
    tof1Ok = false;
  } else {
    Serial.println("ToF 1 encontrado no endereco 0x30.");
    tof1Ok = true;
  }

  // Liga o ToF 2
  digitalWrite(PIN_XSHUT_TOF2, HIGH);
  delay(20);

  if (!tof2.begin(ENDERECO_TOF2, false, &Wire)) {
    Serial.println("ERRO: ToF 2 nao encontrado!");
    tof2Ok = false;
  } else {

Serial.println("ToF 2 encontrado no endereco 0x31.");
    tof2Ok = true;
  }

  Serial.println("Inicializacao dos ToF concluida.");
}

// ===============================
// LEITURA DOS SENSORES ToF
// ===============================

int lerSensorToF(int sensor) {
  VL53L0X_RangingMeasurementData_t medida;

  if (sensor == 1) {
    if (!tof1Ok) {
      return 100;
    }

    tof1.rangingTest(&medida, false);

  } else {
    if (!tof2Ok) {
      return 100;
    }

    tof2.rangingTest(&medida, false);
  }

  if (medida.RangeStatus == 4) {
    return 100;
  }

  int distanciaCm = medida.RangeMilliMeter / 10;

  return distanciaCm;
}

// ===============================
// FUNÇÕES AUXILIARES
// ===============================

bool existePedidoPedestre() {
  noInterrupts();
  bool existe = pedidoP1 || pedidoP2;
  interrupts();

  return existe;
}

void iniciarTravessia(EstadoSemaforo proximoEstado) {
  noInterrupts();

  travessiaP1 = pedidoP1;
  travessiaP2 = pedidoP2;

  pedidoP1 = false;
  pedidoP2 = false;

  interrupts();

  proximoEstadoAposPedestre = proximoEstado;

  tempoAnterior = millis();
  estadoAtual = PEDESTRE_ABERTO;
}

void acendeLuzes(int luzC1, int luzC2, bool p1Livre, bool p2Livre) {
  apagarTudo();

  digitalWrite(luzC1, HIGH);
  digitalWrite(luzC2, HIGH);

  if (p1Livre) {
    digitalWrite(PIN_P1_VERDE, HIGH);
  } else {
    digitalWrite(PIN_P1_VERMELHO, HIGH);
  }

  if (p2Livre) {
    digitalWrite(PIN_P2_VERDE, HIGH);
  } else {
    digitalWrite(PIN_P2_VERMELHO, HIGH);
  }
}

void apagarTudo() {
  digitalWrite(PIN_C1_VERDE, LOW);
  digitalWrite(PIN_C1_AMARELO, LOW);
  digitalWrite(PIN_C1_VERMELHO, LOW);

  digitalWrite(PIN_C2_VERDE, LOW);
  digitalWrite(PIN_C2_AMARELO, LOW);
  digitalWrite(PIN_C2_VERMELHO, LOW);

  digitalWrite(PIN_P1_VERDE, LOW);
  digitalWrite(PIN_P1_VERMELHO, LOW);

  digitalWrite(PIN_P2_VERDE, LOW);
  digitalWrite(PIN_P2_VERMELHO, LOW);

}

// ===============================
// VERIFICA HORÁRIO ESCOLAR PELO RTC
// ===============================

bool verificaHorarioEscolar() {
  if (!rtcOk) {
    return false;
  }

  RtcDateTime agora = rtc.GetDateTime();

  if (!agora.IsValid()) {
    return false;
  }

  int hora = agora.Hour();
  int minuto = agora.Minute();

  // Entrada matutina: 6h30 até 7h00
  if (hora == 6 && minuto >= 30) return true;

  // Saída matutina / entrada vespertina: 11h30 até 12h00
  if (hora == 11 && minuto >= 30) return true;

  // Saída vespertina: 17h00 até 17h30
  if (hora == 17 && minuto <= 30) return true;

  return false;
}

// ===============================
// CÁLCULO DO TEMPO DA VIA
// ===============================

unsigned long calcularTempoVia(int distancia, bool modoEscolar) {
  unsigned long tempo = 5000;

  // Com o ToF:
  // Se a distância for menor que 10 cm,
  // consideramos que existe carro/objeto próximo do sensor.
  if (distancia < 10) {
    tempo += 10000;
  }

  // Em horário escolar, reduz um pouco o tempo dos carros
  if (modoEscolar) {
    tempo -= 1000;
  }

return tempo;
}

// ===============================
// IMPRIME NÚMEROS COM 2 DÍGITOS
// ===============================

void imprimirDoisDigitos(int numero) {
  if (numero < 10) {
    Serial.print("0");
  }

  Serial.print(numero);
}
