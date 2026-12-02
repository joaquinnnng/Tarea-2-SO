// comun.h -- Tipos compartidos: políticas, traza de admisión y registro.
#pragma once

enum class Politica { Lectores, Escritores, Fifo };
enum class Tipo { Lectora, Escritora };
enum class Accion { Pide, Entra, Sale };

// Una anotación de la traza (R6).
struct AnotacionTraza {
    int hebra;       // identificador lógico de la hebra
    Tipo tipo;
    Accion accion;
    long turno;      // turno FIFO; -1 en las otras políticas
};

// Recurso compartido (R2). Invariante: doble_version == 2 * version.
struct Registro {
    long version = 0;
    long doble_version = 0;
};

// Identificador lógico de la hebra actual; definido en rw.cpp.
extern thread_local int id_hebra;
