# 06 · Checklist de segurança

## Credenciais
- [ ] `credenciais.h` no `.gitignore` **antes** do primeiro commit.
- [ ] `credenciais_exemplo.h` só com `PREENCHA_AQUI`.
- [ ] `valida_Credenciais.h` incluso: compilação falha se faltar algo.
- [ ] Senha diferente para cada dispositivo e para o app; 20+ caracteres.
- [ ] Nunca enviar senha por chat, e-mail, print ou issue. Se vazar: troque no console na hora.
- [ ] Repositório público? Use placeholder também no endereço do broker.

## Conexão
- [ ] TLS na porta 8883 com `setCACert()`; **nunca** `setInsecure()`.
- [ ] Usar o nome do host (SNI), não o IP.
- [ ] Relógio via NTP antes de validar o certificado.
- [ ] Client ID único por placa.

## Autorização
- [ ] Um usuário por dispositivo, ACL restrita a `<projeto>/<local>/#`.
- [ ] Regra padrão de negar o que não foi liberado.
- [ ] App com permissão de publicar só nos tópicos de comando.

## Comandos remotos
- [ ] Lista branca de payloads e tamanho máximo.
- [ ] Comandos não retidos; retidos antigos descartados e apagados.
- [ ] Intervalo mínimo entre comandos.
- [ ] Automação local decide; o comando é só um pedido.
- [ ] Toda decisão respondida em `.../resposta` (auditoria).

## Robustez
- [ ] Reconexão com espera crescente, sem `while`/`delay` longos.
- [ ] Watchdog do loop e publicação do motivo do reinício.
- [ ] Last Will configurado e `offline` publicado antes de desconexões manuais.
- [ ] Equipamento seguro sem internet (teste f do roteiro).
