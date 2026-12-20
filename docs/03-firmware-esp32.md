# 03 · Firmware ESP32

O exemplo completo está em [`exemplos/esp32-emqx-basico`](../exemplos/esp32-emqx-basico).
Ele é uma versão genérica do módulo MQTT do HydroFlow Gateway V2.4.0-EMQX.

## Organização dos arquivos

Cada arquivo tem **uma responsabilidade**. Para expandir o projeto você mexe em poucos lugares.

| Arquivo | Responsabilidade | Versionar? |
|---------|------------------|-----------|
| `credenciais.h` | Wi-Fi e usuário/senha MQTT | **Não** (está no `.gitignore`) |
| `credenciais_exemplo.h` | Modelo público com `PREENCHA_AQUI` | Sim |
| `valida_Credenciais.h` | **Barra a compilação** se `credenciais.h` faltar ou estiver incompleto | Sim |
| `config_MQTT.h` | Broker, porta, tópicos, CA, limites de segurança (**único lugar**) | Sim, com placeholder no host |
| `Cliente_MQTT.h` | Conexão TLS, Last Will, reconexão, validação de comandos, publicação | Sim |
| `esp32-emqx-basico.ino` | `setup()`/`loop()`, Wi-Fi, o que publicar e o que fazer com o comando | Sim |

No HydroFlow a divisão é a mesma, com nomes do projeto: `MQTT_Hydroflow.h` (conexão),
`Publicacoes.h` (o que publicar), `Conectividade_WiFi.h` (Wi-Fi + LEDs).

## Biblioteca e placa

- Biblioteca: **PubSubClient** (Nick O'Leary), pelo Gerenciador de Bibliotecas.
- Placa: "ESP32 Dev Module". O código do HydroFlow compila nos cores **2.0.9** e **3.3.x**.
- `WiFiClientSecure` já vem no core do ESP32.

## Pontos-chave do código

### 1. Credenciais fora do código e validadas na compilação

```cpp
#if __has_include("credenciais.h")
#include "credenciais.h"
#else
#error "Falta credenciais.h: copie credenciais_exemplo.h para credenciais.h e preencha."
#endif
static_assert(!credencialTextosIguais(MQTT_SENHA, "PREENCHA_AQUI"), "Preencha MQTT_SENHA");
```

Impossível gravar um firmware "sem senha" por engano.

### 2. TLS com verificação da CA

```cpp
WiFiClientSecure clienteSeguro;
PubSubClient mqtt(clienteSeguro);

clienteSeguro.setCACert(MQTT_CA_CERT);          // NUNCA use setInsecure()
clienteSeguro.setHandshakeTimeout(12);          // segundos
mqtt.setServer(MQTT_HOST, 8883);                // use o NOME do host (SNI obrigatório)
mqtt.setKeepAlive(30);                          // broker declara offline em ~45 s
mqtt.setBufferSize(512);                        // tópico + payload
```

O relógio precisa estar certo para validar o certificado: chame
`configTime(0, 0, "pool.ntp.org", "time.google.com")` assim que o Wi-Fi conectar.

### 3. Client ID único e Last Will

```cpp
snprintf(clientId, sizeof(clientId), "hf-gw-castelo-%02x%02x%02x", mac[3], mac[4], mac[5]);

mqtt.connect(clientId, MQTT_USUARIO, MQTT_SENHA,
             TOPICO_STATUS, 1, true, "offline",   // Last Will: QoS 1, retido
             true);                                // clean session
mqtt.publish(TOPICO_STATUS, "online", true);
mqtt.subscribe(TOPICO_COMANDO, 1);
```

Uma desconexão **limpa** (`mqtt.disconnect()`) não dispara o Last Will: publique `offline`
manualmente antes, como faz `mqttForcaReconexao()`.

### 4. Reconexão com espera crescente, sem travar

```cpp
// 5 s -> 10 s -> 20 s -> 40 s -> 60 s (teto). Volta a 5 s ao conectar.
if (agora - ultimaTentativa < espera) return;   // nada de while()/delay()
if (!mqttConecta()) espera = min(espera * 2, 60000UL);
```

A automação local continua rodando entre as tentativas. Um **watchdog** de 30 s
(`enableLoopWDT()`) reinicia o ESP32 se o `loop()` travar, e o motivo do reinício é publicado
no tópico `diagnostico`.

### 5. Comandos remotos seguros

1. **Callback só valida e enfileira**: nada de hardware dentro do callback.
2. **Lista branca**: aceita só `1/0`, `ligar/desligar`, `on/off` (ignora maiúsculas/espaços), tamanho máximo 12 bytes, sem bytes nulos.
3. **Descarte de retidos**: o que chega nos 3 s após assinar é mensagem retida antiga → descartada e apagada do broker (publica payload vazio retido).
4. **Intervalo mínimo** de 2 s entre comandos (protege relé e motor).
5. **A automação decide**: o comando vira um *pedido* (`solicita_Comando_Manual_Bomba1(ligar)`) com as mesmas regras do botão físico.
6. **Sempre responde** em `.../resposta`: `aceito: ligar | bomba=1 | nivel=80` ou `recusado: <motivo>`.

### 6. Publicar só quando muda (e republicar após reconectar)

```cpp
struct ValorPublicado { int32_t ultimo; uint32_t geracao; };

bool publicaSeMudou(const char *topico, int32_t atual, ValorPublicado &reg) {
  if (reg.geracao == mqttGeracaoConexao && reg.ultimo == atual) return true;
  if (!mqttPublicaInteiro(topico, atual, true)) return false;   // retido
  reg.ultimo = atual; reg.geracao = mqttGeracaoConexao;
  return true;
}
```

`mqttGeracaoConexao` incrementa a cada conexão, forçando a republicação de tudo.

## Como expandir

- **Novo sensor/reservatório**: crie o tópico em `config_MQTT.h` e acrescente uma linha na
  tabela de publicações (no HydroFlow, `sensoresPublicados[]` em `Publicacoes.h`).
- **Novo comando**: novo tópico em `config_MQTT.h`, assinar em `mqttConecta()`, nova lista
  branca e novo pedido à automação. Nunca acione hardware direto no callback.
- **Novo local/dispositivo**: novo usuário + ACL no console e novo `MQTT_LOCAL`.
