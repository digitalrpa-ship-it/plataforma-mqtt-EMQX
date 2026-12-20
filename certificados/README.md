# Certificados

`emqxsl-ca.crt` é o certificado **público** da autoridade certificadora (CA) usada pelo
EMQX Cloud Serverless: **DigiCert Global Root G2**.

| Campo | Valor |
|-------|-------|
| Emissor/Assunto | DigiCert Global Root G2 |
| Válido até | 15/01/2038 |
| SHA-256 | `CB:3C:CB:B7:60:31:E5:E0:13:8F:8D:D3:9A:23:F9:DE:47:FF:C3:5E:43:C1:14:4C:EA:27:D4:6A:5A:B1:CB:5F` |

Ele **não é segredo**: serve para o ESP32 conferir que está falando com o broker verdadeiro.
O mesmo conteúdo está embutido em `exemplos/esp32-emqx-basico/config_MQTT.h` (`MQTT_CA_CERT`).

Sempre confira no console do EMQX (Overview do deployment → *CA Certificate*) se a CA
ainda é a mesma antes de começar um projeto novo. Se mudar, baixe a nova e substitua nos dois lugares.

Chaves privadas (`*.key`, `*.pem`) nunca devem ser colocadas aqui: o `.gitignore` já as bloqueia.
