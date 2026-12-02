#!/bin/bash
# Genera trazas completas y extrae un fragmento por política para el anexo.
# Uso (desde la carpeta del proyecto):  ./experimentos/trazas.sh
cd "$(dirname "$0")/.." || exit 1
[ -x ./rw ] || make || exit 1
mkdir -p resultados/trazas
RW_TRAZA_ARCHIVO=resultados/trazas/lectores_c5.txt   ./rw cond lectores   8 1 200 1000 100 > /dev/null
RW_TRAZA_ARCHIVO=resultados/trazas/escritores_c2.txt ./rw cond escritores 6 2 100 200 500  > /dev/null
RW_TRAZA_ARCHIVO=resultados/trazas/fifo_c2.txt       ./rw cond fifo       6 2 100 200 500  > /dev/null
for p in "lectores c5" "escritores c2" "fifo c2"; do
  set -- $p
  echo "===== Politica $1 (configuracion ${2#c}) ====="
  python3 experimentos/fragmentos.py "resultados/trazas/$1_$2.txt" "$1"
  echo
done | tee resultados/fragmentos_traza.txt
