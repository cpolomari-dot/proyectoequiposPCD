#pragma once

#include <condition_variable>
#include <mutex>
#include <vector>

#include "Antifraude.h"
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
    void conectarAntifraude(Antifraude* antifraude);
    long total() const; //Suma los saldos de todas las cuentas

private:
    void comprobarInvariantesConCuentasBloqueadas();

    // Metodos para el auditor y la nomina
    Contexto ctx_;                  // acceso a config, estadísticas, traza y vigilante
    std::vector<Cuenta> cuentas_;   // las N cuentas del banco (cada una con 200 euros, su mutex y su variable de condición)
    int distancia_;                 //  separación entre las dos cuentas de cada cliente 
    int operaciones_;               // operaciones que hace cada cliente 
    int umbral_;                    // importe desde el que una transferencia es sospechosa
    ModoTransferencia modo_;        // sirve para elegir el modo de funcionamiento del banco según la configuración
    int periodo_auditor_;
    bool fallo_inanicion_;
    Estadisticas& estadisticas_;
    Antifraude* antifraude_ = nullptr;


    // Cierre limpio del auditor y de la nómina con el monitor interno de estado

    std::mutex mtx_estado_;
    std::condition_variable cv_cierre_;
    bool detener_hilos_ = false;
};