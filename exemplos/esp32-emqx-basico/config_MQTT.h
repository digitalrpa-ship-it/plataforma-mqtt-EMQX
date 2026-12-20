#pragma once
// =====================================================================================
//  config_MQTT.h  -  TODA a configuracao MQTT fica SOMENTE aqui.
// =====================================================================================
//  Broker: EMQX Cloud Serverless (somente TLS). Usuario/senha ficam em credenciais.h.
// =====================================================================================

#include <stdint.h>

// ---- Broker (copie da pagina Overview do deployment) ----
#define MQTT_HOST               "xxxxxxxx.ala.us-east-1.emqxsl.com"   // TROQUE (use o nome, nao o IP: SNI)
const uint16_t MQTT_PORTA       = 8883;   // MQTT sobre TLS
const uint16_t MQTT_KEEPALIVE_S = 30;     // broker declara offline em ~45 s sem contato
const uint16_t MQTT_TIMEOUT_SOCKET_S = 10;
const uint16_t MQTT_TAMANHO_BUFFER   = 512;   // bytes (topico + payload)
const uint16_t MQTT_TIMEOUT_HANDSHAKE_TLS_S = 12;

// ---- Reconexao com espera crescente ----
const unsigned long MQTT_ESPERA_RECONEXAO_INICIAL_MS = 5000UL;
const unsigned long MQTT_ESPERA_RECONEXAO_MAXIMA_MS  = 60000UL;

// ---- Identificacao: <projeto>/<local>/... (sempre minusculo, casa com a ACL) ----
#define MQTT_PROJETO            "meuprojeto"
#define MQTT_LOCAL              "local1"
#define MQTT_PREFIXO_CLIENT_ID  "esp32-" MQTT_LOCAL "-"   // + final do MAC

// ---- Topicos ----
#define MQTT_TOPICO_BASE        MQTT_PROJETO "/" MQTT_LOCAL
#define TOPICO_STATUS           MQTT_TOPICO_BASE "/status"          // online/offline (retido, Last Will)
#define TOPICO_LEITURA          MQTT_TOPICO_BASE "/leitura"         // exemplo de valor publicado (retido)
#define TOPICO_SAIDA_ESTADO     MQTT_TOPICO_BASE "/saida/estado"    // estado fisico da saida 0/1 (retido)
#define TOPICO_SAIDA_COMANDO    MQTT_TOPICO_BASE "/saida/comando"   // assinado (enviar SEM retain)
#define TOPICO_SAIDA_RESPOSTA   MQTT_TOPICO_BASE "/saida/resposta"  // resposta de cada comando

#define PAYLOAD_ONLINE          "online"
#define PAYLOAD_OFFLINE         "offline"

// ---- Seguranca dos comandos remotos ----
const unsigned long MQTT_JANELA_DESCARTE_RETIDOS_MS   = 3000UL;  // retidos antigos sao descartados
const unsigned long MQTT_INTERVALO_MINIMO_COMANDOS_MS = 2000UL;  // protege rele/motor
const uint8_t       MQTT_TAMANHO_MAXIMO_COMANDO       = 12;

// ---- Certificado da CA do broker ----
// DigiCert Global Root G2 (valido ate 15/01/2038). Copia de certificados/emqxsl-ca.crt.
// Confira no console (Overview > CA Certificate) se continua o mesmo.
static const char MQTT_CA_CERT[] PROGMEM = R"PEM(
-----BEGIN CERTIFICATE-----
MIIDjjCCAnagAwIBAgIQAzrx5qcRqaC7KGSxHQn65TANBgkqhkiG9w0BAQsFADBh
MQswCQYDVQQGEwJVUzEVMBMGA1UEChMMRGlnaUNlcnQgSW5jMRkwFwYDVQQLExB3
d3cuZGlnaWNlcnQuY29tMSAwHgYDVQQDExdEaWdpQ2VydCBHbG9iYWwgUm9vdCBH
MjAeFw0xMzA4MDExMjAwMDBaFw0zODAxMTUxMjAwMDBaMGExCzAJBgNVBAYTAlVT
MRUwEwYDVQQKEwxEaWdpQ2VydCBJbmMxGTAXBgNVBAsTEHd3dy5kaWdpY2VydC5j
b20xIDAeBgNVBAMTF0RpZ2lDZXJ0IEdsb2JhbCBSb290IEcyMIIBIjANBgkqhkiG
9w0BAQEFAAOCAQ8AMIIBCgKCAQEAuzfNNNx7a8myaJCtSnX/RrohCgiN9RlUyfuI
2/Ou8jqJkTx65qsGGmvPrC3oXgkkRLpimn7Wo6h+4FR1IAWsULecYxpsMNzaHxmx
1x7e/dfgy5SDN67sH0NO3Xss0r0upS/kqbitOtSZpLYl6ZtrAGCSYP9PIUkY92eQ
q2EGnI/yuum06ZIya7XzV+hdG82MHauVBJVJ8zUtluNJbd134/tJS7SsVQepj5Wz
tCO7TG1F8PapspUwtP1MVYwnSlcUfIKdzXOS0xZKBgyMUNGPHgm+F6HmIcr9g+UQ
vIOlCsRnKPZzFBQ9RnbDhxSJITRNrw9FDKZJobq7nMWxM4MphQIDAQABo0IwQDAP
BgNVHRMBAf8EBTADAQH/MA4GA1UdDwEB/wQEAwIBhjAdBgNVHQ4EFgQUTiJUIBiV
5uNu5g/6+rkS7QYXjzkwDQYJKoZIhvcNAQELBQADggEBAGBnKJRvDkhj6zHd6mcY
1Yl9PMWLSn/pvtsrF9+wX3N3KjITOYFnQoQj8kVnNeyIv/iPsGEMNKSuIEyExtv4
NeF22d+mQrvHRAiGfzZ0JFrabA0UWTW98kndth/Jsw1HKj2ZL7tcu7XUIOGZX1NG
Fdtom/DzMNU+MeKNhJ7jitralj41E6Vf8PlwUHBHQRFXGU7Aj64GxJUTFy8bJZ91
8rGOmaFvE7FBcf6IKshPECBV1/MUReXgRPTqh5Uykw7+U0b6LJ3/iyK5S9kJRaTe
pLiaWN0bfVKfjllDiIGknibVb63dDcY3fe0Dkhvld1927jyNxF1WW6LZZm6zNTfl
MrY=
-----END CERTIFICATE-----
)PEM";
