// monitor_rw.cpp -- Parte I: implementación de MonitorRW.
//
// Cada método público toma el mutex al comenzar y lo libera al retornar.
// Las esperas usan wait(lock, predicado), equivalente a while (!p) wait(lock) (R7).
// Todo cambio que puede habilitar a otra hebra genera un aviso, por lo que
// no se pierden notificaciones.
#include "monitor_rw.h"

// Turno de la operación en curso de cada hebra (solo para anotar "Sale").
static thread_local long turno_en_curso = -1;

MonitorRW::MonitorRW(Politica p, bool registrar_traza)
    : politica(p), con_traza(registrar_traza) {}

void MonitorRW::anotar(Tipo tipo, Accion accion, long turno) {
    if (con_traza) {
        traza.push_back({id_hebra, tipo, accion, turno});
    }
}

std::vector<AnotacionTraza> MonitorRW::obtener_traza() {
    std::unique_lock<std::mutex> lock(m);
    return traza;
}

// ------------------------------ Lectura ------------------------------

void MonitorRW::entrar_lectura() {
    std::unique_lock<std::mutex> lock(m);

    long mi_turno = -1;
    if (politica == Politica::Fifo) {
        mi_turno = siguiente_turno;
        siguiente_turno++;
    }

    anotar(Tipo::Lectora, Accion::Pide, mi_turno);
    lectoras_esperando++;

    if (politica == Politica::Lectores) {
        cv_lectoras.wait(lock, [this] { return !escritora_activa; });
    }
    else if (politica == Politica::Escritores) {
        cv_lectoras.wait(lock, [this] {
            return !escritora_activa && escritoras_esperando == 0;
        });
    }
    else if (politica == Politica::Fifo) {
        cv_fifo.wait(lock, [this, mi_turno] {
            return turno_a_admitir == mi_turno && !escritora_activa;
        });
    }

    lectoras_esperando--;
    lectoras_activas++;

    if (politica == Politica::Fifo) {
        // El turno avanza al entrar: una lectora con el turno siguiente puede ingresar junto a esta.
        turno_a_admitir++;
        cv_fifo.notify_all();
    }

    turno_en_curso = mi_turno;
    anotar(Tipo::Lectora, Accion::Entra, mi_turno);
}

void MonitorRW::salir_lectura() {
    std::unique_lock<std::mutex> lock(m);

    lectoras_activas--;
    anotar(Tipo::Lectora, Accion::Sale, turno_en_curso);

    if (lectoras_activas == 0) {
        if (politica == Politica::Fifo) {
            // notify_one podría despertar a un turno posterior y dejar dormido al actual.
            cv_fifo.notify_all();
        } else {
            cv_escritoras.notify_one();
        }
    }
}

// ------------------------------ Escritura ----------------------------

void MonitorRW::entrar_escritura() {
    std::unique_lock<std::mutex> lock(m);

    long mi_turno = -1;
    if (politica == Politica::Fifo) {
        mi_turno = siguiente_turno;
        siguiente_turno++;
    }

    anotar(Tipo::Escritora, Accion::Pide, mi_turno);
    escritoras_esperando++;

    if (politica == Politica::Lectores) {
        cv_escritoras.wait(lock, [this] {
            return !escritora_activa
                && lectoras_activas == 0
                && lectoras_esperando == 0;
        });
    }
    else if (politica == Politica::Escritores) {
        cv_escritoras.wait(lock, [this] {
            return !escritora_activa && lectoras_activas == 0;
        });
    }
    else if (politica == Politica::Fifo) {
        cv_fifo.wait(lock, [this, mi_turno] {
            return turno_a_admitir == mi_turno
                && !escritora_activa
                && lectoras_activas == 0;
        });
    }

    escritoras_esperando--;
    escritora_activa = true;

    if (politica == Politica::Fifo) {
        turno_a_admitir++;   // nadie más puede entrar hasta que esta escritora salga
    }

    turno_en_curso = mi_turno;
    anotar(Tipo::Escritora, Accion::Entra, mi_turno);
}

void MonitorRW::salir_escritura() {
    std::unique_lock<std::mutex> lock(m);

    escritora_activa = false;
    anotar(Tipo::Escritora, Accion::Sale, turno_en_curso);

    if (politica == Politica::Lectores) {
        if (lectoras_esperando > 0) {
            cv_lectoras.notify_all();
        } else {
            cv_escritoras.notify_one();
        }
    }
    else if (politica == Politica::Escritores) {
        if (escritoras_esperando > 0) {
            cv_escritoras.notify_one();
        } else {
            cv_lectoras.notify_all();
        }
    }
    else if (politica == Politica::Fifo) {
        cv_fifo.notify_all();
    }
}
