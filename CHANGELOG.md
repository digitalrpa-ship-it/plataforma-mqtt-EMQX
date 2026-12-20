# Histórico de versões

## [1.1.0] - 2026-12-20
### Adicionado
- `docs/09-exemplo-boias-e-bomba.md`: exemplo do HidroFlow 1.4.0 com leitura do nível por 5 chaves boia (debounce de 3 s, detecção de boias incoerentes) e acionamento local da bomba (liga ≤ 40 %, desliga cheia, proteções de bloqueio, falha por rodar sem o nível subir, rearme e tempo mínimo desligada), com os tópicos `bomba` e `boias`.

## [1.0.0] - 2026-12-20
### Adicionado
- Guia completo (docs/01 a 08) baseado na migração do HydroFlow Gateway V2.4.0 para o EMQX Cloud Serverless.
- Exemplo `exemplos/esp32-emqx-basico` com TLS, Last Will, reconexão crescente e comandos validados.
- Certificado CA público do EMQX Cloud (DigiCert Global Root G2, válido até 15/01/2038).
- Modelo de pedido para orientar o Claude a adicionar a conexão em novos projetos.
- PDF da documentação e script de geração.
