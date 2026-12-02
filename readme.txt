Tarea 2 - Sistemas Operativos 2026: Lectores y escritores
=========================================================

Requisitos
----------
Linux (o WSL en Windows), g++ con soporte de C++17, make y bash.
Python 3 solo para resumir los experimentos (opcional).
En Ubuntu:  sudo apt install build-essential python3


Compilar
--------
    make            genera el ejecutable rw
    make tsan       genera rw_tsan, con ThreadSanitizer (busca carreras de datos)
    make pruebas    compila y ejecuta las pruebas del verificador de traza
    make clean      borra los ejecutables


Ejecutar
--------
    ./rw <modo> <politica> <L> <E> <K> <dur_lec_us> <dur_esc_us> [notraza]

    modo        cond    MonitorRW: mutex + variables de condicion (Parte I)
                atomic  ControlAtomicoRW: atomicos + CAS (Parte II)
    politica    lectores | escritores | fifo
                (el modo atomic solo implementa escritores)
    L, E        lectoras y escritoras: L >= 1, E >= 1, L + E <= 1000
    K           operaciones por hebra: K >= 1
    dur_lec_us  duracion de cada lectura en microsegundos (>= 0)
    dur_esc_us  duracion de cada escritura en microsegundos (>= 0)
    notraza     opcional: desactiva la traza (para medir tiempos, E2)

Ejemplos:
    ./rw cond escritores 6 2 100 200 500
    ./rw atomic escritores 6 2 100 200 500
    ./rw cond escritores 6 2 100 200 500 notraza

Para guardar la traza completa en un archivo (solo modo cond con traza):
    RW_TRAZA_ARCHIVO=traza.txt ./rw cond fifo 6 2 100 200 500

Codigo de salida: 0 = correcto; 1 = parametros invalidos o error al crear
hebras; 2 = fallo una invariante o la verificacion de la traza.


ThreadSanitizer en kernels recientes
------------------------------------
En kernels recientes (por ejemplo Ubuntu 24.04) rw_tsan puede caer de
inmediato con:
    FATAL: ThreadSanitizer: unexpected memory mapping ...
No es un error del programa: ThreadSanitizer no es compatible con la
aleatorizacion de memoria (ASLR) de esos kernels. Ejecutarlo asi:
    setarch $(uname -m) -R ./rw_tsan cond fifo 6 2 50 0 0
Alternativa, hasta reiniciar:  sudo sysctl vm.mmap_rnd_bits=28


Que imprime
-----------
Un resumen con una linea "clave = valor" por dato:
  - modo, politica, parametros y numero de operaciones
  - version_final y doble_version_final (esperados E*K y 2*E*K)
  - inconsistencias (lectoras que vieron doble_version != 2*version)
  - violaciones (una escritora coincidio con otra hebra; debe ser 0)
  - max_lectoras_simult
  - tiempo_pared_ms, tiempo_creacion_ms, tiempo_cpu_ms
  - espera de admision promedio y maxima de lectoras y de escritoras
  - modo atomic: intentos fallidos por causa (ocupado, esperando, CAS)
  - correcto = SI/NO  (invariantes de R2)
  - modo cond con traza: politica_ok = SI/NO y el indicador de evidencia


Reproducir los experimentos
---------------------------
Desde la carpeta del proyecto:

    ./experimentos/e1.sh                  E1: 5 configuraciones x 4 variantes x 5 repeticiones
    ./experimentos/e2.sh                  E2: politica escritores, cond vs atomic, notraza
    ./experimentos/trazas.sh              fragmentos de traza para el anexo
    python3 experimentos/resumen.py       tablas con los promedios

Los resultados quedan en la carpeta resultados/:
    e1.csv, e2.csv           una fila por ejecucion
    e1/, e2/                 la salida completa de cada ejecucion
    resumen.md               tablas de promedios
    trazas/, fragmentos_traza.txt

El numero de repeticiones se puede cambiar:  REPETICIONES=10 ./experimentos/e2.sh
Los tiempos dependen del equipo (numero de nucleos, carga, etc.).


Archivos
--------
    control_rw.h            clase abstracta ControlRW (interfaz comun)
    comun.h                 Politica, Tipo, Accion, AnotacionTraza, Registro, id_hebra
    monitor_rw.h/.cpp       Parte I: monitor con las tres politicas y la traza
    control_atomico_rw.h/.cpp  Parte II: prioridad de escritores con atomicos y CAS
    verificador.h/.cpp      verificador de la traza de admision
    rw.cpp                  programa principal: parametros, hebras, registro, mediciones
    prueba_verificador.cpp  pruebas del verificador (make pruebas)
    experimentos/           scripts de E1, E2, trazas y resumen
    Makefile
