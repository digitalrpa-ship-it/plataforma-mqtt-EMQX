#!/usr/bin/env bash
# Gera pdf/Guia-EMQX-Cloud-ESP32.pdf a partir do README e de docs/*.md
# Requer: pandoc e Google Chrome/Chromium (modo headless).
# Uso (na raiz do repositorio):  bash ferramentas/gerar_pdf.sh
set -euo pipefail
cd "$(dirname "$0")/.."
TMP="$(mktemp -d)"
DATA="$(date +%d/%m/%Y)"

cat > "$TMP/capa.html" <<HTML
<div class="capa">
<h1>Plataforma MQTT EMQX Cloud para ESP32</h1>
<p>Guia de referência e modelo para conectar dispositivos ao EMQX Cloud com MQTT sobre TLS</p>
<p>Versão 1.0.0 · ${DATA}</p>
<p>github.com/digitalrpa-ship-it/plataforma-mqtt-EMQX</p>
</div>
HTML

# README sem o titulo (a capa ja tem) + todos os docs em ordem
{ echo "# Introdução"; tail -n +2 README.md; for f in docs/0*.md; do echo; cat "$f"; echo; done; } \
  | sed -E 's#\]\((\.\./)?docs/([0-9a-z-]+)\.md\)#](\#\2)#g; s#\]\(([0-9]{2}-[a-z-]+)\.md\)#](\#\1)#g' \
  > "$TMP/completo.md"

pandoc "$TMP/completo.md" -f gfm -t html5 -s --toc --toc-depth=1 \
  --metadata title="Plataforma MQTT EMQX Cloud para ESP32" --metadata lang=pt-BR \
  -V pagetitle="Guia EMQX Cloud ESP32" \
  --css "$PWD/ferramentas/estilo-pdf.css" --embed-resources \
  -B "$TMP/capa.html" -o "$TMP/guia.html"

CHROME="$(command -v google-chrome || command -v chromium || command -v chromium-browser)"
mkdir -p pdf
"$CHROME" --headless=new --no-sandbox --disable-gpu --no-pdf-header-footer \
  --print-to-pdf="$PWD/pdf/Guia-EMQX-Cloud-ESP32.pdf" "file://$TMP/guia.html" 2>/dev/null
echo "Gerado: pdf/Guia-EMQX-Cloud-ESP32.pdf"
