#!/bin/bash
# =====================================================================
# E1: corrección y prioridades.
# Ejecuta las 3 políticas del modo cond y la política de escritores del
# modo atomic, 5 veces por cada una de las 5 configuraciones, CON traza.
# Resultado: resultados/e1.csv y una salida completa por ejecución en
# resultados/e1/.
# Uso (desde la carpeta del proyecto):  ./experimentos/e1.sh
# =====================================================================
cd "$(dirname "$0")/.." || exit 1
source experimentos/comun.sh
[ -x ./rw ] || make || exit 1

mkdir -p resultados/e1
CSV=resultados/e1.csv
echo "modo,politica,config,L,E,K,dur_lec,dur_esc,rep,correcto,version,doble,inconsistencias,violaciones,max_lectoras,politica_ok,evidencia,fallos_ocupado,fallos_esperando,fallos_cas,espera_lec_max_us,espera_esc_max_us,tiempo_pared_ms" > "$CSV"

VARIANTES=("cond lectores" "cond escritores" "cond fifo" "atomic escritores")
for c in "${!CONFIGS[@]}"; do
  cfg=${CONFIGS[$c]}
  for v in "${VARIANTES[@]}"; do
    for r in $(seq 1 "$REPETICIONES"); do
      n=$((c + 1))
      archivo="resultados/e1/${v// /_}_c${n}_r${r}.txt"
      ./rw $v $cfg > "$archivo"
      set -- $v; modo=$1; pol=$2
      set -- $cfg
      echo "$modo,$pol,$n,$1,$2,$3,$4,$5,$r,$(valor correcto "$archivo"),$(valor version_final "$archivo"),$(valor doble_version_final "$archivo"),$(valor inconsistencias "$archivo"),$(valor violaciones "$archivo"),$(valor max_lectoras_simult "$archivo"),$(valor politica_ok "$archivo"),$(valor evidencia "$archivo"),$(valor fallos_ocupado "$archivo"),$(valor fallos_esperando "$archivo"),$(valor fallos_cas "$archivo"),$(valor espera_lec_max_us "$archivo"),$(valor espera_esc_max_us "$archivo"),$(valor tiempo_pared_ms "$archivo")" >> "$CSV"
      echo "E1  $v  config $n  rep $r  -> correcto=$(valor correcto "$archivo") politica_ok=$(valor politica_ok "$archivo")"
    done
  done
done
echo "Listo: $CSV"
