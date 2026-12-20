# Exemplo: ESP32 + EMQX Cloud (básico)

Sketch Arduino mínimo e completo seguindo o padrão do repositório.

## Como usar

1. Copie a pasta `esp32-emqx-basico` inteira (o nome da pasta deve ser igual ao do `.ino`).
2. Copie `credenciais_exemplo.h` para `credenciais.h` e preencha Wi-Fi, usuário e senha MQTT.
3. Em `config_MQTT.h` troque `MQTT_HOST`, `MQTT_PROJETO` e `MQTT_LOCAL`.
4. Instale a biblioteca **PubSubClient** (Nick O'Leary).
5. Placa "ESP32 Dev Module", compile e grave. Monitor Serial em 115200.

## Tópicos criados (com `MQTT_PROJETO=meuprojeto`, `MQTT_LOCAL=local1`)

| Tópico | Direção | Retido |
|--------|---------|--------|
| `meuprojeto/local1/status` | ESP32 → nuvem (online/offline, Last Will) | Sim |
| `meuprojeto/local1/leitura` | ESP32 → nuvem (0..100) | Sim |
| `meuprojeto/local1/saida/estado` | ESP32 → nuvem (0/1) | Sim |
| `meuprojeto/local1/saida/comando` | nuvem → ESP32 (`1/0`, `ligar/desligar`, `on/off`) | **Não** |
| `meuprojeto/local1/saida/resposta` | ESP32 → nuvem | Não |

ACL do usuário no EMQX: `meuprojeto/local1/#` (Publish & Subscribe).

## Onde adaptar

- `aplicacaoSolicitaSaida()` e `automacaoLocal()`: suas regras locais.
- `publicaEstados()`: o que publicar (uma linha `publicaSeMudou` por valor).
- `config_MQTT.h`: novos tópicos.

> Este exemplo é uma versão genérica do código do HydroFlow Gateway V2.4.0-EMQX
> (compilado nos cores ESP32 2.0.9 e 3.3.x). Compile na sua IDE antes de usar em campo.
