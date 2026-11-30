#pragma once

#include <condition_variable>
#include <mutex>
#include <vector>

#include "Cuenta.h"
#include "Estadisticas.h"
#include "Contexto.h"      

class Banco {

public:
    //recibe los valores del proyecto (contexto)
    Banco(Contexto ctx, int cuentas, int distancia, int operaciones, int umbral);

    // Hilos gestionados por Banco 

    void cliente(int i); //El hilo de un cliente que realiza operaciones de transferencia entre cuentas
    void auditor(); //El hilo del auditor que comprueba invariantes y estadísticas
    void nomina(); //El hilo de la nómina que realiza ingresos y retiradas periódicas

    // Cierre, comprobación de invariantes y consulta

    void cerrarAuditorYNomina();
    void comprobarInvariantesFinales();
    // suma total de los saldos sirve para que podmaos utilizar invariane y vomprobar que la suma de los saldos es correcta y no hay errores en las transferencias
    long total() const; //Suma los saldos de todas las cuentas

    // Contabilización de ingresos y retiradas para el invariante de suma

    void registrarIngreso(long cantidad); //Suma los ingresos
    void registrarRetirada(long cantidad); //Sumas las retiradas de forma segura

private:
    void comprobarInvariantesConCuentasBloqueadas();

    // Metodos para el auditor y la nomina
    Contexto ctx_;                  // acceso a config, estadísticas, traza y vigilante
    std::vector<Cuenta> cuentas_;   // las N cuentas del banco (cada una con 200 euros, su mutex y su variable de condición)
    int distancia_;                 //  separación entre las dos cuentas de cada cliente 
    int operaciones_;               // operaciones que hace cada cliente 
    int umbral_;                    // importe desde el que una transferencia es sospechosa
    ModoTransferencia modo_;        // sirve para elegir el modo de funcionamiento del banco según la configuración
    bool carrera_;                  // si es true activa el fallo de carrera (no coge mutex)
    int periodo_auditor_;
    bool fallo_inanicion_;
    Estadisticas& estadisticas_;


    // Cierre limpio del auditor y de la nómina con el monitor interno de estado

    std::mutex mtx_estado_;
    std::condition_variable cv_cierre_;
    bool detener_hilos_ = false;


    // El mutex y los contadores protegidos para el cálculo del saldo esperado, en el invariante

    std::mutex mtx_totales_;
    long long ingresos_ = 0;
    long long retiradas_ = 0;
};