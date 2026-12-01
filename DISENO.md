# Diseño de concurrencia — Caso 3 (Banco)

## 1. Cola `Antifraude` (Parte P4 — Nata)

La clase `Antifraude` implementa una cola acotada de capacidad fija `CAPACIDAD = 8` siguiendo el patrón productor-consumidor con semáforos (Tema 6, Regla 3 del enunciado):
- `_huecos`: `Semaforo` propio (monitor), inicializado a `8`.
- `_elementos`: `std::counting_semaphore<8>`, inicializado a `0`.
- `_mutexCola`: `std::mutex` para exclusión mutua sobre `std::queue<int> _cola` (siempre mediante `std::lock_guard<std::mutex>`).
- Cierre ordenado: se encola el valor centinela `-1`; al desencolarlo, el hilo antifraude sale del bucle y termina.

### Tabla de predicados y sincronización (`Antifraude`)

| Operación | Espera mientras… | Quién avisa |
|---|---|---|
| `Antifraude::encolar(cuenta)` | No hay huecos libres (`_huecos == 0`, cola llena con 8 elementos) | `Antifraude::desencolar()` al llamar a `_huecos.release()` tras extraer un elemento |
| `Antifraude::desencolar()` | No hay elementos disponibles (`_elementos == 0`, cola vacía) | `Antifraude::encolar(cuenta)` al llamar a `_elementos.release()` tras insertar una cuenta (o `-1` en el cierre) |

> **Orden de adquisición:** tanto `encolar` como `desencolar` adquieren primero su semáforo (`_huecos` / `_elementos`) y **después** bloquean `_mutexCola`. Nunca se duerme manteniendo `_mutexCola` cogido, evitando así el interbloqueo entre productor y consumidor.

---

## 2. Monitor `Cuenta` — Retiradas e Ingresos (Parte P2 — Pouria)

### Variables privadas
- `saldo_`: entero largo con el saldo actual de la cuenta (inicia en 200 €).
- `m_`: `std::mutex` que protege el acceso a `saldo_`.
- `cv_`: `std::condition_variable` utilizada para bloquear hilos clientes que intentan retirar sin suficiente saldo y despertarlos cuando entra dinero.

### Tabla de predicados de `Cuenta`

| Operación | Espera mientras… | Quién avisa |
|---|---|---|
| `retirar(importe, timeout)` | `saldo_ < importe` (con límite de 20 ms) | `ingresar()` y `mover()` (en cuenta destino) mediante `cv_.notify_all()` |
| `ingresar(importe)` | No espera por condición (adquiere `std::lock_guard<std::mutex>`) | Avisa a los hilos en espera mediante `cv_.notify_all()` |
| `transferirA(destino, importe, ...)` | No espera por condición (en modo `Correcto` adquiere ambos cerrojos con `std::scoped_lock`) | Avisa a los hilos en espera de la cuenta destino con `destino.cv_.notify_all()` |
| `saldo()` | No espera por condición (adquiere `std::lock_guard<std::mutex>`) | No aplica |

### Competición (`competicion/Producto.cpp`) (Parte P2 — Pouria)
- Se divide el rango `[0, N_VALORES)` de forma balanceada entre los `hilos` asignados.
- Cada hilo calcula su subproducto local módulo `1 000 000 007` sin contención de cerrojos y al final se combinan los resultados parciales tras `join()`.

## P5 — Semáforo propio

### Descripción

El semáforo está implementado como un monitor que permite controlar cuántos hilos pueden acceder simultáneamente a un recurso compartido.

### Variables privadas

- `_valor`: número de permisos disponibles.
- `_m`: mutex que protege el contador de permisos.
- `_cv`: variable de condición que permite bloquear y despertar hilos.

### Tabla de predicados

| Operación | Espera mientras… | Quién avisa |
|---|---|---|
| `acquire()` | `_valor <= 0` | `release()` mediante `notify_one()` |
| `release()` | No espera por permisos. Adquiere el mutex. | Avisa a un hilo mediante `notify_one()` |
| `tryAcquireFor()` | `_valor <= 0` y no ha vencido el plazo | `release()` mediante `notify_one()` |

### Sincronización

Se utiliza `std::unique_lock` en `acquire()` y `tryAcquireFor()` porque la variable de condición necesita liberar temporalmente el mutex durante la espera.

En `release()` se utiliza `std::lock_guard` para proteger el incremento del contador.

