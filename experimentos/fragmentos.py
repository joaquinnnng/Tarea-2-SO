#!/usr/bin/env python3
"""Busca en una traza guardada con RW_TRAZA_ARCHIVO un fragmento breve donde
se observe la regla de prioridad de la política, y lo imprime.
Uso:  python3 experimentos/fragmentos.py <archivo_traza> <lectores|escritores|fifo>
"""
import sys

def leer(archivo):
    t = []
    for linea in open(archivo):
        p = linea.split()
        # formato:  idx  hebra h  Tipo  Accion  [turno k]
        turno = int(p[6]) if len(p) > 6 else -1
        t.append((int(p[0]), int(p[2]), p[3], p[4], turno))
    return t

def mostrar(t, ini, fin, marcas):
    for i in range(max(0, ini), min(len(t), fin + 1)):
        idx, h, tipo, acc, turno = t[i]
        s = f"{idx:6d}  hebra {h:2d}  {tipo:9s}  {acc:5s}" + (f"  turno {turno}" if turno >= 0 else "")
        print(s + (f"   <- {marcas[i]}" if i in marcas else ""))

def lectores(t):
    # Escritora que pide; lectoras que entran antes que ella. Si la espera
    # es larga (inanición), se muestra el comienzo, un resumen y el final.
    for i, (_, h, tipo, acc, _) in enumerate(t):
        if tipo == "Escritora" and acc == "Pide":
            j = next(k for k in range(i + 1, len(t)) if t[k][1] == h and t[k][3] == "Entra")
            adelantos = [k for k in range(i + 1, j) if t[k][2] == "Lectora" and t[k][3] == "Entra"]
            if len(adelantos) < 2:
                continue
            marcas = {i: "la escritora pide (queda pendiente)", j: "recien aqui entra la escritora"}
            for k in adelantos: marcas[k] = "lectora entra con la escritora pendiente"
            if j - i <= 30:
                mostrar(t, i - 1, j, marcas)
            else:
                mostrar(t, i - 1, i + 8, marcas)
                print(f"   ... ({j - i - 12} anotaciones omitidas; mientras la escritora espera "
                      f"entran {len(adelantos)} lecturas en total) ...")
                mostrar(t, j - 3, j + 1, marcas)
            return
    print("no se encontro un fragmento adecuado")

def escritores(t):
    # Lectora que pide con una escritora pendiente y entra después de ella.
    pend = set()
    for i, (_, h, tipo, acc, _) in enumerate(t):
        if tipo == "Escritora" and acc == "Pide": pend.add(h)
        if tipo == "Escritora" and acc == "Entra": pend.discard(h)
        if tipo == "Lectora" and acc == "Pide" and pend:
            w = next(iter(pend))
            iw = next(k for k in range(i + 1, len(t)) if t[k][1] == w and t[k][3] == "Entra")
            il = next(k for k in range(i + 1, len(t)) if t[k][1] == h and t[k][3] == "Entra")
            ip = max(k for k in range(0, i) if t[k][1] == w and t[k][3] == "Pide")
            if il > iw and il - ip <= 30:
                marcas = {ip: "escritora pide", i: "lectora pide con escritora pendiente: espera",
                          iw: "entra la escritora", il: "recien ahora entra la lectora"}
                mostrar(t, ip - 1, il, marcas); return
    print("no se encontro un fragmento adecuado")

def fifo(t):
    # Lectoras de turnos consecutivos dentro a la vez, seguidas de una
    # escritora que espera a que salgan, y una lectora posterior que la espera.
    for i in range(len(t) - 1):
        a, b = t[i], t[i + 1]
        if a[2] == b[2] == "Lectora" and a[3] == "Entra":
            pass
    entra = [i for i, x in enumerate(t) if x[3] == "Entra"]
    for n in range(len(entra) - 2):
        i1, i2, i3 = entra[n], entra[n + 1], entra[n + 2]
        if t[i1][2] == "Lectora" and t[i2][2] == "Lectora" and t[i3][2] == "Escritora":
            h1 = t[i1][1]
            s1 = next(k for k in range(i1 + 1, len(t)) if t[k][1] == h1 and t[k][3] == "Sale")
            if s1 > i2 and i3 - i1 <= 25:
                w = t[i3][1]
                ip = max(k for k in range(0, i3) if t[k][1] == w and t[k][3] == "Pide")
                marcas = {i1: f"turno {t[i1][4]}: lectora entra", i2: f"turno {t[i2][4]}: entra junto a la anterior",
                          ip: f"escritora pide (turno {t[ip][4]}): espera a las lectoras", i3: f"turno {t[i3][4]}: entra la escritora"}
                mostrar(t, min(i1, ip) - 1, i3 + 2, marcas); return
    print("no se encontro un fragmento adecuado")

t = leer(sys.argv[1])
{"lectores": lectores, "escritores": escritores, "fifo": fifo}[sys.argv[2]](t)
