#!/bin/bash
# Funciones comunes de los scripts de experimentos.

# Las 5 configuraciones del enunciado:  L E K dur_lec_us dur_esc_us
CONFIGS=(
  "1 1 20 500 500"
  "6 2 100 200 500"
  "2 6 100 500 200"
  "8 8 100 0 0"
  "8 1 200 1000 100"
)

REPETICIONES=${REPETICIONES:-5}

# valor <clave> <archivo>: extrae el primer dato de la línea "clave = valor ..."
valor() {
  awk -F'=' -v k="$1" '{ c=$1; gsub(/ /,"",c); if (c==k) { split($2, p, " "); print p[1]; exit } }' "$2"
}
