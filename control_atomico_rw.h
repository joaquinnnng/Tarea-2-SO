// control_atomico_rw.h -- Parte II: prioridad de escritores con atómicos y CAS (R8-R10).
//
// Palabra de estado (64 bits):
//   bits 0-19   lectoras activas
//   bit  20     escritora activa (EA)
//   bits 21-40  escritoras esperando
// Con L + E <= 1000 ningún campo de 20 bits (máx. 1 048 575) se desborda.
#pragma once

#include <atomic>
#include <cstdint>
#include "control_rw.h"

// Intentos de admisión fallidos de una hebra, por causa (R10).
struct FallosAdmision {
    long recurso_ocupado = 0;
    long escritoras_esperando = 0;
    long cas_fallido = 0;

    long total() const { return recurso_ocupado + escritoras_esperando + cas_fallido; }

    void sumar(const FallosAdmision& otro) {
        recurso_ocupado += otro.recurso_ocupado;
        escritoras_esperando += otro.escritoras_esperando;
        cas_fallido += otro.cas_fallido;
    }
};

class ControlAtomicoRW : public ControlRW {
public:
    static_assert(std::atomic<std::uint64_t>::is_always_lock_free,
                  "std::atomic<uint64_t> debe ser lock-free");

    void entrar_lectura() override;
    void salir_lectura() override;
    void entrar_escritura() override;
    void salir_escritura() override;

    // Contadores (thread_local) de la hebra que llama.
    static FallosAdmision fallos_de_esta_hebra();

private:
    static constexpr int BITS_CAMPO = 20;
    static constexpr std::uint64_t MASCARA_CAMPO = (std::uint64_t{1} << BITS_CAMPO) - 1;

    static constexpr int POS_LECTORAS  = 0;
    static constexpr int POS_ESCRITORA = 20;
    static constexpr int POS_ESPERANDO = 21;

    static constexpr std::uint64_t UNA_LECTORA      = std::uint64_t{1} << POS_LECTORAS;
    static constexpr std::uint64_t ESCRITORA_ACTIVA = std::uint64_t{1} << POS_ESCRITORA;
    static constexpr std::uint64_t UNA_ESPERANDO    = std::uint64_t{1} << POS_ESPERANDO;

    static std::uint64_t lectoras(std::uint64_t w)  { return (w >> POS_LECTORAS) & MASCARA_CAMPO; }
    static bool hay_escritora(std::uint64_t w)      { return (w & ESCRITORA_ACTIVA) != 0; }
    static std::uint64_t esperando(std::uint64_t w) { return (w >> POS_ESPERANDO) & MASCARA_CAMPO; }

    std::atomic<std::uint64_t> estado{0};
};
