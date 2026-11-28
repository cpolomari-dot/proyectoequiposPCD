#include "Cuenta.h"
#include "Estadisticas.h"
#include <chrono>
#include <thread>

bool Cuenta::transferir(Cuenta& origen, Cuenta& destino, long importe,
                        Estadisticas& estadisticas, bool sinCerrojo) {
    //metodo de sguridad por si es la misma cuenta origen y destino (igualmente el mutex no nos permitiria hacerlo pero de esta forma nos evitamos tener que coger los mutex y parar otros hilos)
    if (&origen == &destino) {
        return false;
    }

    // Creamos el modo sinCerrojo que es el que activa el modo carrera y no coge los mutex de las cuentas por lo ariamos la operación sin protección.
    if (sinCerrojo) {
        return mover(origen, destino, importe, estadisticas);
    }

    // Cogemos los mutex de las cuentas origen y destino para evitar data races y hacer la operación con protección.
    std::scoped_lock bloqueo(origen.m_, destino.m_);
    return mover(origen, destino, importe, estadisticas);
}

bool Cuenta::mover(Cuenta& origen, Cuenta& destino, long importe, Estadisticas& estadisticas) {
    // Si no hay saldo suficiente en la cuenta origen, no se hace nada y se devuelve false
    if (origen.saldo_ < importe) {
        return false;                  
    }

    // Ponemos un retraso de 1 ms para simular un tiempo de retraso (en el enunciado nos pide evitar sleep como sincornizacion pero en este caso es para un retraso y no evitar data races)
    std::this_thread::sleep_for(std::chrono::milliseconds(1));

    origen.saldo_ -= importe;
    destino.saldo_ += importe;

    // Evitar saldos negativos
    if (origen.saldo_ < 0) {
        estadisticas.violacion("saldo negativo tras una transferencia");
    }

    // Aviso a una posible retirada que esté esperando saldo en la cuenta destino.
    destino.cv_.notify_all();
    return true;
}

long Cuenta::saldo() const {
    std::scoped_lock g(m_);            //protege el acceso a saldo 
    return saldo_;
}