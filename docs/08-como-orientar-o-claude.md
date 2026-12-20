# 08 · Como orientar o Claude a adicionar EMQX Cloud em um projeto

Este guia mostra **o que entregar ao Claude** e **como pedir**, para que ele adicione a
conexão EMQX Cloud em um projeto novo seguindo exatamente o padrão deste repositório.

## 1. Antes de pedir: prepare o terreno

| O quê | Onde | Observação |
|-------|------|-----------|
| Código atual do projeto | Pasta no computador ou repositório GitHub ligado ao projeto do Claude | Ele precisa ver o `.ino` e os `.h` |
| Este repositório como referência | Adicione `digitalrpa-ship-it/plataforma-mqtt-EMQX` ao projeto (Configurações do projeto → Repositórios) ou cite o link no pedido | Assim ele copia o padrão, não inventa outro |
| Endereço do broker | Console EMQX → Overview | Pode informar; não é senha |
| Nomes dos usuários MQTT | Console EMQX → Access Control | Informe **só os nomes** |
| **Senhas** | **Não informe** | Você preenche depois no `credenciais.h` |

> **Regra de ouro:** nunca cole senhas no chat. Peça ao Claude para deixar `PREENCHA_AQUI`.

## 2. Modelo de pedido (copie, preencha e envie)

```text
Quero adicionar conexão MQTT com o EMQX Cloud Serverless ao meu projeto <NOME DO PROJETO>.

REFERÊNCIA OBRIGATÓRIA
Siga o padrão do repositório github.com/digitalrpa-ship-it/plataforma-mqtt-EMQX
(docs/ e exemplos/esp32-emqx-basico). Se algo do meu projeto exigir sair do padrão,
me explique antes de fazer.

ONDE ESTÁ O CÓDIGO
<pasta no meu computador, ex.: C:\Users\...\MeuProjeto  |  ou repositório GitHub>
Sketch principal: <arquivo .ino>
Placa: <ESP32 Dev Module / outra>   Core ESP32: <versão, se souber>

BROKER
Host: <xxxxxxxx.ala.regiao.emqxsl.com>   Porta: 8883 (TLS)
Usuário do dispositivo: <gw-local>  (NÃO vou passar a senha: deixe PREENCHA_AQUI)
Local/identificador nos tópicos: <local>

O QUE PUBLICAR (estado, retido, só quando muda)
- <grandeza 1>: <faixa/valores>   ex.: nivel 0..100 %
- <grandeza 2>: <faixa/valores>   ex.: alarme 0/1
- status online/offline com Last Will
- diagnostico do boot (motivo do reset + contadores)

O QUE RECEBER (comandos, não retidos)
- <atuador>: <comandos aceitos>   ex.: bomba 1/0, ligar/desligar, on/off
- Regras locais que o comando NUNCA pode furar: <ex.: não ligar com nível 100 %>

REQUISITOS
- Automação local continua funcionando sem internet.
- TLS com verificação da CA (sem setInsecure), credenciais em credenciais.h (no .gitignore)
  com valida_Credenciais.h barrando a compilação.
- Configuração só em config_MQTT.h; um arquivo por responsabilidade.
- Reconexão com espera crescente, watchdog, comandos validados (lista branca,
  intervalo mínimo, descarte de retidos) e resposta em .../resposta.
- Não alterar a versão de produção: crie uma cópia nova com versão e data no nome
  e faça backup (zip) antes.

ENTREGAS
1. Código pronto para compilar (diga quais versões do core você testou).
2. LEIA-ME com: o que preencher, tópicos, como testar no MQTTX (roteiro a–g).
3. Lista do que eu preciso criar no console EMQX (usuários e regras de ACL).
```

## 3. Pedidos curtos para situações comuns

**Adicionar um sensor novo a um projeto que já usa o padrão**
```text
No projeto <X>, publique também <grandeza> do <sensor/PIPE> no tópico
<projeto>/<local>/<grandeza>, retido e só quando mudar, seguindo o padrão
plataforma-mqtt-EMQX (config_MQTT.h + tabela de publicações).
```

**Adicionar um novo comando remoto**
```text
No projeto <X>, aceite comandos em <projeto>/<local>/<atuador>/comando com a lista
branca <...>. O comando deve passar pela automação local (regras: <...>) e responder
em .../resposta. Siga o padrão plataforma-mqtt-EMQX.
```

**Migrar de outra plataforma (Adafruit IO, Blynk, broker local)**
```text
Migre o MQTT do projeto <X> de <plataforma> para EMQX Cloud seguindo
plataforma-mqtt-EMQX. Mantenha a produção intacta: faça backup e crie uma versão
de bancada separada. Liste o que muda nos tópicos.
```

**Revisar segurança**
```text
Revise o projeto <X> contra o checklist docs/06-seguranca.md do repositório
plataforma-mqtt-EMQX e me diga o que falta, sem alterar nada ainda.
```

## 4. Dicas para o Claude trabalhar melhor

- **Instruções do projeto**: coloque nas instruções do projeto do Claude uma linha como
  *"Para MQTT use o padrão de github.com/digitalrpa-ship-it/plataforma-mqtt-EMQX"*. Assim
  vale para todas as conversas sem repetir.
- **Uma mudança por pedido**: "adicionar EMQX" e "refazer a IHM" em pedidos separados.
- **Peça versão de bancada**: nunca deixe sobrescrever o código que está em campo.
- **Diga como você testa**: "testo com MQTTX e Monitor Serial 115200" ajuda ele a montar o roteiro.
- **Peça explicação das decisões** quando algo fugir do padrão.

## 5. Como conferir o que o Claude entregou

- [ ] Existe `credenciais_exemplo.h` com `PREENCHA_AQUI` e `credenciais.h` está no `.gitignore`.
- [ ] Broker, porta e tópicos só em `config_MQTT.h`.
- [ ] `setCACert()` presente; `setInsecure()` ausente.
- [ ] `connect()` com Last Will em `.../status`.
- [ ] Comando validado no callback e executado no `loop()` passando pela automação.
- [ ] LEIA-ME com roteiro de teste e lista do que criar no console.
- [ ] Compilou na sua IDE e passou no roteiro [05](05-testes-com-mqttx.md).
