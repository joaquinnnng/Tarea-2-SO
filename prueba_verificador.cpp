// prueba_verificador.cpp -- Pruebas del verificador (make pruebas).
// Trazas escritas a mano: las correctas deben aceptarse y las que violan
// alguna regla, rechazarse.
#include <iostream>
#include <vector>
#include <string>
#include "verificador.h"

thread_local int id_hebra = -1;

// Abreviaturas para escribir trazas a mano.
static AnotacionTraza LP(int h, long t = -1) { return {h, Tipo::Lectora,   Accion::Pide,  t}; }
static AnotacionTraza LE(int h, long t = -1) { return {h, Tipo::Lectora,   Accion::Entra, t}; }
static AnotacionTraza LS(int h, long t = -1) { return {h, Tipo::Lectora,   Accion::Sale,  t}; }
static AnotacionTraza EP(int h, long t = -1) { return {h, Tipo::Escritora, Accion::Pide,  t}; }
static AnotacionTraza EE(int h, long t = -1) { return {h, Tipo::Escritora, Accion::Entra, t}; }
static AnotacionTraza ES(int h, long t = -1) { return {h, Tipo::Escritora, Accion::Sale,  t}; }

static int fallas = 0;

static void caso(const std::string& nombre, const std::vector<AnotacionTraza>& t,
                 Politica p, bool se_espera_ok, long evidencia_esperada = -1) {
    ResultadoVerificacion r = verificar_traza(t, p);
    bool bien = (r.ok == se_espera_ok) &&
                (evidencia_esperada < 0 || r.evidencia == evidencia_esperada);
    std::cout << (bien ? "[OK]    " : "[FALLA] ") << nombre << "  -> "
              << (r.ok ? "acepta" : "rechaza en " + std::to_string(r.indice_violacion) + ": " + r.regla)
              << "  (evidencia " << r.evidencia << ")\n";
    if (!bien) fallas++;
}

int main() {
    // ---------------- Regla común ----------------
    caso("todas: lectora entra con escritora activa",
         {EP(1), EE(1), LP(0), LE(0), LS(0), ES(1)}, Politica::Escritores, false);
    caso("todas: escritora entra con lectora activa",
         {LP(0, 0), LE(0, 0), EP(1, 1), EE(1, 1), ES(1, 1), LS(0, 0)}, Politica::Fifo, false);
    caso("todas: dos escritoras a la vez",
         {EP(1), EE(1), EP(2), EE(2), ES(1), ES(2)}, Politica::Escritores, false);

    // ---------------- Lectores ----------------
    caso("lectores: correcta, lectora se adelanta a escritora pendiente",
         {LP(0), LE(0), EP(2), LP(1), LE(1), LS(0), LS(1), EE(2), ES(2)},
         Politica::Lectores, true, 1);
    caso("lectores: escritora entra con lectora pendiente",
         {EP(2), EE(2), LP(0), ES(2), EP(3), EE(3), ES(3), LE(0), LS(0)},
         Politica::Lectores, false);
    caso("lectores: lectora pide sin escritora activa y no entra de inmediato",
         {LP(0), EP(2), LE(0), LS(0), EE(2), ES(2)}, Politica::Lectores, false);

    // ---------------- Escritores ----------------
    caso("escritores: correcta, lectora espera a escritora pendiente",
         {LP(0), LE(0), EP(2), LP(1), LS(0), EE(2), ES(2), LE(1), LS(1)},
         Politica::Escritores, true, 1);
    caso("escritores: lectora entra con escritora pendiente",
         {LP(0), LE(0), EP(2), LP(1), LE(1), LS(0), LS(1), EE(2), ES(2)},
         Politica::Escritores, false);

    // ---------------- FIFO ----------------
    caso("fifo: correcta, lectoras consecutivas juntas",
         {LP(0, 0), LE(0, 0), LP(1, 1), LE(1, 1), EP(2, 2), LS(0, 0), LS(1, 1),
          EE(2, 2), ES(2, 2)},
         Politica::Fifo, true, 1);
    caso("fifo: lectora se adelanta a escritora con turno anterior",
         {LP(0, 0), LE(0, 0), EP(2, 1), LP(1, 2), LE(1, 2), LS(0, 0), LS(1, 2),
          EE(2, 1), ES(2, 1)},
         Politica::Fifo, false);

    // ---------------- Coherencia ----------------
    caso("coherencia: Entra sin Pide", {LE(0), LS(0)}, Politica::Lectores, false);
    caso("coherencia: traza incompleta", {LP(0), LE(0)}, Politica::Lectores, false);

    std::cout << "\n" << (fallas == 0 ? "Todas las pruebas pasaron" : "HAY PRUEBAS FALLIDAS")
              << " (" << fallas << " fallas)\n";
    return fallas == 0 ? 0 : 1;
}
