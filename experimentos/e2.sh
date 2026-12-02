#!/bin/bash
# =====================================================================
# E2: costo de sincronización.
# Compara la política de escritores en modo cond y modo atomic, SIN traza
# (notraza), 5 veces por configuración. La configuración sin pausas
# (8 8 0 0) se ejecuta con K = 10000.
# Resultado: resultados/e2.csv y resultados/e2/.
# Uso (desde la carpeta del proyecto):  ./experimentos/e2.sh
# =====================================================================
cd "$(dirname "$0")/.." || exit 1
source experimentos/comun.sh
[ -x ./rw ] || make || exit 1

CONFIGS[3]="8 8 10000 0 0"     # sin pausas: K = 10000 (ver enunciado)

mkdir -p resultados/e2
CSV=resultados/e2.csv
echo "modo,config,L,E,K,dur_lec,dur_esc,rep,correcto,tiempo_pared_ms,tiempo_creacion_ms,tiempo_cpu_ms,espera_lec_prom_us,espera_lec_max_us,espera_esc_prom_us,espera_esc_max_us,max_lectoras,fallos_ocupado,fallos_esperando,fallos_cas,fallos_total" > "$CSV"

for c in "${!CONFIGS[@]}"; do
  cfg=${CONFIGS[$c]}
  for modo in cond atomic; do
    for r in $(seq 1 "$REPETICIONES"); do
      n=$((c + 1))
      archivo="resultados/e2/${modo}_c${n}_r${r}.txt"
      ./rw $modo escritores $cfg notraza > "$archivo"
      set -- $cfg
      echo "$modo,$n,$1,$2,$3,$4,$5,$r,$(valor correcto "$archivo"),$(valor tiempo_pared_ms "$archivo"),$(valor tiempo_creacion_ms "$archivo"),$(valor tiempo_cpu_ms "$archivo"),$(valor espera_lec_prom_us "$archivo"),$(valor espera_lec_max_us "$archivo"),$(valor espera_esc_prom_us "$archivo"),$(valor espera_esc_max_us "$archivo"),$(valor max_lectoras_simult "$archivo"),$(valor fallos_ocupado "$archivo"),$(valor fallos_esperando "$archivo"),$(valor fallos_cas "$archivo"),$(valor fallos_total "$archivo")" >> "$CSV"
      echo "E2  $modo  config $n  rep $r  -> pared=$(valor tiempo_pared_ms "$archivo") ms  cpu=$(valor tiempo_cpu_ms "$archivo") ms"
    done
  done
done
echo "Listo: $CSV"
