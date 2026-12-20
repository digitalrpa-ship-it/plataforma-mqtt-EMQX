# 09 · Exemplo: nível por boias e acionamento local da bomba (HidroFlow 1.4.0)

Este capítulo documenta como o **HidroFlow** (ESP32-S3-Zero com display redondo GC9B72) lê o nível da caixa por 5 chaves boia e **aciona a bomba localmente**. O EMQX Cloud só fica sabendo do resultado.
É uma aplicação direta do princípio 1 do guia: **a automação local é soberana**. A bomba liga e desliga sem internet, e o MQTT só monitora.

> Os valores abaixo (pinos, limites e tempos) são os do HidroFlow. Ajuste para o seu projeto.
> Como todo o repositório, este texto usa só *placeholders* para broker e credenciais.

---

## Ligações

| Função | Pino (ESP32-S3-Zero) | Ligação |
|---|---|---|
| Boia 20 % | GP1 | Contato entre o pino e o GND |
| Boia 40 % | GP2 | Contato entre o pino e o GND |
| Boia 60 % | GP4 | Contato entre o pino e o GND |
| Boia 80 % | GP5 | Contato entre o pino e o GND |
| Boia 100 % | GP6 | Contato entre o pino e o GND |
| **Bomba** | **GP3** (saída) | Entrada do módulo relé / SSR que aciona o contator |

- **Boias:** ativas em nível baixo, com pull-up **interno** (`INPUT_PULLUP`). Com cabo longo ou perto da bomba, acrescente um pull-up externo de 4,7 a 10 kΩ para 3,3 V e um capacitor de 100 nF para o GND em cada pino.
- **Bomba:** **nunca** ligue direto no ESP32. Use módulo relé com transistor/optoacoplador ou um SSR, que por sua vez aciona o contator.
- **Pull-down de 10 kΩ do pino da bomba ao GND:** garante a bomba desligada durante a partida e a gravação da placa.
- Relé que aciona com nível baixo? Inverta a lógica da saída (`BOMBA_ATIVA_EM_ALTO = false`).
- O GP3 é pino de *strapping* do ESP32-S3 (seleção do JTAG). Como saída, com pull-down, não há problema. Para entrada de boia ele foi evitado.

## Leitura do nível

- Nível = altura da **boia mais alta acionada**. Os valores possíveis são 0, 20, 40, 60, 80 e 100 %.
- **Debounce de 3 s:** a leitura só é aceita depois de ficar igual por 3 s seguidos, e qualquer piscada de qualquer boia zera a contagem. Isso absorve o balanço da água caindo na caixa, quando a boia abre e fecha no limiar.
- **Boias incoerentes:** uma boia acionada acima de outra seca (ex.: 60 % com água e 40 % seco) indica boia travada ou fio partido. O display mostra "VERIFICAR BOIAS" e o MQTT publica `ok:false`.

```cpp
// Coerente = acionadas "empilhadas" de baixo para cima (00011, 00111...)
bool boiasCoerentes(uint8_t m) { return (m & (m + 1)) == 0; }
```

## Lógica da bomba

| Condição | Ação |
|---|---|
| Nível **≤ 40 %** | **Liga** |
| Nível **≥ 100 %** | **Desliga** (caixa cheia) |
| Entre os dois | Mantém o estado (histerese: a bomba faz ciclos completos, sem liga/desliga em volta de 40 %) |

### Proteções

| Estado | Quando | Ação |
|---|---|---|
| `bloqueada` | Boias incoerentes | Desliga na hora, porque o nível não é confiável. Volta ao normal quando as boias voltam a fazer sentido |
| `falha` | Ligada há **30 min sem o nível subir** | Desliga para não rodar a seco (cisterna vazia, bomba queimada, registro fechado) |
| Rearme automático | **30 min** depois da falha | Volta à lógica normal |
| Falha definitiva | **3 falhas seguidas** | Fica em falha até o técnico rearmar (comando serial `bomba rearmar` ou reinício). O contador zera quando a caixa enche |
| Tempo mínimo desligada | **1 min** | Protege o motor. Também evita religar logo após um reinício da placa |

