#!/usr/bin/env bash
# build_pdf.sh — genera PDF de los documentos markdown del proyecto con pandoc.
#
# Uso:  ./build_pdf.sh                      # los dos BOM
#       ./build_pdf.sh Experimento_Dinamica_Vuelo.md ...
#
# Salida: <nombre>.pdf junto al .md de origen.
#
# Por que quita el tachado ~~asi~~: pandoc lo traduce al \st{} de soul.sty, que no
# esta instalado, y el build muere con "File `soul.sty' not found". El significado
# no se pierde porque las tablas ya marcan DNP o eliminado en texto.
#
# Por que sustituye los emoji: los .md usan emoji para marcar prioridad y estado.
# La unica fuente del sistema que los cubre es Noto Color Emoji, que es bitmap a
# color y xelatex no puede incrustarla. En vez de perder la informacion, cada
# emoji se cambia por su equivalente en texto sobre una copia temporal
# (los .md originales no se tocan).

set -euo pipefail

cd "$(dirname "${BASH_SOURCE[0]}")"

command -v pandoc  >/dev/null || { echo "falta pandoc";  exit 2; }
command -v xelatex >/dev/null || { echo "falta xelatex (texlive)"; exit 2; }

DOCS=("$@")
if [ ${#DOCS[@]} -eq 0 ]; then
  DOCS=(BOM_Experimento_Incendios.md BOM_Experimento_Dinamica.md)
fi

TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

for md in "${DOCS[@]}"; do
  [ -f "$md" ] || { echo "no existe: $md"; exit 1; }
  base="${md%.md}"
  src="$TMP/$(basename "$md")"

  # el titulo sale del primer H1 del documento; se quita del cuerpo para que
  # no salga repetido bajo la portada que genera pandoc
  titulo="$(grep -m1 '^# ' "$md" | sed 's/^# //')"

  # emoji -> texto, y enlaces .md -> .pdf para que funcionen entre PDFs
  sed -E \
    -e '0,/^# /{/^# /d}' \
    -e 's/~~([^~]*)~~/\1/g' \
    -e 's/🔴/**ALTA**/g'   -e 's/🟠/**MEDIA**/g' \
    -e 's/🟡/BAJA/g'       -e 's/🟢/OPC/g' \
    -e 's/✅/Si/g'         -e 's/❌/NO/g' \
    -e 's/⚠️?/\*\*ATENCION\*\*/g' \
    -e 's/➖/(quitado)/g'  -e 's/➕/(nuevo)/g' -e 's/🔄/(cambio)/g' \
    -e 's/⛔/**DETENER**/g' -e 's/⬜/---/g'    -e 's/⏳/PEND/g' \
    -e 's/📄/(doc)/g'      -e 's/🔁/(repetir)/g' -e 's/🔧/(ajuste)/g' \
    -e 's/\.md\)/.pdf)/g' \
    -e 's/~([0-9])/\\~\1/g' \
    "$md" > "$src"

  pandoc "$src" -o "$base.pdf" \
    --pdf-engine=xelatex \
    --from=gfm \
    -M title="$titulo" \
    -M date="$(date +%Y-%m-%d)" \
    --toc --toc-depth=2 \
    --lua-filter=anchos_tabla.lua \
    -V lang=es \
    -V geometry:margin=2cm \
    -V fontsize=10pt \
    -V mainfont="Liberation Serif" \
    -V sansfont="Liberation Sans" \
    -V monofont="Liberation Mono" \
    -V colorlinks=true -V linkcolor=RoyalBlue -V urlcolor=RoyalBlue \
    -V papersize=letter

  printf '%-42s -> %s (%s paginas)\n' "$md" "$base.pdf" \
    "$(pdfinfo "$base.pdf" 2>/dev/null | awk '/^Pages/{print $2}')"
done
