#pragma once
// =====================================================================================
//  Cliente_MQTT.h  -  Modulo MQTT generico para EMQX Cloud (TLS)
// =====================================================================================
//  Derivado do MQTT_Hydroflow.h (HydroFlow Gateway V2.4.0-EMQX).
//  Responsabilidades (e SOMENTE estas):
//   - Conectar com TLS + verificacao da CA + usuario/senha.
//   - Last Will: se cair, o broker publica "offline" (retido) em .../status.
//   - Reconectar com espera crescente (5 s -> 60 s) sem travar o loop.
//   - Receber e VALIDAR comandos e entrega-los a aplicacao, que decide (automacao soberana).
//   - Oferecer mqttPublica()/mqttPublicaInteiro() ao restante do firmware.
//  Broker, porta, topicos e CA: config_MQTT.h.  Usuario/senha: credenciais.h.
//
//  A APLICACAO (o .ino) precisa implementar estas duas funcoes:
// =====================================================================================

// Pedido de ligar/desligar vindo da internet. Retorne true se a automacao local aceitou.
bool aplicacaoSolicitaSaida(bool ligar);
// Estado FISICO atual da saida (rele), usado na resposta.
bool aplicacaoLeEstadoSaida();

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>   // Biblioteca "PubSubClient" de Nick O'Leary (Gerenciador de Bibliotecas)

WiFiClientSecure clienteSeguroMqtt;
PubSubClient mqtt(clienteSeguroMqtt);

// true = mostra no Serial cada publicacao ("MQTT > topico = valor"). Alterne com 1/0 no Serial.
bool mqttLogDetalhado = false;

// ---- Estado da conexao ----
char mqttClientId[32] = "";
unsigned long mqttUltimaTentativaMs = 0;
unsigned long mqttEsperaAtualMs = MQTT_ESPERA_RECONEXAO_INICIAL_MS;
bool mqttTentarImediatamente = true;
bool mqttEstavaConectado = false;
unsigned long mqttInicioAssinaturaMs = 0;
// Incrementa a cada conexao bem-sucedida. Publicacoes.h usa isso para republicar
// todos os estados retidos depois de uma reconexao.
uint32_t mqttGeracaoConexao = 0;

// ---- Comandos remotos (recebidos no callback, executados no loop) ----
enum ComandoSaidaMqtt : uint8_t { CMD_NENHUM, CMD_LIGAR, CMD_DESLIGAR, CMD_INVALIDO };
ComandoSaidaMqtt mqttComandoPendente = CMD_NENHUM;
bool mqttLimparComandoRetido = false;
bool mqttJaProcessouComando = false;
unsigned long mqttUltimoComandoMs = 0;
char mqttRespostaPendente[112] = "";

// ============================== UTILITARIOS ==========================================

bool mqttConectado() {
  return WiFi.status() == WL_CONNECTED && mqtt.connected();
}

const char *descreveEstadoMqtt(int estado) {
  switch (estado) {
    case MQTT_CONNECTION_TIMEOUT:      return "tempo esgotado (broker nao respondeu)";
    case MQTT_CONNECTION_LOST:         return "conexao perdida";
    case MQTT_CONNECT_FAILED:          return "falha de rede/TLS (veja o erro TLS acima)";
    case MQTT_DISCONNECTED:            return "desconectado";
    case MQTT_CONNECTED:               return "conectado";
    case MQTT_CONNECT_BAD_PROTOCOL:    return "protocolo recusado";
    case MQTT_CONNECT_BAD_CLIENT_ID:   return "client id recusado";
    case MQTT_CONNECT_UNAVAILABLE:     return "broker indisponivel";
    case MQTT_CONNECT_BAD_CREDENTIALS: return "usuario/senha incorretos (confira credenciais.h)";
    case MQTT_CONNECT_UNAUTHORIZED:    return "nao autorizado (confira usuario e ACL no EMQX)";
    default:                           return "desconhecido";
  }
}

// Publica um texto. Em caso de falha derruba a conexao para forcar reconexao limpa.
bool mqttPublica(const char *topico, const char *payload, bool reter) {
  if (!mqttConectado()) {
    return false;
  }
  if (mqtt.publish(topico, payload, reter)) {
    if (mqttLogDetalhado) {
      Serial.print("MQTT > ");
      Serial.print(topico);
      Serial.print(" = ");
      Serial.println(payload);
    }
    return true;
  }
  Serial.print("Erro ao publicar em ");
  Serial.print(topico);
  Serial.println(". Conexao MQTT sera refeita.");
  mqtt.disconnect();
  return false;
}

bool mqttPublicaInteiro(const char *topico, int32_t valor, bool reter) {
  char texto[12];
  snprintf(texto, sizeof(texto), "%ld", (long)valor);
  return mqttPublica(topico, texto, reter);
}

