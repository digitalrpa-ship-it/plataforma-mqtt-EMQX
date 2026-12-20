# 05 · Testes de bancada com MQTTX

Baixe o MQTTX em <https://mqttx.app/>.

## Nova conexão

| Campo | Valor |
|-------|-------|
| Host | `mqtts://` + `xxxxxxxx.ala.<regiao>.emqxsl.com` |
| Porta | `8883` |
| SSL/TLS | Ligado · *CA signed server* (ou carregar `certificados/emqxsl-ca.crt`) |
| Usuário/Senha | usuário de testes (ex.: `admin-bancada`) |
| Client ID | qualquer único, ex.: `mqttx-bancada` |
| Assinar | `<projeto>/<local>/#` com QoS 1 |

## Roteiro (exemplo HydroFlow)

| # | Ação | Resultado esperado |
|---|------|--------------------|
| a | Ligar o ESP32 | Em segundos: `status=online`, `diagnostico`, `bomba/estado` |
| b | Publicar `1` em `.../bomba/comando` **sem** Retain | `resposta = aceito: ligar ...` e `estado=1` (sem sensor na bancada: `recusado pela automacao local`, que é o fail-safe correto) |
| c | Publicar `abc` | `recusado: comando invalido` |
| c2 | Publicar `1` e `0` em menos de 2 s | `recusado: aguarde 2 s entre comandos` |
| d | Publicar `1` **com** Retain e resetar o ESP32 | Serial: `comando retido (antigo) descartado`; bomba **não** obedece; retido some do broker |
| e | Cortar a alimentação do ESP32 | Em até ~45 s: `status=offline` (Last Will) |
| f | Desligar o roteador | Automação local continua; LED MQTT pisca; ao voltar reconecta sozinho e republica tudo |
| g | Conectar no MQTTX com o usuário do gateway e publicar em `<projeto>/outro/teste` | EMQX **nega** (ACL funcionando) |

## Monitor Serial (115200)

No HydroFlow: `1` liga logs detalhados (`MQTT > topico = valor`), `0` desliga,
`4` reconecta Wi-Fi, `5` reconecta MQTT. Mantenha esse tipo de menu nos novos projetos:
ajuda muito na bancada.
