#!/usr/bin/env python3
"""Resume resultados/e1.csv y resultados/e2.csv en tablas (promedio de las
repeticiones). Uso, desde la carpeta del proyecto:
    python3 experimentos/resumen.py            (imprime en pantalla)
    python3 experimentos/resumen.py > resultados/resumen.md
"""
import csv, os, sys
from collections import defaultdict

base = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "resultados")

def num(x):
    try:
        return float(x)
    except (TypeError, ValueError):
        return None

def prom(valores):
    v = [num(x) for x in valores if num(x) is not None]
    return sum(v) / len(v) if v else None

def f(x, dec=1):
    return "-" if x is None else f"{x:,.{dec}f}".replace(",", " ")

def leer(nombre):
    with open(os.path.join(base, nombre)) as fh:
        return list(csv.DictReader(fh))

CONF = {}

# ------------------------------- E1 -------------------------------
e1 = leer("e1.csv")
grupos = defaultdict(list)
for fila in e1:
    clave = (int(fila["config"]), f'{fila["modo"]} {fila["politica"]}')
    grupos[clave].append(fila)
    CONF[int(fila["config"])] = f'L={fila["L"]} E={fila["E"]} K={fila["K"]} lec={fila["dur_lec"]} esc={fila["dur_esc"]}'

print("## E1: correccion y prioridades (5 ejecuciones por fila)\n")
print("| Config | Variante | correcto | politica_ok | evidencia prom (min-max) | max lect. simult. | espera esc. max (ms) | fallos ocupado | fallos esperando | fallos CAS |")
print("|---|---|---|---|---|---|---|---|---|---|")
for (c, v), filas in sorted(grupos.items()):
    n = len(filas)
    ok = sum(1 for x in filas if x["correcto"] == "SI")
    if v.startswith("cond"):
        pol = f'{sum(1 for x in filas if x["politica_ok"] == "SI")}/{n}'
        ev = [num(x["evidencia"]) for x in filas]
        evs = f"{f(prom(ev))} ({f(min(ev),0)}-{f(max(ev),0)})"
        fo = fe = fc = "-"
    else:
        pol, evs = "n/a", "-"
        fo = f(prom(x["fallos_ocupado"] for x in filas), 0)
        fe = f(prom(x["fallos_esperando"] for x in filas), 0)
        fc = f(prom(x["fallos_cas"] for x in filas), 0)
    ml = f(prom(x["max_lectoras"] for x in filas))
    em = f(prom(x["espera_esc_max_us"] for x in filas) / 1000, 2)
    print(f"| {c} | {v} | {ok}/{n} | {pol} | {evs} | {ml} | {em} | {fo} | {fe} | {fc} |")
print()
for c in sorted(CONF):
    print(f"- Config {c}: {CONF[c]}")
print()

# ------------------------------- E2 -------------------------------
e2 = leer("e2.csv")
grupos = defaultdict(list)
for fila in e2:
    grupos[(int(fila["config"]), fila["modo"])].append(fila)

print("## E2: costo de sincronizacion, politica de escritores, sin traza (promedio de 5)\n")
print("| Config | Modo | pared (ms) | CPU (ms) | CPU/pared | esp. lect. prom (us) | esp. lect. max (us) | esp. esc. prom (us) | esp. esc. max (us) | max lect. | fallos total | ocupado | esperando | CAS |")
print("|---|---|---|---|---|---|---|---|---|---|---|---|---|---|")
for (c, m), filas in sorted(grupos.items(), key=lambda t: (t[0][0], t[0][1] != "cond")):
    pared = prom(x["tiempo_pared_ms"] for x in filas)
    cpu = prom(x["tiempo_cpu_ms"] for x in filas)
    fila = filas[0]
    print(f"| {c} (L={fila['L']} E={fila['E']} K={fila['K']} {fila['dur_lec']}/{fila['dur_esc']}) | {m} | {f(pared,1)} | {f(cpu,1)} | {f(cpu/pared,2)} | "
          f"{f(prom(x['espera_lec_prom_us'] for x in filas))} | {f(prom(x['espera_lec_max_us'] for x in filas),0)} | "
          f"{f(prom(x['espera_esc_prom_us'] for x in filas))} | {f(prom(x['espera_esc_max_us'] for x in filas),0)} | "
          f"{f(prom(x['max_lectoras'] for x in filas))} | "
          f"{f(prom(x['fallos_total'] for x in filas),0)} | {f(prom(x['fallos_ocupado'] for x in filas),0)} | "
          f"{f(prom(x['fallos_esperando'] for x in filas),0)} | {f(prom(x['fallos_cas'] for x in filas),0)} |")
