// verificador.h -- Verificación de la traza de admisión (R6).
#pragma once

#include <vector>
#include <string>
#include <ostream>
#include "comun.h"

struct ResultadoVerificacion {
    bool ok = true;
    long indice_violacion = -1;  // primera anotación que incumple una regla
    std::string regla;
    long evidencia = 0;          // indicador de evidencia de la política
    std::string que_mide;
    long entradas = 0;           // total de anotaciones "Entra"
};

// Se detiene en la primera violación.
ResultadoVerificacion verificar_traza(const std::vector<AnotacionTraza>& traza,
                                      Politica politica);

// Escribe las anotaciones [desde, hasta) en formato legible.
void imprimir_traza(std::ostream& salida, const std::vector<AnotacionTraza>& traza,
                    size_t desde, size_t hasta);

const char* texto_tipo(Tipo t);
const char* texto_accion(Accion a);
const char* texto_politica(Politica p);
