# 04 · Padrão de tópicos e payloads

## Regras de nomenclatura

```
<projeto>/<local>/<grandeza>[/<subgrandeza>]
```

- Sempre **minúsculas**, sem acentos e sem espaços (use `-` se precisar).
- `<local>` identifica o dispositivo/instalação e casa com a ACL do usuário (`<projeto>/<local>/#`).
- Um valor por tópico, payload em texto simples (`80`, `1`, `online`). Para muitos campos,
  use JSON curto em um tópico próprio.

## Exemplo real (HydroFlow, local `castelo`)

| Tópico | Payload | Retido | Quem publica |
|--------|---------|--------|--------------|
| `hydroflow/castelo/status` | `online` / `offline` (Last Will) | Sim | Gateway / broker |
| `hydroflow/castelo/nivel` | `0..100` (%) · `253` fluxo anômalo · `254` sem comunicação · `255` expansor ausente | Sim | Gateway |
| `hydroflow/castelo/alarme` | `0` normal · `1` transbordo | Sim | Gateway |
| `hydroflow/castelo/bomba/estado` | `0`/`1` = estado **físico** do relé | Sim | Gateway |
| `hydroflow/castelo/bomba/comando` | `1/0`, `ligar/desligar`, `on/off` | **Não** | App |
| `hydroflow/castelo/bomba/resposta` | `aceito: ...` / `recusado: <motivo>` | Não | Gateway |
| `hydroflow/castelo/diagnostico` | `BOOT motivo=... \| total watchdog=N ... \| fw=...` | Sim | Gateway |

## Retain e QoS

| Tipo de tópico | Retain | QoS | Por quê |
|----------------|--------|-----|---------|
| Estado/leitura (`status`, `nivel`, `estado`) | **Sim** | 0 ou 1 | Quem conectar depois vê o último valor |
| Comando | **Não** | 1 | Comando velho não pode ser executado ao religar |
| Resposta/evento | Não | 0 | Só interessa a quem está olhando agora |

> PubSubClient publica com QoS 0 e assina com QoS 0 ou 1. O Last Will pode ser QoS 1.

## Códigos especiais

Reserve valores fora da faixa válida para diagnóstico (como 253/254/255 no nível) e
documente-os aqui. Assim o app distingue "0 %" de "sem leitura".
