#include "Cuenta.h"
#include <chrono>
#include <thread>

bool Cuenta::transferirA(Cuenta& destino, long importe,
                         Estadisticas& estadisticas, ModoTransferencia modo) {
    if (&destino == this) {
        return false;
    }

    // Modo Carrera es el que activa el modo carrera y no coge los mutex de las cuentas por lo que hariamos la operación sin protección.
    if (modo == ModoTransferencia::Carrera) {
        return mover(destino, importe, estadisticas);
    }

    // Modo Interbloqueo: cogemos primero el mutex de la cuenta origen y despues el de la cuenta destino, uno detras de otro y sin ningun orden. Si otro cliente hace lo mismo al reves (origen y destino cambiados) cada uno se queda con una cuenta y espera la otra para siempre. Seguimos usando lock_guard para no llamar a lock/unlock a mano.
    if (modo == ModoTransferencia::Interbloqueo) {
        std::lock_guard<std::mutex> g1(m_);                                    // 1) cogemos la cuenta origen
        // Este sleep NO arregla ningun problema de sincronizacion, solo da tiempo a que el otro cliente coja la cuenta que vamos a pedir para que el interbloqueo se vea siempre. Solo esta en este modo de fallo, la version correcta no lo tiene.
        std::this_thread::sleep_for(std::chrono::microseconds(50));
        std::lock_guard<std::mutex> g2(destino.m_);                            // 2) pedimos la cuenta destino SIN soltar la origen
        return mover(destino, importe, estadisticas);
    }

    // Modo Correcto: cogemos los mutex de las cuentas origen y destino a la vez para evitar data races e interbloqueos y hacer la operación con protección.
    std::scoped_lock bloqueo(m_, destino.m_);
    return mover(destino, importe, estadisticas);
}

bool Cuenta::mover(Cuenta& destino, long importe, Estadisticas& estadisticas) {
    // Si no hay saldo suficiente en la cuenta origen, no se hace nada y se devuelve false
    if (saldo_ < importe) {
        return false;
    }

    // Ponemos un retraso de 1 ms para simular un tiempo de retraso (en el enunciado nos pide evitar sleep como sincornizacion pero en este caso es para un retraso y no evitar data races)
    std::this_thread::sleep_for(std::chrono::milliseconds(1));

    saldo_ -= importe;
    destino.saldo_ += importe;

    // Evitar saldos negativos
    if (saldo_ < 0) {
        estadisticas.violacion("saldo negativo tras una transferencia");
    }

    // Aviso a una posible retirada que esté esperando saldo en la cuenta destino.
    destino.cv_.notify_all();
    return true;
}

void Cuenta::ingresar(long euros) {
    std::lock_guard<std::mutex> g(m_);                       // solo cogemos esta cuenta
    std::this_thread::sleep_for(std::chrono::milliseconds(1)); // el ingreso dura 1 ms con la cuenta cogida
    saldo_ += euros;
    ingresos_ += euros;                                      // mismo mutex que el saldo: el auditor nunca ve uno sin el otro
    cv_.notify_all();                                        // aviso a una retirada que este esperando saldo
}

bool Cuenta::retirar(long euros, std::chrono::milliseconds plazo, Estadisticas& estadisticas) {
    std::unique_lock<std::mutex> lock(m_);
    const auto inicio = std::chrono::steady_clock::now();

    // Espera a que haya saldo suficiente, como mucho plazo. wait_for con predicado devuelve el valor del predicado: false si ha caducado. Mientras espera suelta el mutex de la cuenta.
    const bool hayDinero = cv_.wait_for(lock, plazo, [this, euros]() { return saldo_ >= euros; });
    estadisticas.registrarEspera("cliente (retirada esperando saldo)", std::chrono::steady_clock::now() - inicio);

    if (!hayDinero) {
        return false;                                        // no ha llegado dinero a tiempo: no se hace
    }

    std::this_thread::sleep_for(std::chrono::milliseconds(1)); // la retirada dura 1 ms con la cuenta cogida
    saldo_ -= euros;
    retiradas_ += euros;                                     // mismo mutex que el saldo
    if (saldo_ < 0) {
        estadisticas.violacion("saldo negativo tras una retirada");
    }
    return true;
}

long Cuenta::saldo() const {
    std::lock_guard<std::mutex> g(m_);            //protege el acceso a saldo
    return saldo_;
}
