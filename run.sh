#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
q="${1:-4}"
if [[ $# -gt 1 || ! "$q" =~ ^[1-9][0-9]*$ ]]; then
  echo 'Uso: ./run.sh [numero_de_procesos_positivo]' >&2
  exit 1
fi
export PYTHON="${PYTHON:-python3}"
for herramienta in mpic++ mpirun "$PYTHON"; do
  command -v "$herramienta" >/dev/null || { echo "Falta instalar: $herramienta" >&2; exit 1; }
done
"$PYTHON" -c 'import reportlab' 2>/dev/null || {
  echo "Instala ReportLab en tu entorno Python: python3 -m pip install -r requirements.txt" >&2
  exit 1
}
mpic++ -std=c++17 -O2 -Wall -Wextra -pedantic src/main.cpp -o bolsa_palabras
# main.cpp registra los TXT de data/ desde el rango 0 al comenzar.
mpirun -np "$q" ./bolsa_palabras
"$PYTHON" scripts/generar_reporte.py
