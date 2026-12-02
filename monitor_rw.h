// monitor_rw.h -- Parte I: monitor de lectores y escritores (mutex + variables de condición).
// Políticas: Lectores (R3), Escritores (R4) y Fifo (R5). Registra la traza de admisión (R6).
#pragma once

#include <mutex>
#include <condition_variable>
#include <vector>
#include "control_rw.h"
#include "comun.h"

class MonitorRW : public ControlRW {
public:
    // registrar_traza = false corresponde al parámetro "notraza".
    explicit MonitorRW(Politica p, bool registrar_traza = true);

    void entrar_lectura() override;
    void salir_lectura() override;
    void entrar_escritura() override;
    void salir_escritura() override;

    std::vector<AnotacionTraza> obtener_traza();

private:
    Politica politica;
    bool con_traza;

    std::mutex m;
    std::condition_variable cv_lectoras;     // políticas Lectores y Escritores
    std::condition_variable cv_escritoras;   // políticas Lectores y Escritores
    std::condition_variable cv_fifo;         // política Fifo

    // Estado de admisión: solo se accede con "m" tomado.
    int  lectoras_activas = 0;
    bool escritora_activa = false;
    int  lectoras_esperando = 0;
    int  escritoras_esperando = 0;

    long siguiente_turno = 0;    // Fifo: próximo turno a entregar
    long turno_a_admitir = 0;    // Fifo: turno que puede entrar

    std::vector<AnotacionTraza> traza;

    // Requiere el mutex tomado.
    void anotar(Tipo tipo, Accion accion, long turno);
};
