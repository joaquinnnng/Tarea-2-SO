// control_atomico_rw.cpp -- Parte II: implementación de ControlAtomicoRW.
//
// Toda admisión es un CAS exitoso sobre "estado": el CAS solo escribe si la
// palabra no cambió desde que se evaluaron las condiciones. Una hebra que no
// puede entrar reintenta (espera activa) cediendo el procesador con yield().
// Orden de memoria por defecto (seq_cst).
#include "control_atomico_rw.h"
#include <thread>

static thread_local FallosAdmision fallos_locales;

FallosAdmision ControlAtomicoRW::fallos_de_esta_hebra() {
    return fallos_locales;
}

// ------------------------------ Lectura ------------------------------

void ControlAtomicoRW::entrar_lectura() {
    while (true) {
        std::uint64_t actual = estado.load();

        // Si se cumplen varias causas, se cuenta como recurso ocupado.
        if (hay_escritora(actual)) {
            fallos_locales.recurso_ocupado++;
            std::this_thread::yield();
            continue;
        }
        if (esperando(actual) > 0) {
            fallos_locales.escritoras_esperando++;
            std::this_thread::yield();
            continue;
        }

        std::uint64_t nuevo = actual + UNA_LECTORA;
        if (estado.compare_exchange_weak(actual, nuevo)) {
            return;
        }
        fallos_locales.cas_fallido++;
    }
}

void ControlAtomicoRW::salir_lectura() {
    estado.fetch_sub(UNA_LECTORA);
}

// ------------------------------ Escritura ----------------------------

void ControlAtomicoRW::entrar_escritura() {
    // Se registra como esperando antes de reintentar: desde aquí no entran lectoras nuevas.
    estado.fetch_add(UNA_ESPERANDO);

    while (true) {
        std::uint64_t actual = estado.load();

        if (hay_escritora(actual) || lectoras(actual) > 0) {
            fallos_locales.recurso_ocupado++;
            std::this_thread::yield();
            continue;
        }

        // El mismo CAS la descuenta de las esperando y la marca activa.
        std::uint64_t nuevo = actual - UNA_ESPERANDO + ESCRITORA_ACTIVA;
        if (estado.compare_exchange_weak(actual, nuevo)) {
            return;
        }
        fallos_locales.cas_fallido++;
    }
}

void ControlAtomicoRW::salir_escritura() {
    estado.fetch_sub(ESCRITORA_ACTIVA);
}
