// rw.cpp -- Programa principal.
//
// Uso: ./rw <cond|atomic> <lectores|escritores|fifo> <L> <E> <K> <dur_lec_us> <dur_esc_us> [notraza]
// RW_TRAZA_ARCHIVO=archivo  guarda la traza completa (modo cond con traza).
// Salida: 0 correcto, 1 error de uso, 2 falla una invariante o la verificación.
#include <iostream>
#include <fstream>
#include <iomanip>
#include <string>
#include <vector>
#include <thread>
#include <atomic>
#include <chrono>
#include <memory>
#include <climits>
#include <cstdlib>
#include <ctime>
#include <system_error>
#include "comun.h"
#include "monitor_rw.h"
#include "control_atomico_rw.h"
#include "verificador.h"

thread_local int id_hebra = -1;

// ----------------------------- Parámetros (R1) -----------------------

enum class Modo { Cond, Atomic };

struct Configuracion {
    Modo modo;
    Politica politica;
    std::string nombre_modo;
    std::string nombre_politica;
    long L, E, K;
    long dur_lec_us, dur_esc_us;
    bool con_traza;
};

static void mostrar_uso(const char* programa) {
    std::cerr << "uso: " << programa
              << " <cond|atomic> <lectores|escritores|fifo> <L> <E> <K>"
                 " <dur_lec_us> <dur_esc_us> [notraza]\n";
}

// Entero no negativo que cabe en un long.
static bool leer_entero(const std::string& texto, long& valor) {
    if (texto.empty()) return false;
    for (char c : texto) {
        if (c < '0' || c > '9') return false;
    }
    try {
        valor = std::stol(texto);
    } catch (...) {
        return false;
    }
    return true;
}

static bool leer_parametros(int argc, char* argv[], Configuracion& cfg) {
    if (argc != 8 && argc != 9) {
        std::cerr << "error: se esperaban 7 u 8 parametros y se recibieron "
                  << (argc - 1) << "\n";
        return false;
    }

    cfg.nombre_modo = argv[1];
    if (cfg.nombre_modo == "cond")        cfg.modo = Modo::Cond;
    else if (cfg.nombre_modo == "atomic") cfg.modo = Modo::Atomic;
    else {
        std::cerr << "error: modo desconocido '" << cfg.nombre_modo
                  << "' (use cond o atomic)\n";
        return false;
    }

    cfg.nombre_politica = argv[2];
    if (cfg.nombre_politica == "lectores")        cfg.politica = Politica::Lectores;
    else if (cfg.nombre_politica == "escritores") cfg.politica = Politica::Escritores;
    else if (cfg.nombre_politica == "fifo")       cfg.politica = Politica::Fifo;
    else {
        std::cerr << "error: politica desconocida '" << cfg.nombre_politica
                  << "' (use lectores, escritores o fifo)\n";
        return false;
    }

    if (cfg.modo == Modo::Atomic && cfg.politica != Politica::Escritores) {
        std::cerr << "error: el modo atomic solo implementa la politica escritores\n";
        return false;
    }

    if (!leer_entero(argv[3], cfg.L) || !leer_entero(argv[4], cfg.E) ||
        !leer_entero(argv[5], cfg.K) || !leer_entero(argv[6], cfg.dur_lec_us) ||
        !leer_entero(argv[7], cfg.dur_esc_us)) {
        std::cerr << "error: L, E, K y las duraciones deben ser enteros no negativos\n";
        return false;
    }

    if (cfg.L < 1 || cfg.E < 1) {
        std::cerr << "error: se requiere L >= 1 y E >= 1\n";
        return false;
    }
    if (cfg.L + cfg.E > 1000) {
        std::cerr << "error: se requiere L + E <= 1000\n";
        return false;
    }
    if (cfg.K < 1) {
        std::cerr << "error: se requiere K >= 1\n";
        return false;
    }
    // 2*E*K y (L+E)*K deben caber en un long (se compara dividiendo).
    if (cfg.K > LONG_MAX / (2 * cfg.E) || cfg.K > LONG_MAX / (cfg.L + cfg.E)) {
        std::cerr << "error: K es demasiado grande (2*E*K o (L+E)*K no caben en un long)\n";
        return false;
    }

    cfg.con_traza = true;
    if (argc == 9) {
        if (std::string(argv[8]) == "notraza") {
            cfg.con_traza = false;
        } else {
            std::cerr << "error: el octavo parametro solo puede ser 'notraza'\n";
            return false;
        }
    }
    return true;
}

// --------------------- Registro y diagnóstico (R2) -------------------

static Registro reg;   // solo se accede dentro del intervalo admitido

// Diagnóstico, separado del estado de admisión: se actualiza después de
// entrar y antes de salir.
static std::atomic<long> diag_lectoras_dentro{0};
static std::atomic<long> diag_escritoras_dentro{0};
static std::atomic<long> diag_max_lectoras{0};
static std::atomic<long> diag_violaciones{0};   // escritora junto a otra hebra

