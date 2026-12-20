# 02 · Configurar o EMQX Cloud

> Os nomes de menus podem mudar com atualizações do console. Os passos abaixo refletem o
> console de dezembro de 2026. Documentação oficial: <https://docs.emqx.com/en/cloud/latest/>

## 1. Criar o deployment

1. Acesse <https://www.emqx.com/en/cloud> e crie uma conta.
2. **New Deployment** → plano **Serverless** → escolha a região mais próxima.
3. Defina um limite de gasto (*spend limit*) se quiser garantir que nunca será cobrado além da cota gratuita.
4. Na página **Overview** do deployment anote:
   - **Endereço** (ex.: `xxxxxxxx.ala.us-east-1.emqxsl.com`)
   - **Portas**: `8883` (MQTT sobre TLS) e `8084` (WebSocket sobre TLS)
   - **CA Certificate**: baixe e compare com [`certificados/emqxsl-ca.crt`](../certificados/emqxsl-ca.crt)

O Serverless **não aceita** as portas sem criptografia (1883/8083), **não aceita** conexão
anônima e exige **SNI** (por isso use sempre o nome do host, nunca o IP).

## 2. Criar usuários (Autenticação)

Menu **Access Control → Authentication** (ou *Client Authentication*) → **Add**.

Crie **um usuário por dispositivo** e um para aplicativos/testes. Convenção sugerida:

| Usuário | Uso | Exemplo |
|---------|-----|---------|
| `gw-<local>` | Gateway ESP32 de um local | `gw-castelo` |
| `app-<nome>` | App/dashboard do usuário | `app-painel` |
| `admin-<nome>` | Testes com MQTTX (acesso amplo) | `admin-bancada` |

Senhas: longas (20+ caracteres), geradas por gerenciador de senhas, diferentes para cada usuário.
Guarde-as no gerenciador de senhas e **somente** no `credenciais.h` local.

## 3. Criar regras de acesso (Autorização / ACL)

Menu **Access Control → Authorization** → **Add**.

Regra recomendada para cada gateway (exemplo `gw-castelo`):

| Usuário | Tópico | Ação | Permissão |
|---------|--------|------|-----------|
| `gw-castelo` | `hydroflow/castelo/#` | Publish & Subscribe | Allow |

E, se o console permitir, defina a regra padrão para **negar** o que não estiver liberado.
Assim, mesmo que a senha de um dispositivo vaze, o invasor só alcança os tópicos daquele local.

Para o app: libere `hydroflow/#` com Subscribe e somente os tópicos `.../comando` com Publish.

## 4. Conferir o certificado da CA

O ESP32 precisa do certificado da CA em formato PEM dentro do firmware
(`MQTT_CA_CERT` em `config_MQTT.h`). No HydroFlow foi usado o **DigiCert Global Root G2**
(válido até 15/01/2038). Sempre confirme baixando o *CA Certificate* da página Overview: se
for diferente, use o que o console fornecer.

## 5. Teste antes do firmware

Antes de gravar o ESP32, teste o usuário do gateway no **MQTTX** (ver [05](05-testes-com-mqttx.md)).
Se o MQTTX não conectar, o ESP32 também não vai: resolva primeiro no console.
