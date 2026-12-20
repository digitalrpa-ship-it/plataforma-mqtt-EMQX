# 01 · Visão geral e arquitetura

## O que este padrão resolve

Conectar um ESP32 a um broker MQTT na nuvem para **monitorar** (publicar leituras e estados)
e **comandar** (receber pedidos) pela internet, sem abrir mão de segurança e sem que uma
queda de internet afete o funcionamento local do equipamento.

## Por que EMQX Cloud Serverless

| Necessidade | Como o EMQX Cloud Serverless atende |
|-------------|-------------------------------------|
| Segurança | Só aceita conexões **TLS** (8883 MQTT, 8084 WebSocket). Não aceita conexão anônima. |
| Controle de acesso | Usuário e senha por dispositivo + **ACL** (regras de autorização por tópico). |
| Custo | Plano Serverless com cota gratuita mensal (consulte a página de preços do EMQX). |
| Padrão aberto | MQTT 3.1.1/5.0 puro: funciona com PubSubClient, MQTTX, Node-RED, apps web, Python etc. |
| Sem servidor próprio | Nada para manter ligado em casa ou na empresa. |

## Arquitetura de referência (HydroFlow)

```
 [Transmissores RF]  --nRF24L01-->  [Receptor RF ATmega328]  --Serial-->  [Gateway ESP32]
  nível, transbordo                   separa por PIPE                    automação local
                                                                          |
                                                                          | MQTT sobre TLS (8883)
                                                                          v
                                                                [EMQX Cloud Serverless]
                                                                          ^
                                                                          | MQTT/TLS ou WSS (8084)
                                                     [App / Dashboard / MQTTX / Node-RED]
```

O mesmo desenho serve para qualquer projeto: **um dispositivo central (ESP32)** fala com a
nuvem; sensores e atuadores conversam só com ele.

## Fluxo de dados

1. O ESP32 conecta no Wi-Fi e acerta o relógio por NTP (necessário para validar o certificado TLS).
2. Abre a conexão TLS com o broker, conferindo o certificado da CA.
3. Envia usuário/senha e registra o **Last Will** (`status = offline`, retido).
4. Publica `status = online` (retido) e assina o tópico de comandos.
5. Publica cada valor **somente quando muda**, sempre retido.
6. Ao receber um comando: valida, enfileira e executa **no loop**, passando pela automação local.
7. Publica a resposta do comando (aceito/recusado + motivo).
8. Se a conexão cair, o broker publica `offline` sozinho; o ESP32 tenta voltar com espera crescente.

## Decisões de projeto (e por quê)

| Decisão | Motivo |
|---------|--------|
| Automação local soberana | A bomba/atuador nunca depende da internet para operar com segurança. |
| Comando sempre passa pela automação | O app não consegue, por exemplo, ligar a bomba com o reservatório cheio. |
| Valores retidos | Quem abre o app recebe o último valor na hora, sem esperar a próxima leitura. |
| Comando **não** retido | Evita que um comando velho seja executado quando o ESP32 reinicia. |
| Publicar só quando muda | Economiza mensagens (cota do Serverless) e banda. |
| Republicar tudo após reconectar | O valor pode ter mudado enquanto estava offline. |
| Client ID com final do MAC | Único por placa, evita uma placa derrubar a outra. |
| Configuração em um só arquivo | Trocar broker/tópicos sem caçar valores pelo código. |
