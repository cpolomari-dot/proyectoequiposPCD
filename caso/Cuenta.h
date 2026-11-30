#pragma once
#include <chrono>
#include <condition_variable>
#include <mutex>
#include "Estadisticas.h"

// modos de la transferencia: Correcto es la version buena, Carrera no coge los mutex e Interbloqueo coge primero la cuenta origen y despues la destino sin orden
enum class ModoTransferencia { Correcto, Carrera, Interbloqueo };

//LINIAS CON ESPECIAL ATENCION PARA INTERACTUAR CON ELLAS:L16, L31
class Cuenta {
public:
    // le damos el valor que pide el enunciado a la cuenta 
    Cuenta() : saldo_(200) {}

    // Mueve importe de esta cuenta (origen) a destino, devuelve true si se hizo y false si no había saldo.MUY IMPORTANTE segun el modo: Correcto coge los mutex de las dos cuentas a la vez, Carrera no coge ninguno (activa modo carrera) e Interbloqueo coge primero el del origen y despues el del destino (activa modo interbloqueo).
    bool transferirA(Cuenta& destino, long importe,
                     Estadisticas& estadisticas, ModoTransferencia modo);

    // Ingresa euros en esta cuenta (dura 1 ms con la cuenta cogida) y avisa a una retirada que este esperando saldo.
    void ingresar(long euros);

    // Retira euros de esta cuenta. Si no hay saldo espera como mucho plazo a que llegue dinero. Devuelve false si caduca el plazo y no se hace nada.
    bool retirar(long euros, std::chrono::milliseconds plazo, Estadisticas& estadisticas);

    // Devuelve el saldo cogiendo el mutex para evitar data races.
    long saldo() const;

    // parte para el auditor (p3) y para poder comprobar invariantes (p4), nos permite coger el mutex leer el saldo y devolver sin tener quecoger el mutex resulta muy util para no tener que bloquear otros hilos mientras se comprueba
    std::mutex& mutex() { return m_; }
    // MUY IMPORTANTE solo es seguro si quien lo llama ya tiene el mutex de esta cuenta.
    long saldoSinBloquear() const { return saldo_; }
    // lo mismo para los contadores de ingresos y retiradas de esta cuenta (los usa el auditor para el invariante de la suma)
    long ingresosSinBloquear() const { return ingresos_; }
    long retiradasSinBloquear() const { return retiradas_; }

private:
    // Comprueba el saldo se espera 1 ms y mueve el dinero. Supone que los mutex ya están cogidos menos cuando activa modo carrera.
    bool mover(Cuenta& destino, long importe, Estadisticas& estadisticas);

    mutable std::mutex m_;            // protege saldo_, ingresos_ y retiradas_ para poder cogerlo en saldo()
    std::condition_variable cv_;      // aviso de ha llegado dinero
    long saldo_;                      // euros de la cuenta
    long ingresos_ = 0;               // total de euros ingresados en esta cuenta (clientes y nomina), se cambia con el mismo mutex que saldo_
    long retiradas_ = 0;              // total de euros retirados de esta cuenta, se cambia con el mismo mutex que saldo_
};