static void actualizar_maximo(std::atomic<long>& maximo, long valor) {
    long previo = maximo.load();
    while (valor > previo && !maximo.compare_exchange_weak(previo, valor)) {
    }
}

// Resultados locales de cada hebra; se suman después de los join().
struct ResultadoHebra {
    long operaciones = 0;
    long inconsistencias = 0;
    long long espera_total_ns = 0;   // suma de esperas de admisión
    long long espera_max_ns = 0;     // mayor espera de admisión
    FallosAdmision fallos;           // solo modo atomic
};

using Reloj = std::chrono::steady_clock;

static long long nanosegundos_desde(Reloj::time_point inicio) {
    return std::chrono::duration_cast<std::chrono::nanoseconds>(Reloj::now() - inicio).count();
}

static void dormir_us(long us) {
    if (us > 0) std::this_thread::sleep_for(std::chrono::microseconds(us));
}

// --------------------------- Hebras ---------------------------------

static void hebra_lectora(ControlRW* control, int id, const Configuracion* cfg,
                          ResultadoHebra* res) {
    id_hebra = id;
    for (long i = 0; i < cfg->K; i++) {
        // Espera de admisión: desde la llamada hasta que retorna.
        Reloj::time_point t0 = Reloj::now();
        control->entrar_lectura();
        long long espera = nanosegundos_desde(t0);
        res->espera_total_ns += espera;
        if (espera > res->espera_max_ns) res->espera_max_ns = espera;

        long dentro = ++diag_lectoras_dentro;
        actualizar_maximo(diag_max_lectoras, dentro);
        if (diag_escritoras_dentro.load() != 0) diag_violaciones++;

        long v = reg.version;
        long d = reg.doble_version;
        if (d != 2 * v) res->inconsistencias++;
        dormir_us(cfg->dur_lec_us);

        --diag_lectoras_dentro;
        control->salir_lectura();
        res->operaciones++;
    }
    if (cfg->modo == Modo::Atomic) res->fallos = ControlAtomicoRW::fallos_de_esta_hebra();
}

static void hebra_escritora(ControlRW* control, int id, const Configuracion* cfg,
                            ResultadoHebra* res) {
    id_hebra = id;
    for (long i = 0; i < cfg->K; i++) {
        Reloj::time_point t0 = Reloj::now();
        control->entrar_escritura();
        long long espera = nanosegundos_desde(t0);
        res->espera_total_ns += espera;
        if (espera > res->espera_max_ns) res->espera_max_ns = espera;

        long escritoras = ++diag_escritoras_dentro;
        if (escritoras != 1 || diag_lectoras_dentro.load() != 0) diag_violaciones++;

        reg.version++;
        reg.doble_version = 2 * reg.version;
        dormir_us(cfg->dur_esc_us);

        --diag_escritoras_dentro;
        control->salir_escritura();
        res->operaciones++;
    }
    if (cfg->modo == Modo::Atomic) res->fallos = ControlAtomicoRW::fallos_de_esta_hebra();
}

// Tiempo de CPU de todo el proceso.
static double cpu_segundos() {
    timespec ts;
    clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &ts);
    return ts.tv_sec + ts.tv_nsec / 1e9;
}

// ----------------------------- main ---------------------------------

