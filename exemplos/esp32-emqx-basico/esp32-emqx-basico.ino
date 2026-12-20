// =====================================================================================
//  ESP32 + EMQX Cloud (MQTT sobre TLS)  -  EXEMPLO BASICO
//  Repositorio: github.com/digitalrpa-ship-it/plataforma-mqtt-EMQX
// =====================================================================================
//  O que este exemplo faz:
//   - Conecta no Wi-Fi e no EMQX Cloud com TLS (porta 8883) verificando a CA.
//   - Publica status online/offline (Last Will), uma leitura analogica e o estado da saida.
//   - Recebe comandos 1/0, ligar/desligar, on/off para uma saida (rele no GPIO 26),
//     validados e decididos pela automacao local, e responde em .../saida/resposta.
//
//  Arquivos:
//   credenciais.h ........ PRIVADO (copie de credenciais_exemplo.h). Esta no .gitignore.
//   valida_Credenciais.h . barra a compilacao se faltar algo em credenciais.h
//   config_MQTT.h ........ broker, porta, topicos, CA, limites (UNICO lugar para mudar)
//   Cliente_MQTT.h ....... conexao TLS, Last Will, reconexao, validacao de comandos
//
//  Biblioteca: "PubSubClient" (Nick O'Leary). Placa: "ESP32 Dev Module".
//  Monitor Serial 115200: '1' liga log detalhado, '0' desliga, '5' reconecta MQTT.
// =====================================================================================

#include <WiFi.h>
#include <time.h>
#include <esp_task_wdt.h>

#define VERSAO_FIRMWARE "1.0.0"

#include "valida_Credenciais.h"
#include "config_MQTT.h"
#include "Cliente_MQTT.h"

// ---- Hardware do exemplo (troque pelo seu) ----
const uint8_t PINO_SAIDA   = 26;   // rele
const uint8_t PINO_LEITURA = 34;   // entrada analogica (ex.: sensor de nivel)

// ---- Regra local de exemplo: a automacao e soberana ----
// Aqui: so permite ligar se a leitura estiver abaixo de 90 %. Adapte ao seu projeto.
const int32_t LIMITE_MAXIMO_PARA_LIGAR = 90;

const unsigned long INTERVALO_RECONEXAO_WIFI_MS = 15000UL;
const unsigned long INTERVALO_LEITURA_MS        = 1000UL;
const uint32_t      TIMEOUT_WATCHDOG_LOOP_S     = 30;

bool    estadoSaida = false;
int32_t leituraAtual = 0;
unsigned long ultimaTentativaWiFi = 0;
unsigned long ultimaLeitura = 0;
bool relogioNtpSolicitado = false;

// ============================ APLICACAO ==============================================

int32_t lePercentual() {
  return map(analogRead(PINO_LEITURA), 0, 4095, 0, 100);
}

void aplicaSaida(bool ligar) {
  estadoSaida = ligar;
  digitalWrite(PINO_SAIDA, ligar ? HIGH : LOW);
}

// Chamado pelo Cliente_MQTT.h quando chega um comando VALIDO.
bool aplicacaoSolicitaSaida(bool ligar) {
  if (ligar && leituraAtual >= LIMITE_MAXIMO_PARA_LIGAR) {
    return false;   // regra local vence o comando remoto
  }
  aplicaSaida(ligar);
  return true;
}

bool aplicacaoLeEstadoSaida() {
  return digitalRead(PINO_SAIDA) == HIGH;
}

// Automacao local: funciona com ou sem internet.
void automacaoLocal() {
  if (millis() - ultimaLeitura < INTERVALO_LEITURA_MS) {
    return;
  }
  ultimaLeitura = millis();
  leituraAtual = lePercentual();
  if (estadoSaida && leituraAtual >= 100) {
    aplicaSaida(false);   // protecao: desliga ao atingir o maximo
  }
}

// ============================ PUBLICACOES ============================================
// Publica so quando muda; tudo de novo apos cada reconexao (geracao da conexao).

struct ValorPublicado {
  int32_t ultimo;
  uint32_t geracao;   // 0 = nunca publicado
};

ValorPublicado leituraPublicada = { 0, 0 };
ValorPublicado saidaPublicada   = { 0, 0 };

bool publicaSeMudou(const char *topico, int32_t atual, ValorPublicado &registro) {
  if (registro.geracao == mqttGeracaoConexao && registro.ultimo == atual) {
    return true;
  }
  if (!mqttPublicaInteiro(topico, atual, true)) {   // retido
    return false;
  }
  registro.ultimo = atual;
  registro.geracao = mqttGeracaoConexao;
  return true;
}

void publicaEstados() {
  if (!mqttConectado()) {
    return;
  }
  publicaSeMudou(TOPICO_LEITURA, leituraAtual, leituraPublicada);
  publicaSeMudou(TOPICO_SAIDA_ESTADO, aplicacaoLeEstadoSaida() ? 1 : 0, saidaPublicada);
}

// ============================ CONECTIVIDADE ==========================================

void conectaWiFi() {
  Serial.print("Conectando ao Wi-Fi '");
  Serial.print(WIFI_SSID);
  Serial.println("'...");
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  WiFi.begin(WIFI_SSID, WIFI_SENHA);
}

void gerenciaConectividade() {
  if (WiFi.status() != WL_CONNECTED) {
    if (millis() - ultimaTentativaWiFi >= INTERVALO_RECONEXAO_WIFI_MS) {
      ultimaTentativaWiFi = millis();
      conectaWiFi();
    }
  } else if (!relogioNtpSolicitado) {
    configTime(0, 0, "pool.ntp.org", "time.google.com");   // relogio certo para o TLS
    relogioNtpSolicitado = true;
  }
  mqttGerencia();
}

void trataTerminalSerial() {
  if (!Serial.available()) {
    return;
  }
  switch (Serial.read()) {
    case '1': mqttLogDetalhado = true;  Serial.println("Log detalhado LIGADO");    break;
    case '0': mqttLogDetalhado = false; Serial.println("Log detalhado DESLIGADO"); break;
    case '5': mqttForcaReconexao(); break;
    default: break;
  }
}

void configuraWatchdogLoop() {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  esp_task_wdt_config_t configWdt = {
    .timeout_ms = TIMEOUT_WATCHDOG_LOOP_S * 1000,
    .idle_core_mask = 0,
    .trigger_panic = true,
  };
  esp_task_wdt_reconfigure(&configWdt);
#else
  esp_task_wdt_init(TIMEOUT_WATCHDOG_LOOP_S, true);
#endif
  enableLoopWDT();
}

// ================================ SETUP / LOOP =======================================

void setup() {
  Serial.begin(115200);
  Serial.println("ESP32 + EMQX Cloud | fw " VERSAO_FIRMWARE " | broker " MQTT_HOST);
  pinMode(PINO_SAIDA, OUTPUT);
  aplicaSaida(false);       // estado seguro ao ligar
  conectaWiFi();
  mqttInicializa();
  configuraWatchdogLoop();
}

void loop() {
  gerenciaConectividade();  // Wi-Fi + MQTT (recebe e executa comandos validados)
  trataTerminalSerial();
  automacaoLocal();
  publicaEstados();
}
