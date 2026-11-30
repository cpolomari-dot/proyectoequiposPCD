#include "Banco.h"
#include "Config.h"
#include "Estadisticas.h"
#include "Traza.h"
#include "Vigilante.h"
#include <chrono>
#include <string>
#include <thread>
// permite elegir el modo de funcionamiento del banco según la configuración
ModoTransferencia elegirModo(const Config& config) {
    if (config.fallo("carrera")) {
        return ModoTransferencia::Carrera;
    }
    if (config.fallo("interbloqueo")) {
        return ModoTransferencia::Interbloqueo;
    }
    return ModoTransferencia::Correcto;
}
Banco::Banco(Contexto ctx, int cuentas, int distancia, int operaciones, int umbral)
    : ctx_(ctx),
      cuentas_(cuentas),                           // crea las cuentas necesarias con el saldo indicado en el enunciado
      distancia_(distancia),
      operaciones_(operaciones),
      umbral_(umbral),
      modo_(elegirModo(ctx.config)),               // elegir el modo de funcionamiento del banco según la configuración
      periodo_auditor_(ctx.config.entero("periodo_auditor", 20)),
      fallo_inanicion_(ctx.config.fallo("inanicion")),
      estadisticas_(ctx.estadisticas) {}

// Hilo del cliente. Cada cliente trabaja siempre con las mismas dos cuentas.
void Banco::cliente(int i) {
    const int n = (int)cuentas_.size();
    const int a = i % n;                           // primera cuenta del cliente
    const int b = (i + distancia_) % n;            // segunda cuenta del cliente

    for (int j = 0; j < operaciones_; ++j) {
        // a en las operaciones pares y b en las impares esto es para que no se bloquee el hilo y se pueda hacer la transferencia
        const int origen  = (j % 2 == 0) ? a : b;
        const int destino = (j % 2 == 0) ? b : a;

        // El tipo de operación depende de j % 5  0, 1 y 2 son transferencias.
        if (j % 5 <= 2) {
            const long importe = 10 + (13 * i + 7 * j) % 100;   // fórmula que sacamos del enunciado del problema del codigo
            const bool hecha = cuentas_[origen].transferirA(cuentas_[destino], importe, ctx_.estadisticas, modo_);
            // Si se hizo y el importe es sospechoso, hay que avisar al antifraude.
            if (hecha && importe >= umbral_) {
                // Parte de p4 activar anti fraude
            }
        }
        else if (j % 5 == 3) {
            // P2: j % 5 == 3 es un ingreso de 30 euros en el origen
            cuentas_[origen].ingresar(30);
            registrarIngreso(30);
        } else if (j % 5 == 4) {
            // P2: j % 5 == 4 es una retirada de 60 euros del origen (espera máx. 20 ms)
            if (cuentas_[origen].retirar(60, std::chrono::milliseconds(20), &ctx_.estadisticas)) {
                registrarRetirada(60);
            }
        }

        // terminamos la operacion si la trza esta activa
        if (ctx_.traza.activa()) {
            ctx_.traza.evento("cliente " + std::to_string(i), "operación " + std::to_string(j));
        }
        ctx_.estadisticas.sumar("operaciones hechas", 1);
        ctx_.vigilante.progreso();                 // sin esto el vigilante corta a los 2 s para que no se quede bloqueado el programa
    }
}

// Suma de todos los saldos. saldo() coge el mutex de cada cuenta para que no haya data races.
long Banco::total() const {

    long suma = 0;
    for (const Cuenta& c : cuentas_) {

        suma += c.saldo(); // Suma el saldo de cada cuenta
    }
    return suma;
}


//Parte 3 - Quique

