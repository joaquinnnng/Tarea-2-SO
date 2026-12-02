// verificador.cpp -- Verificación de la traza de admisión (R6).
//
// Reglas en cada "Entra":
//   Todas       escritora sin nadie activo; lectora sin escritora activa
//   Lectores    escritora sin lectoras pendientes; una lectora que pide sin
//               escritora activa entra en la anotación siguiente
//   Escritores  lectora sin escritoras pendientes
//   Fifo        el k-ésimo Entra tiene turno k
// Evidencia:
//   Lectores    lectoras que entran con escritoras pendientes
//   Escritores  lectoras que piden con escritoras pendientes
//   Fifo        lectoras que entran con otra lectora activa
// Además: cada hebra alterna Pide -> Entra -> Sale y nada queda pendiente.
#include "verificador.h"
#include <unordered_map>
#include <iomanip>

const char* texto_tipo(Tipo t) {
    return t == Tipo::Lectora ? "Lectora" : "Escritora";
}

const char* texto_accion(Accion a) {
    switch (a) {
    case Accion::Pide:  return "Pide";
    case Accion::Entra: return "Entra";
    case Accion::Sale:  return "Sale";
    }
    return "?";
}

const char* texto_politica(Politica p) {
    switch (p) {
    case Politica::Lectores:   return "lectores";
    case Politica::Escritores: return "escritores";
    case Politica::Fifo:       return "fifo";
    }
    return "?";
}

// Registra la primera violación encontrada.
static void fallar(ResultadoVerificacion& r, size_t i, const std::string& regla) {
    r.ok = false;
    r.indice_violacion = static_cast<long>(i);
    r.regla = regla;
}

ResultadoVerificacion verificar_traza(const std::vector<AnotacionTraza>& traza,
                                      Politica politica) {
    ResultadoVerificacion r;
    switch (politica) {
    case Politica::Lectores:
        r.que_mide = "lectoras que entraron con escritoras pendientes"; break;
    case Politica::Escritores:
        r.que_mide = "lectoras que pidieron con escritoras pendientes"; break;
    case Politica::Fifo:
        r.que_mide = "lectoras que entraron con otra lectora activa"; break;
    }

    long lectoras_activas = 0, escritoras_activas = 0;
    long lectoras_pendientes = 0, escritoras_pendientes = 0;

    // Último paso de cada hebra, para comprobar Pide -> Entra -> Sale.
    std::unordered_map<int, Accion> ultimo;

    for (size_t i = 0; i < traza.size(); i++) {
        const AnotacionTraza& a = traza[i];
        bool lectora = (a.tipo == Tipo::Lectora);

        // ---- Coherencia de la secuencia de cada hebra ----
        auto it = ultimo.find(a.hebra);
        Accion previa = (it == ultimo.end()) ? Accion::Sale : it->second;
        if (a.accion == Accion::Pide && previa != Accion::Sale) {
            fallar(r, i, "traza incoherente: Pide sin haber salido antes");
            return r;
        }
        if (a.accion == Accion::Entra && previa != Accion::Pide) {
            fallar(r, i, "traza incoherente: Entra sin Pide previo");
            return r;
        }
        if (a.accion == Accion::Sale && previa != Accion::Entra) {
            fallar(r, i, "traza incoherente: Sale sin Entra previo");
            return r;
        }
        ultimo[a.hebra] = a.accion;

        // ---- Pide ----
        if (a.accion == Accion::Pide) {
            if (lectora) {
                if (politica == Politica::Escritores && escritoras_pendientes > 0) {
                    r.evidencia++;
                }
                if (politica == Politica::Lectores && escritoras_activas == 0) {
                    bool siguiente_es_su_entra =
                        i + 1 < traza.size() &&
                        traza[i + 1].hebra == a.hebra &&
                        traza[i + 1].tipo == Tipo::Lectora &&
                        traza[i + 1].accion == Accion::Entra;
                    if (!siguiente_es_su_entra) {
                        fallar(r, i, "lectores: una lectora pidio sin escritora activa "
                                     "y la anotacion siguiente no es su Entra");
                        return r;
                    }
                }
                lectoras_pendientes++;
            } else {
                escritoras_pendientes++;
            }
        }
        // ---- Entra ----
        else if (a.accion == Accion::Entra) {
            if (lectora) {
                if (escritoras_activas > 0) {
                    fallar(r, i, "todas: una lectora entro con una escritora activa");
                    return r;
                }
                if (politica == Politica::Escritores && escritoras_pendientes > 0) {
                    fallar(r, i, "escritores: una lectora entro con escritoras pendientes");
                    return r;
                }
                if (politica == Politica::Lectores && escritoras_pendientes > 0) {
                    r.evidencia++;
                }
                if (politica == Politica::Fifo && lectoras_activas > 0) {
                    r.evidencia++;
                }
            } else {
                if (lectoras_activas > 0 || escritoras_activas > 0) {
                    fallar(r, i, "todas: una escritora entro con lectoras o escritora activas");
                    return r;
                }
                if (politica == Politica::Lectores && lectoras_pendientes > 0) {
                    fallar(r, i, "lectores: una escritora entro con lectoras pendientes");
                    return r;
                }
            }
            if (politica == Politica::Fifo && a.turno != r.entradas) {
                fallar(r, i, "fifo: el Entra numero " + std::to_string(r.entradas) +
                             " tiene turno " + std::to_string(a.turno));
                return r;
            }
            r.entradas++;
            if (lectora) { lectoras_pendientes--; lectoras_activas++; }
            else         { escritoras_pendientes--; escritoras_activas++; }
        }
        // ---- Sale ----
        else {
            if (lectora) lectoras_activas--;
            else         escritoras_activas--;
        }
    }

    if (lectoras_activas || escritoras_activas || lectoras_pendientes || escritoras_pendientes) {
        fallar(r, traza.size(), "traza incompleta: quedan hebras activas o pendientes");
    }
    return r;
}

void imprimir_traza(std::ostream& salida, const std::vector<AnotacionTraza>& traza,
                    size_t desde, size_t hasta) {
    if (hasta > traza.size()) hasta = traza.size();
    for (size_t i = desde; i < hasta; i++) {
        const AnotacionTraza& a = traza[i];
        salida << std::setw(7) << i << "  hebra " << std::setw(3) << a.hebra << "  "
               << std::left << std::setw(9) << texto_tipo(a.tipo) << "  "
               << std::setw(5) << texto_accion(a.accion) << std::right;
        if (a.turno >= 0) salida << "  turno " << a.turno;
        salida << "\n";
    }
}
