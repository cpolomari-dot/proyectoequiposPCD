#pragma once

#include <condition_variable>
#include <mutex>
#include <vector>

#include "Antifraude.h"
#include "Cuenta.h"
#include "Estadisticas.h"

class Banco {

public:

    Banco(int cuentas, int distancia, int operaciones, int umbral,
          int periodoAuditor, bool falloInanicion, Estadisticas& estadisticas);

    // Hilos gestionados por Banco 

    void cliente(int i); //El hilo de un cliente que realiza operaciones de transferencia entre cuentas
    void auditor(); //El hilo del auditor que comprueba invariantes y estadísticas
    void nomina(); //El hilo de la nómina que realiza ingresos y retiradas periódicas

    // Cierre, comprobación de invariantes y consulta

    void cerrarAuditorYNomina();
    void comprobarInvariantesFinales();
    void conectarAntifraude(Antifraude* antifraude);
    long total() const; //Suma los saldos de todas las cuentas

    // Contabilización de ingresos y retiradas para el invariante de suma

    void registrarIngreso(long cantidad); //Suma los ingresos
    void registrarRetirada(long cantidad); //Sumas las retiradas de forma segura

private:
    void comprobarInvariantesConCuentasBloqueadas();

    std::vector<Cuenta> cuentas_;
    int distancia_;
    int operaciones_;
    int umbral_;
    int periodo_auditor_;
    bool fallo_inanicion_;
    Estadisticas& estadisticas_;
    Antifraude* antifraude_ = nullptr;


    // Cierre limpio del auditor y de la nómina con el monitor interno de estado

    std::mutex mtx_estado_;
    std::condition_variable cv_cierre_;
    bool detener_hilos_ = false;


    // El mutex y los contadores protegidos para el cálculo del saldo esperado, en el invariante

    std::mutex mtx_totales_;
    long long ingresos_ = 0;
    long long retiradas_ = 0;
};