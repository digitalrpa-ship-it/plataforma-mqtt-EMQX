# Plataforma MQTT EMQX Cloud para ESP32

Guia de referência e modelo de código para conectar dispositivos **ESP32** ao
**EMQX Cloud (Serverless)** com **MQTT sobre TLS**, de forma segura, robusta e fácil
de reaproveitar em novos projetos.

O padrão documentado aqui nasceu da migração do projeto **HydroFlow** (monitoramento e
automação de reservatórios com ESP32, ATmega328 e nRF24L01) do Adafruit IO para o EMQX
Cloud (Gateway V2.4.0-EMQX, versão de bancada de dezembro de 2026).

> **Atenção:** este repositório é público. Ele contém somente *placeholders*.
> Senhas, usuários reais e o endereço do seu broker ficam apenas no arquivo
> `credenciais.h` / `config_MQTT.h` da sua cópia local e **nunca** devem ser enviados ao GitHub.

---

## Para quem é

- Quem vai criar um **novo projeto** com ESP32 e quer publicar/receber dados pela internet.
- Quem quer **migrar** de outra plataforma (Adafruit IO, Blynk, broker local) para o EMQX Cloud.
- Quem quer **pedir ao Claude** para adicionar essa conexão em um projeto, com um modelo de pedido pronto.

## Começo rápido (5 passos)

1. **Crie o broker** no EMQX Cloud (plano Serverless) e anote o endereço `xxxxxxxx.ala.<regiao>.emqxsl.com`.
   ➜ [docs/02-configurar-emqx-cloud.md](docs/02-configurar-emqx-cloud.md)
2. **Crie um usuário MQTT por dispositivo** e uma **regra de ACL** limitando-o ao seu tópico (`projeto/local/#`).
3. **Copie o exemplo** [`exemplos/esp32-emqx-basico`](exemplos/esp32-emqx-basico) para o seu projeto,
   copie `credenciais_exemplo.h` para `credenciais.h` e preencha.
4. Ajuste **endereço do broker e tópicos** em `config_MQTT.h` (único lugar a mexer).
5. **Teste com o MQTTX** seguindo o roteiro ➜ [docs/05-testes-com-mqttx.md](docs/05-testes-com-mqttx.md)

## Índice da documentação

| # | Documento | Conteúdo |
|---|-----------|----------|
| 01 | [Visão geral e arquitetura](docs/01-visao-geral.md) | Por que EMQX, como as peças se encaixam, decisões de projeto |
| 02 | [Configurar o EMQX Cloud](docs/02-configurar-emqx-cloud.md) | Criar o deployment, usuários, ACL, certificado CA |
| 03 | [Firmware ESP32](docs/03-firmware-esp32.md) | Organização dos arquivos, TLS, Last Will, reconexão, comandos |
| 04 | [Padrão de tópicos e payloads](docs/04-padrao-de-topicos.md) | Como nomear tópicos, retain, QoS, códigos especiais |
| 05 | [Testes com MQTTX](docs/05-testes-com-mqttx.md) | Roteiro de teste de bancada passo a passo |
| 06 | [Segurança](docs/06-seguranca.md) | Checklist de boas práticas |
| 07 | [Solução de problemas](docs/07-solucao-de-problemas.md) | Erros comuns e como resolver |
| 08 | [Como orientar o Claude](docs/08-como-orientar-o-claude.md) | Modelo de pedido para adicionar EMQX em projetos futuros |
| 09 | [Exemplo: boias e bomba](docs/09-exemplo-boias-e-bomba.md) | Nível por 5 boias com debounce e acionamento local da bomba com proteções (HidroFlow 1.4.0) |

Versão em PDF: [`pdf/Guia-EMQX-Cloud-ESP32.pdf`](pdf/Guia-EMQX-Cloud-ESP32.pdf)

## Estrutura do repositório

```
plataforma-mqtt-EMQX/
├── README.md                  ← você está aqui
├── docs/                      ← guia completo, um assunto por arquivo
├── exemplos/
│   └── esp32-emqx-basico/     ← sketch Arduino pronto para copiar
├── certificados/
│   └── emqxsl-ca.crt          ← CA pública do EMQX Cloud (DigiCert Global Root G2)
├── pdf/                       ← documentação completa em PDF
├── ferramentas/               ← script que gera o PDF a partir dos .md
├── CHANGELOG.md
├── LICENSE                    ← MIT
└── .gitignore                 ← já bloqueia credenciais.h
```

## Princípios do padrão

1. **A automação local é soberana.** O dispositivo funciona sem internet; o MQTT só monitora e envia pedidos.
2. **TLS sempre**, com verificação do certificado da CA (nada de `setInsecure()`).
3. **Um usuário por dispositivo**, com ACL restrita ao próprio tópico.
4. **Segredos fora do código**: `credenciais.h` no `.gitignore` e compilação bloqueada se faltar algo.
5. **Configuração em um só lugar**: broker, porta, tópicos e limites em `config_MQTT.h`.
6. **Comandos remotos validados**: lista branca, intervalo mínimo e descarte de comandos retidos antigos.
7. **Estado visível**: `status` online/offline com Last Will e valores retidos para quem abrir o app.
8. **Reconexão sem travar**: espera crescente (5 s → 60 s) e watchdog.

## Requisitos

- Placa ESP32 (testado com "ESP32 Dev Module"), core Arduino-ESP32 **2.0.x ou 3.x**
- Arduino IDE 2.x (ou PlatformIO)
- Biblioteca **PubSubClient** (Nick O'Leary)
- Conta no [EMQX Cloud](https://www.emqx.com/en/cloud) (plano Serverless tem cota gratuita)
- [MQTTX](https://mqttx.app/) para testes

## Licença

[MIT](LICENSE). Use, copie e adapte livremente.