Resumo da máquina de estados:

```
            nivel <= 40 % (e 1 min desligada)
DESLIGADA ─────────────────────────────────────▶ LIGADA
    ▲  ◀──────────── nivel >= 100 % ──────────────┘ │
    │                                               │ 30 min sem o nivel subir
    │  rearme (30 min, ate 3x; depois so manual)    ▼
    └────────────────────────────────────────── FALHA

qualquer estado ── boias incoerentes ──▶ BLOQUEADA ── boias ok ──▶ DESLIGADA
```

## Display

Um chip no topo da tela mostra o estado da bomba: **Bomba desligada** em cinza, **Bomba ligada** em verde (ícone de rotor com pás), **Bomba em falha** em vermelho e **Bomba bloqueada** em âmbar.

## Tópicos MQTT

Seguindo o [padrão de tópicos](04-padrao-de-topicos.md), com `<projeto>/<local>` = `hidroflow/<local>`:

| Tópico | Payload | Retido | Quando |
|---|---|---|---|
| `hidroflow/<local>/status` | `online` / `offline` (Last Will) | Sim | Ao conectar / se cair |
| `hidroflow/<local>/nivel` | `0..100` | Sim | Quando muda, a cada reconexão e a cada 5 min |
| `hidroflow/<local>/situacao` | `vazia` · `critico` · `baixo` · `bom` · `cheia` | Sim | Quando muda |
| `hidroflow/<local>/bomba` | `desligada` · `ligada` · `falha` · `bloqueada` | Sim | Quando muda e a cada reconexão |
| `hidroflow/<local>/boias` | `{"boias":[1,1,0,0,0],"ok":true}` (20 → 100 %, 1 = com água) | Sim | Quando muda e a cada reconexão |
| `hidroflow/<local>/sinal` | RSSI em dBm | Sim | Ao conectar e se mudar ≥ 5 dBm (máx. 1x/min) |
| `hidroflow/<local>/diagnostico` | `BOOT motivo=... \| fw=1.4.0 \| ip=... \| sinal=... \| conexoes=N` | Sim | A cada conexão |

Diferença para o exemplo do HydroFlow do capítulo 04: aqui a bomba **não aceita comando remoto**. O tópico `bomba` informa o estado lógico (com o motivo de parada) em vez de `0/1`. Se no futuro for preciso comandar pelo app, siga o padrão `bomba/comando` + `bomba/resposta`, com lista branca e ACL própria.

## Comandos do Monitor Serial (técnico)

| Comando | Faz |
|---|---|
| `bomba` | Estado, há quanto tempo, limites e nível do pino da saída |
| `bomba rearmar` | Tira a bomba da falha |
| `boias` | Estado de cada boia e volta à leitura real |
| `0..100` / `demo` | Simula o nível. **Atenção: a bomba real obedece ao nível simulado** |

## Roteiro de teste na bancada

Use um LED com resistor de 330 Ω no pino da bomba, ou o relé sem carga, e o MQTTX assinando `hidroflow/<local>/#`.

1. Grave a placa. Na partida a bomba fica **desligada**.
2. Ligue GP1 e GP2 ao GND (40 %). Após 3 s o nível vai a 40 %. Após 1 min a bomba **liga** e o MQTTX recebe `bomba = ligada`.
3. Ligue GP4, GP5 e GP6 (100 %). A bomba **desliga** (`desligada`).
4. Simule incoerência: GP4 no GND e GP2 solto. Aparecem "VERIFICAR BOIAS" e `bomba = bloqueada`, e `boias` publica `ok:false`.
5. Teste de falha: reduza temporariamente o tempo "sem subir" para 1 min, deixe a bomba ligada com o nível parado e confira `bomba = falha`. Use `bomba rearmar`.