int main(int argc, char* argv[]) {
    Configuracion cfg;
    if (!leer_parametros(argc, argv, cfg)) {
        mostrar_uso(argv[0]);
        return 1;
    }

    std::unique_ptr<ControlRW> control;
    MonitorRW* monitor = nullptr;
    if (cfg.modo == Modo::Cond) {
        monitor = new MonitorRW(cfg.politica, cfg.con_traza);
        control.reset(monitor);
    } else {
        control.reset(new ControlAtomicoRW());
    }

    const long total_hebras = cfg.L + cfg.E;
    std::vector<ResultadoHebra> resultados(total_hebras);
    std::vector<std::thread> hebras;
    hebras.reserve(total_hebras);

    // Región medida: desde antes de crear las hebras hasta el último join().
    double cpu_inicio = cpu_segundos();
    Reloj::time_point inicio = Reloj::now();

    // Hebras 0..L-1 lectoras, L..L+E-1 escritoras.
    bool error_creacion = false;
    for (long i = 0; i < total_hebras; i++) {
        try {
            if (i < cfg.L) {
                hebras.emplace_back(hebra_lectora, control.get(), (int)i, &cfg, &resultados[i]);
            } else {
                hebras.emplace_back(hebra_escritora, control.get(), (int)i, &cfg, &resultados[i]);
            }
        } catch (const std::system_error& e) {
            std::cerr << "error: no se pudo crear la hebra " << i << ": " << e.what() << "\n";
            error_creacion = true;
            break;
        }
    }
    long long creacion_ns = nanosegundos_desde(inicio);

    // Se espera a las hebras creadas aunque haya fallado la creación.
    for (std::thread& h : hebras) h.join();

    long long pared_ns = nanosegundos_desde(inicio);
    double cpu_s = cpu_segundos() - cpu_inicio;

    if (error_creacion) {
        std::cerr << "se crearon " << hebras.size() << " de " << total_hebras
                  << " hebras; se termina sin resultados\n";
        return 1;
    }

    long lecturas = 0, escrituras = 0, inconsistencias = 0;
    long long espera_lec_total = 0, espera_lec_max = 0;
    long long espera_esc_total = 0, espera_esc_max = 0;
    FallosAdmision fallos;
    for (long i = 0; i < total_hebras; i++) {
        const ResultadoHebra& r = resultados[i];
        inconsistencias += r.inconsistencias;
        fallos.sumar(r.fallos);
        if (i < cfg.L) {
            lecturas += r.operaciones;
            espera_lec_total += r.espera_total_ns;
            if (r.espera_max_ns > espera_lec_max) espera_lec_max = r.espera_max_ns;
        } else {
            escrituras += r.operaciones;
            espera_esc_total += r.espera_total_ns;
            if (r.espera_max_ns > espera_esc_max) espera_esc_max = r.espera_max_ns;
        }
    }

    // Invariantes (R2).
    const long version_esperada = cfg.E * cfg.K;
    const long doble_esperada = 2 * cfg.E * cfg.K;
    bool correcto = reg.version == version_esperada &&
                    reg.doble_version == doble_esperada &&
                    inconsistencias == 0 &&
                    diag_violaciones.load() == 0;

    auto ms = [](long long ns) { return ns / 1e6; };
    auto us_prom = [](long long ns, long n) { return n > 0 ? ns / 1e3 / n : 0.0; };

    std::cout << std::fixed << std::setprecision(3);
    std::cout << "modo                 = " << cfg.nombre_modo << "\n"
              << "politica             = " << cfg.nombre_politica << "\n"
              << "L                    = " << cfg.L << "\n"
              << "E                    = " << cfg.E << "\n"
              << "K                    = " << cfg.K << "\n"
              << "dur_lec_us           = " << cfg.dur_lec_us << "\n"
              << "dur_esc_us           = " << cfg.dur_esc_us << "\n"
              << "operaciones          = " << lecturas + escrituras
              << "  (lecturas " << lecturas << ", escrituras " << escrituras << ")\n"
              << "version_final        = " << reg.version
              << "  (esperado " << version_esperada << ")\n"
              << "doble_version_final  = " << reg.doble_version
              << "  (esperado " << doble_esperada << ")\n"
              << "inconsistencias      = " << inconsistencias << "\n"
              << "violaciones          = " << diag_violaciones.load()
              << "  (escritora junto a otra hebra)\n"
              << "max_lectoras_simult  = " << diag_max_lectoras.load() << "\n"
              << "tiempo_pared_ms      = " << ms(pared_ns) << "\n"
              << "tiempo_creacion_ms   = " << ms(creacion_ns) << "\n"
              << "tiempo_cpu_ms        = " << cpu_s * 1e3 << "\n"
              << "espera_lec_prom_us   = " << us_prom(espera_lec_total, lecturas) << "\n"
              << "espera_lec_max_us    = " << espera_lec_max / 1e3 << "\n"
              << "espera_esc_prom_us   = " << us_prom(espera_esc_total, escrituras) << "\n"
              << "espera_esc_max_us    = " << espera_esc_max / 1e3 << "\n";

    if (cfg.modo == Modo::Atomic) {
        std::cout << "fallos_ocupado       = " << fallos.recurso_ocupado << "\n"
                  << "fallos_esperando     = " << fallos.escritoras_esperando
                  << "  (lectoras frenadas por escritoras esperando)\n"
                  << "fallos_cas           = " << fallos.cas_fallido << "\n"
                  << "fallos_total         = " << fallos.total() << "\n";
    }

    std::cout << "correcto             = " << (correcto ? "SI" : "NO") << "\n";

    bool politica_ok = true;
    if (cfg.modo == Modo::Cond) {
        if (!cfg.con_traza) {
            std::cout << "politica_ok          = (traza desactivada)\n";
        } else {
            std::vector<AnotacionTraza> traza = monitor->obtener_traza();
            ResultadoVerificacion v = verificar_traza(traza, cfg.politica);
            politica_ok = v.ok;
            std::cout << "anotaciones_traza    = " << traza.size() << "\n"
                      << "politica_ok          = " << (v.ok ? "SI" : "NO") << "\n";
            if (!v.ok) {
                std::cout << "violacion_anotacion  = " << v.indice_violacion << "\n"
                          << "regla_incumplida     = " << v.regla << "\n";
            }
            std::cout << "evidencia            = " << v.evidencia
                      << "  (" << v.que_mide << ")\n";

            if (const char* archivo = std::getenv("RW_TRAZA_ARCHIVO")) {
                std::ofstream salida(archivo);
                if (salida) {
                    imprimir_traza(salida, traza, 0, traza.size());
                    std::cout << "traza_guardada_en    = " << archivo << "\n";
                } else {
                    std::cerr << "aviso: no se pudo abrir " << archivo << "\n";
                }
            }
        }
    }

    return (correcto && politica_ok) ? 0 : 2;
}
