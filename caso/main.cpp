#include <chrono>
#include <string>
#include <thread>
#include <vector>
#include "Antifraude.h"
#include "Banco.h"
#include "Config.h"
#include "Contexto.h"
#include "Estadisticas.h"
#include "Lanzador.h"
#include "Traza.h"
#include "Vigilante.h"

bool simulacion(const Config& config, Estadisticas& estadisticas,
                Traza& traza, const std::string& etiqueta) {
    Vigilante vigilante(std::chrono::milliseconds(2000), estadisticas, etiqueta);
    vigilante.iniciar();
    Contexto ctx{config, estadisticas, traza, vigilante};

    const int clientes    = config.entero("clientes", 50);
    const int cuentas     = config.entero("cuentas", 10);
    const int operaciones = config.entero("operaciones", 20);
    const int distancia   = config.entero("distancia", 1);
    const int umbral      = config.entero("umbral", 100);

    Antifraude antifraude;
    Banco banco(ctx, cuentas, distancia, operaciones, umbral);
    banco.conectarAntifraude(&antifraude);

    // primero los hilos que consumen o actuan cada cierto tiempo, despues los clientes
    std::thread hiloAntifraude([&antifraude, &ctx]() { antifraude.bucleHilo(ctx); });
    std::thread hiloAuditor([&banco]() { banco.auditor(); });
    std::thread hiloNomina([&banco]() { banco.nomina(); });

    std::vector<std::thread> hilos;
    for (int i = 0; i < clientes; ++i) {
        hilos.emplace_back([&banco, i]() { banco.cliente(i); });
    }
    for (auto& h : hilos) {
        h.join();
    }

    // cierre: avisamos al auditor y a la nomina, y ponemos el -1 en la cola antifraude
    banco.cerrarAuditorYNomina();
    hiloAuditor.join();
    hiloNomina.join();

    antifraude.encolar(-1);
    hiloAntifraude.join();

    vigilante.detener();

    banco.comprobarInvariantesFinales();
    return estadisticas.sinViolaciones();
}

int main(int argc, char* argv[]) {
    Config config(argc, argv);
    Lanzador lanzador("banco",
                      {"clientes", "cuentas", "operaciones", "distancia", "umbral", "periodo_auditor"},
                      {"carrera", "interbloqueo", "inanicion"});
    return lanzador.ejecutar(config, simulacion);
}