Todos los bloqueos se gestionan mediante RAII, evitando llamadas manuales a `lock()` y `unlock()`.

### Invariante

El número de permisos disponibles nunca debe ser negativo, partiendo de un valor inicial válido.

### Pruebas realizadas

- Semáforo sin permisos.
- Devolución y adquisición de permisos.
- Bloqueo y desbloqueo entre hilos.
- Concurrencia con 12 hilos y 20 repeticiones por hilo.
- Límite de 3 hilos simultáneos.
- Comparación con `std::counting_semaphore`.
- Tiempo de espera máximo de 50 ms sin permisos.

### Aplicación en el banco

El semáforo propio se utiliza para controlar los huecos disponibles en la cola antifraude, cuya capacidad es de 8 elementos.

## P3: Quique -----> Auditor y nómina (`Banco`)

### Funcionamiento y sincronización

La clase `Banco` guarda el vector de cuentas (`0 ... N-1`), lleva el registro del total de ingresos y retiradas para poder comprobar los invariantes, y gestiona la ejecución de los hilos del auditor y de la nómina.

* **Pasada del auditor:** Cada `periodo_auditor` ms, el auditor va bloqueando todas las cuentas en orden ascendente (desde la `0` hasta la `N - 1`) usando RAII (`std::unique_lock`). Bloquearlas siempre en ese mismo orden evita interbloqueos con las transferencias de los clientes y garantiza que ninguna operación se quede a medias mientras se suman los saldos. Una vez tiene todas las cuentas bloqueadas, calcula el dinero total, comprueba el invariante contable, suma 1 a la métrica `"pasadas del auditor"` y libera todos los mutex.
* **Hilo de nómina:** Cada `30 ms` recorre las cuentas de la `0` a la `N - 1` de una en una. Para cada cuenta bloquea solo su mutex, espera `1 ms` simulando la operación, ingresa `10 €`, actualiza el acumulador global de ingresos y avisa en la variable de condición de esa cuenta por si algún cliente estaba bloqueado esperando saldo para retirar.
* **Cierre:** Cuando todos los clientes acaban sus operaciones, `main` marca la bandera de parada en `Banco` (protegida con mutex y variable de condición) y despierta a ambos hilos para que terminen su ejecución de forma ordenada antes de hacer la comprobación final de saldos.

### Tabla de predicados

| Clase / Hilo | Operación | Espera mientras... | Quién avisa |
| :--- | :--- | :--- | :--- |
| `Banco` (Auditor) | `pasadaAuditor()` | El `mutex` de alguna cuenta (`0 ... N-1`) esté ocupado por otro hilo al intentar adquirirlos en orden ascendente. | El cliente o el hilo de nómina que libera el `mutex` de esa cuenta al salir de su sección crítica. |
| `Banco` (Nómina) | `ingresarNomina(i, 10)` | El `mutex` de la cuenta `i` esté ocupado por un cliente o por el auditor. | El hilo que suelta el `mutex` de la cuenta `i` (y al terminar el ingreso, la nómina llama a `notify_all()` / `notify_one()` en la cuenta `i` para despertar retiradas pendientes). |
| `Banco` (Auditor / Nómina) | Espera entre ciclos | No haya pasado el tiempo del periodo (`periodo_auditor` ms o `30 ms`) y no se haya activado la bandera de cierre. | El timeout de `wait_for` al cumplirse el periodo, o `main` al cerrar el banco tras finalizar los clientes (`notify_all()`). |

### Invariantes

* **Cuadre total:** En cada pasada del auditor y al final del programa se comprueba que la suma de los saldos de todas las cuentas coincide con el dinero inicial más los ingresos menos las retiradas:
  $$\sum_{i=0}^{N-1} \text{saldo}_i = 200 \times N + \text{ingresos}_{\text{clientes}} + \text{ingresos}_{\text{nómina}} - \text{retiradas}$$
* **Saldos no negativos:** Durante la revisión del auditor se verifica que ninguna cuenta tenga saldo negativo.

### Métricas y esperas

* **Esperas:** Se registra el tiempo que tarda el auditor en conseguir bloquear todas las cuentas antes de iniciar su pasada (`auditor`).
* **Métricas:** Se incrementan `"pasadas del auditor"` en cada revisión completada y `"pasadas fallidas del auditor"` cuando se activa `--fallo inanicion` y el `try_lock` falla al encontrar alguna cuenta ocupada.