// ============================ VALIDACAO DE COMANDOS ==================================
// Lista branca: somente estes textos sao aceitos (maiusculas/minusculas e espacos nas
// pontas sao ignorados). Qualquer outra coisa e recusada e respondida em .../saida/resposta.
//   LIGAR:    "1"  "ligar"     "on"
//   DESLIGAR: "0"  "desligar"  "off"
ComandoSaidaMqtt interpretaComandoSaida(const uint8_t *payload, unsigned int tamanho) {
  if (payload == nullptr || tamanho == 0 || tamanho > MQTT_TAMANHO_MAXIMO_COMANDO) {
    return CMD_INVALIDO;
  }

  char texto[MQTT_TAMANHO_MAXIMO_COMANDO + 1];
  unsigned int n = 0;
  for (unsigned int i = 0; i < tamanho; i++) {
    char c = (char)payload[i];
    if (c == '\0') {
      return CMD_INVALIDO;          // bytes nulos no meio: payload suspeito
    }
    if (c >= 'A' && c <= 'Z') {
      c = c - 'A' + 'a';
    }
    texto[n++] = c;
  }
  texto[n] = '\0';

  // Remove espacos/quebras de linha nas pontas.
  char *inicio = texto;
  while (*inicio == ' ' || *inicio == '\t' || *inicio == '\r' || *inicio == '\n') inicio++;
  char *fim = texto + n;
  while (fim > inicio && (fim[-1] == ' ' || fim[-1] == '\t' || fim[-1] == '\r' || fim[-1] == '\n')) fim--;
  *fim = '\0';

  if (strcmp(inicio, "1") == 0 || strcmp(inicio, "ligar") == 0 || strcmp(inicio, "on") == 0) {
    return CMD_LIGAR;
  }
  if (strcmp(inicio, "0") == 0 || strcmp(inicio, "desligar") == 0 || strcmp(inicio, "off") == 0) {
    return CMD_DESLIGAR;
  }
  return CMD_INVALIDO;
}

// Callback da biblioteca: apenas valida e ENFILEIRA. Nada de hardware aqui.
void mqttAoReceberMensagem(char *topico, byte *payload, unsigned int tamanho) {
  if (strcmp(topico, TOPICO_SAIDA_COMANDO) != 0) {
    return;  // so existe um topico assinado; qualquer outro e ignorado
  }

  if (tamanho == 0) {
    return;  // mensagem vazia = limpeza de mensagem retida (inclusive a nossa)
  }

  // Mensagens entregues logo apos a assinatura sao RETIDAS (antigas). Nunca executar.
  if (millis() - mqttInicioAssinaturaMs < MQTT_JANELA_DESCARTE_RETIDOS_MS) {
    Serial.println("MQTT: comando retido (antigo) descartado; sera apagado do broker.");
    mqttLimparComandoRetido = true;
    return;
  }

  ComandoSaidaMqtt comando = interpretaComandoSaida(payload, tamanho);
  if (comando == CMD_INVALIDO) {
    Serial.println("MQTT: comando invalido recusado.");
    snprintf(mqttRespostaPendente, sizeof(mqttRespostaPendente),
             "recusado: comando invalido (use 1/0, ligar/desligar ou on/off)");
    return;
  }
  mqttComandoPendente = comando;
}

// Executa no loop (fora do callback) o comando validado.
void mqttProcessaComandoPendente() {
  if (mqttLimparComandoRetido) {
    if (mqttPublica(TOPICO_SAIDA_COMANDO, "", true)) {
      mqttLimparComandoRetido = false;
    }
  }

  if (mqttComandoPendente != CMD_NENHUM) {
    const bool ligar = (mqttComandoPendente == CMD_LIGAR);
    mqttComandoPendente = CMD_NENHUM;
    const unsigned long agora = millis();

    if (mqttJaProcessouComando && agora - mqttUltimoComandoMs < MQTT_INTERVALO_MINIMO_COMANDOS_MS) {
      snprintf(mqttRespostaPendente, sizeof(mqttRespostaPendente),
               "recusado: aguarde %lu s entre comandos", MQTT_INTERVALO_MINIMO_COMANDOS_MS / 1000UL);
    } else {
      mqttJaProcessouComando = true;
      mqttUltimoComandoMs = agora;
      Serial.print("MQTT: comando remoto ");
      Serial.println(ligar ? "LIGAR" : "DESLIGAR");
      // A automacao local decide (mesmas regras de um botao fisico).
      const bool aceito = aplicacaoSolicitaSaida(ligar);
      snprintf(mqttRespostaPendente, sizeof(mqttRespostaPendente),
               "%s: %s | saida=%d",
               aceito ? "aceito" : "recusado pela automacao local",
               ligar ? "ligar" : "desligar",
               aplicacaoLeEstadoSaida() ? 1 : 0);
    }
  }

  if (mqttRespostaPendente[0] != '\0') {
    mqttPublica(TOPICO_SAIDA_RESPOSTA, mqttRespostaPendente, false);
    mqttRespostaPendente[0] = '\0';
  }
}

