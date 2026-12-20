# 07 · Solução de problemas

| Sintoma (Serial / MQTTX) | Causa provável | Solução |
|--------------------------|----------------|---------|
| `Falta credenciais.h` na compilação | Arquivo não criado | Copie `credenciais_exemplo.h` para `credenciais.h` |
| `Preencha MQTT_SENHA ...` | Campo ainda `PREENCHA_AQUI` | Preencha `credenciais.h` |
| `Erro TLS: ... certificate verify failed` | CA errada ou relógio errado | Confira a CA no Overview; aguarde o NTP |
| Erro TLS `-5` / conexão recusada | SNI ausente (conectou por IP) | Use o nome do host em `MQTT_HOST` |
| `usuario/senha incorretos` (estado 4) | Credencial errada | Confira usuário/senha em Access Control |
| `nao autorizado` (estado 5) | ACL bloqueando | Libere `<projeto>/<local>/#` para o usuário |
| Conecta e cai em loop | Client ID duplicado (duas placas iguais) | Client ID com final do MAC |
| Publica mas nada aparece | ACL nega publish (sem erro no PubSubClient) | Teste com MQTTX usando o mesmo usuário |
| Mensagens longas não chegam | Buffer pequeno | `mqtt.setBufferSize(512)` ou maior |
| `status` não vira `offline` | Desconexão limpa | Publique `offline` antes de `disconnect()` |
| Reinícios com `WATCHDOG` no diagnóstico | Loop travado (ex.: `delay` longo) | Remover bloqueios; investigar antes de aumentar o timeout |
| `BROWNOUT` no diagnóstico | Fonte fraca (pico do Wi-Fi/TLS) | Fonte melhor, capacitor próximo ao ESP32 |

Códigos de `mqtt.state()` do PubSubClient: `-4` timeout · `-3` conexão perdida ·
`-2` falha de rede/TLS · `-1` desconectado · `0` conectado · `1` protocolo · `2` client id ·
`3` indisponível · `4` credenciais · `5` não autorizado.