void Banco::auditor() {

    while (true) {
        {
            std::unique_lock<std::mutex> lock(mtx_estado_);
            cv_cierre_.wait_for(
                lock,
                std::chrono::milliseconds(periodo_auditor_),
                [this]() { return detener_hilos_; }
            );
            if (detener_hilos_) {

                break; // Sale del bucle si el main ha ordenado detenerlo
            }
        }

        const auto inicio = std::chrono::steady_clock::now(); //Marca el inicio para medir la espera

        if (fallo_inanicion_) { // Intenta adquirir los mutex sin bloquearse

            bool hecha = false;
            while (!hecha) {

                {
                    std::lock_guard<std::mutex> lock(mtx_estado_);
                    if (detener_hilos_) {
                        return; //Evita quedase reintentándolo si ya le toca cerrar
                    }
                }

                std::vector<std::unique_lock<std::mutex>> locks;
                locks.reserve(cuentas_.size());
                bool ok = true;

                for (size_t idx = 0; idx < cuentas_.size(); ++idx) { // Intenta bloquear la cuenta idx sin esperar si está ocupada

                    std::unique_lock<std::mutex> lk(cuentas_[idx].mutex(), std::try_to_lock);
                    if (!lk.owns_lock()) {

                        ok = false;
                        break; //Si falla una, deja de intentar y suelta las anteriores
                    }
                    locks.push_back(std::move(lk));
                }

                if (!ok) { // Si no ha podido bloquear todas, suelta las que sí y espera un poco antes de reintentar

                    locks.clear();
                    estadisticas_.sumar("pasadas fallidas", 1);
                    std::this_thread::sleep_for(std::chrono::milliseconds(1));
                    continue;
                }

                comprobarInvariantesConCuentasBloqueadas();
                estadisticas_.sumar("pasadas del auditor", 1);
                hecha = true;
            }
        } else { // Bloquea todas las cuentas, aunque tenga que esperar a que se liberen

            std::vector<std::unique_lock<std::mutex>> locks;
            locks.reserve(cuentas_.size());

            for (size_t idx = 0; idx < cuentas_.size(); ++idx) { // Bloquea la cuenta idx, esperando si está ocupada

                locks.emplace_back(cuentas_[idx].mutex());
            }

            comprobarInvariantesConCuentasBloqueadas();
            estadisticas_.sumar("pasadas del auditor", 1);
        }

        const auto fin = std::chrono::steady_clock::now();
        estadisticas_.registrarEspera("auditor", fin - inicio);
    }
}

void Banco::nomina() {

    while (true) { //Bucle infinito hasta que el main le ordene detenerse
        {
            std::unique_lock<std::mutex> lock(mtx_estado_);
            cv_cierre_.wait_for(
                lock,
                std::chrono::milliseconds(30),
                [this]() { return detener_hilos_; }
            );

            if (detener_hilos_) { //Sale del bucle si el main ha ordenado detenerlo

                break;
            }
        }

        for (size_t idx = 0; idx < cuentas_.size(); ++idx) { //Recorre todas las cuentas y realiza un ingreso de 10 en cada una

            {
                std::lock_guard<std::mutex> lock(mtx_estado_);
                if (detener_hilos_) {
                    return;
                }
            }
            cuentas_[idx].ingresar(10); //Realiza el ingreso de 10 en la cuenta actual
            registrarIngreso(10);
            std::this_thread::sleep_for(std::chrono::milliseconds(1)); //Simula un tiempo de procesamiento para cada ingreso
        }
    }
}

void Banco::cerrarAuditorYNomina() {

    {

        std::lock_guard<std::mutex> lock(mtx_estado_); // Bloquea el mutex para proteger el acceso a la variable detener_hilos_
        detener_hilos_ = true;
    }
    cv_cierre_.notify_all();
}

void Banco::registrarIngreso(long cantidad) { // Suma los ingresos de forma segura

    std::lock_guard<std::mutex> lock(mtx_totales_);
    ingresos_ += cantidad;
}

void Banco::registrarRetirada(long cantidad) { // Suma las retiradas de forma segura

    std::lock_guard<std::mutex> lock(mtx_totales_);
    retiradas_ += cantidad;
}

void Banco::comprobarInvariantesConCuentasBloqueadas() { // Comprueba los invariantes de las cuentas, asumiendo que ya están bloqueadas

    const long long n = static_cast<long long>(cuentas_.size());
    long long sumaSaldos = 0;

    for (size_t i = 0; i < cuentas_.size(); ++i) {

        const long long saldo = cuentas_[i].saldoSinBloquear();
        if (saldo < 0) {
            estadisticas_.violacion("Saldo negativo en cuenta " + std::to_string(i)); // Registra la violación si el saldo es negativo
        }
        sumaSaldos += saldo;
    }

    long long totalIngresos = 0;
    long long totalRetiradas = 0;

    {
        std::lock_guard<std::mutex> lock(mtx_totales_); // Bloquea el mutex para proteger el acceso a los contadores de ingresos y retiradas
        totalIngresos = ingresos_;
        totalRetiradas = retiradas_;
    }

    const long long saldoEsperado = 200LL * n + totalIngresos - totalRetiradas; // Calcula el saldo esperado según el invariante
    if (sumaSaldos != saldoEsperado) {

        estadisticas_.violacion( // Registra la violación si la suma de saldos no coincide con el saldo esperado

            "Invariante de suma roto: actual=" + std::to_string(sumaSaldos) +
            ", esperado=" + std::to_string(saldoEsperado)
        );
    }
}

void Banco::comprobarInvariantesFinales() {

    std::vector<std::unique_lock<std::mutex>> locks; // Vector para almacenar los locks de las cuentas
    locks.reserve(cuentas_.size());

    for (size_t i = 0; i < cuentas_.size(); ++i) { // Itera sobre todas las cuentas para bloquearlas antes de comprobar los invariantes

        locks.emplace_back(cuentas_[i].mutex()); // Bloquea cada cuenta para asegurar que no se modifiquen durante la comprobación
    }
    comprobarInvariantesConCuentasBloqueadas();
}