// ============================== CONEXAO ==============================================

void mqttInicializa() {
  clienteSeguroMqtt.setCACert(MQTT_CA_CERT);
  clienteSeguroMqtt.setHandshakeTimeout(MQTT_TIMEOUT_HANDSHAKE_TLS_S);
  mqtt.setServer(MQTT_HOST, MQTT_PORTA);
  mqtt.setKeepAlive(MQTT_KEEPALIVE_S);
  mqtt.setSocketTimeout(MQTT_TIMEOUT_SOCKET_S);
  mqtt.setBufferSize(MQTT_TAMANHO_BUFFER);
  mqtt.setCallback(mqttAoReceberMensagem);
}

void montaClientIdMqtt() {
  uint8_t mac[6];
  WiFi.macAddress(mac);
  snprintf(mqttClientId, sizeof(mqttClientId), MQTT_PREFIXO_CLIENT_ID "%02x%02x%02x",
           mac[3], mac[4], mac[5]);
}

bool mqttConecta() {
  if (mqttClientId[0] == '\0') {
    montaClientIdMqtt();
  }

  Serial.print("Conectando ao broker MQTT ");
  Serial.print(MQTT_HOST);
  Serial.print(":");
  Serial.print(MQTT_PORTA);
  Serial.print(" (TLS) como ");
  Serial.println(mqttClientId);

  // Last Will: "offline" retido em .../status se a conexao cair sem aviso.
  bool ok = mqtt.connect(mqttClientId, MQTT_USUARIO, MQTT_SENHA,
                         TOPICO_STATUS, 1, true, PAYLOAD_OFFLINE, true);
  if (!ok) {
    char erroTls[100];
    if (clienteSeguroMqtt.lastError(erroTls, sizeof(erroTls)) != 0) {
      Serial.print("  Erro TLS: ");
      Serial.println(erroTls);
    }
    Serial.print("  Falha MQTT: ");
    Serial.println(descreveEstadoMqtt(mqtt.state()));
    return false;
  }

  mqtt.publish(TOPICO_STATUS, PAYLOAD_ONLINE, true);
  if (!mqtt.subscribe(TOPICO_SAIDA_COMANDO, 1)) {
    Serial.println("  ALERTA: falha ao assinar o topico de comando.");
  }
  mqttInicioAssinaturaMs = millis();
  mqttGeracaoConexao++;
  Serial.println("Conectado ao EMQX. Status 'online' publicado.");
  return true;
}

// Chamado pelo gerenciador de conectividade a cada volta do loop.
void mqttGerencia() {
  if (WiFi.status() != WL_CONNECTED) {
    if (mqtt.connected()) {
      mqtt.disconnect();
    }
    if (mqttEstavaConectado) {
      Serial.println("MQTT desconectado (sem Wi-Fi).");
    }
    mqttEstavaConectado = false;
    mqttTentarImediatamente = true;
    return;
  }

  if (mqtt.connected()) {
    mqtt.loop();
    mqttProcessaComandoPendente();
    return;
  }

  if (mqttEstavaConectado) {
    Serial.print("Conexao MQTT perdida: ");
    Serial.println(descreveEstadoMqtt(mqtt.state()));
    mqttEstavaConectado = false;
    mqttTentarImediatamente = true;
    mqttEsperaAtualMs = MQTT_ESPERA_RECONEXAO_INICIAL_MS;
  }

  const unsigned long agora = millis();
  if (!mqttTentarImediatamente && agora - mqttUltimaTentativaMs < mqttEsperaAtualMs) {
    return;
  }
  mqttTentarImediatamente = false;
  mqttUltimaTentativaMs = agora;

  if (mqttConecta()) {
    mqttEstavaConectado = true;
    mqttEsperaAtualMs = MQTT_ESPERA_RECONEXAO_INICIAL_MS;
    return;
  }

  mqttEsperaAtualMs = mqttEsperaAtualMs * 2;
  if (mqttEsperaAtualMs > MQTT_ESPERA_RECONEXAO_MAXIMA_MS) {
    mqttEsperaAtualMs = MQTT_ESPERA_RECONEXAO_MAXIMA_MS;
  }
  Serial.print("  Nova tentativa em ");
  Serial.print(mqttEsperaAtualMs / 1000UL);
  Serial.println(" s. A automacao local continua funcionando.");
}

// Reconexao manual (terminal, opcao '5'): avisa "offline" antes de sair de forma limpa,
// pois uma desconexao limpa NAO dispara o Last Will.
void mqttForcaReconexao() {
  if (mqtt.connected()) {
    mqtt.publish(TOPICO_STATUS, PAYLOAD_OFFLINE, true);
    mqtt.disconnect();
  }
  mqttEstavaConectado = false;
  mqttTentarImediatamente = true;
  mqttEsperaAtualMs = MQTT_ESPERA_RECONEXAO_INICIAL_MS;
  Serial.println("Reconexao MQTT solicitada.");
}
