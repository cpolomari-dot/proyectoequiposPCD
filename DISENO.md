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

## Auditor y nómina (`Banco`)

### Diseño y sincronización

La clase `Banco` gestiona el conjunto de `N` cuentas (`0 ... N-1`), los contadores globales de ingresos y retiradas necesarios para verificar el invariante contable, y los hilos del **auditor** y de la **nómina**[cite: 16, 17].

* **Pasada del auditor (Regla 2):** Cada `periodo_auditor` ms, el auditor adquiere los mutex de todas las cuentas de forma secuencial y en orden ascendente (`0` hasta `N - 1`) mediante RAII (`std::unique_lock`)[cite: 1, 16, 17]. De este modo obtiene una foto consistente del sistema sin observar ninguna transferencia a medias y evita ciclos de espera con las operaciones de los clientes[cite: 17]. Mientras mantiene todas las cuentas bloqueadas, suma sus saldos, comprueba el invariante global e incrementa la métrica `"pasadas del auditor"`, liberando todos los cerrojos al finalizar sin modificar saldos ni bloquear nuevas peticiones tras soltarlos[cite: 16, 17].
* **Hilo de nómina:** Cada `30 ms`, recorre las cuentas de `0` a `N - 1` de una en una[cite: 16]. En cada iteración bloquea únicamente la cuenta `i` durante `1 ms`, ingresa `10 €`, actualiza el total acumulado de ingresos y notifica en la variable de condición de dicha cuenta por si algún cliente estaba esperando saldo para realizar una retirada[cite: 16, 17].
* **Cierre ordenado:** Cuando todos los hilos de cliente terminan su ejecución, `main` activa la bandera de finalización de `Banco` (protegida mediante sincronización adecuada) para que tanto el hilo del auditor como el de la nómina salgan de su bucle periódico y terminen antes de la comprobación final del invariante[cite: 17].

---

### Tabla de predicados

| Clase / Componente | Operación | Espera mientras... | Quién avisa |
| :--- | :--- | :--- | :--- |
| `Banco` (Auditor) | `pasadaAuditor()` | Exista algún `mutex` de las cuentas `0 ... N-1` ocupado por otro hilo (cliente o nómina) al adquirirlos en orden ascendente (`0` a `N-1`). | El hilo que libera el `mutex` de la cuenta correspondiente al salir de su sección crítica (`std::unique_lock`). |
| `Banco` (Nómina) | `ingresarNomina(i, 10)` | El `mutex` de la cuenta `i` esté ocupado por otro hilo (cliente o auditor). | El hilo que libera el `mutex` de la cuenta `i` al salir de su sección crítica (y la propia nómina llama a `notify_all()` / `notify_one()` sobre la variable de condición de la cuenta `i` tras ingresar los `10 €` para despertar retiradas en espera). |
| `Banco` (Auditor / Nómina) | Bucle periódico (`esperaPeriodo`) | No haya transcurrido el periodo (`periodo_auditor` ms o `30 ms`) **y** `!terminado`. | El temporizador (`wait_for`) o `main` al llamar a `cerrar()` / `detener()` tras terminar todos los clientes (`notify_all()`). |

---

### Invariantes comprobados

* **Cuadre contable global:** En cada pasada del auditor (y en la comprobación final de `main`), con todas las cuentas bloqueadas, se verifica que:
  $$\sum_{i=0}^{N-1} \text{saldo}_i = 200 \times N + \text{ingresos}_{\text{clientes}} + \text{ingresos}_{\text{nómina}} - \text{retiradas}$$[cite: 17]
* **No negatividad:** Ninguna cuenta presenta un saldo menor que `0 €` durante la inspección[cite: 17].

---

### Métricas y esperas registradas

* **Espera:** Tiempo que tarda el auditor en completar la adquisición de los `N` mutex para iniciar su pasada (`auditor`)[cite: 17].
* **Métricas:** `"pasadas del auditor"` (incrementada en `1` tras cada lectura completa) y `"pasadas fallidas del auditor"` (utilizada en el modo `--fallo inanicion` cuando `try_lock` encuentra una cuenta ocupada y aborta el intento)[cite: 17].
