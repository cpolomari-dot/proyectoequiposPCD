# Registro de uso de herramientas de IA ("IA.md")

Registro de consultas realizadas con IA para el trabajo del Caso 3 (Banco).

## Parte P4: Antifraude (Nata)

### Consulta 1: Cómo funciona la clase Antifraude y cómo se cierra
- **Fecha:** 2026-11-23
- **Miembro:** Nata
- **Herramienta:** Antigravity
- **Prompt:**
  > Oye me ha tocado la parte de antifraude en el proyecto del banco (caso 3). ¿Me puedes explicar qué tiene que hacer exactamente esta clase y cómo se comunica con los clientes y con el cierre al mandar el -1?
- **Respuesta obtenida:** Explicación de la arquitectura del antifraude como un productor-consumidor acotado: los clientes que hagan transferencias >= 100 € meten la cuenta origen en la cola, el hilo antifraude las saca de una en una simulando el análisis (espera de 1 ms) y suma a las estadísticas. Para terminar, cuando acaban los clientes se encola el valor centinela "-1" y el hilo antifraude sale del bucle al leerlo.
- **Qué se incorporó:** La estructura de la clase ("encolar", "desencolar" y "bucleHilo") y la comprobación del "-1" para salir del bucle.
- **Qué se descartó o corrigió y por qué:** Tenía dudas de si tenía que mirar el saldo de la cuenta o bloquearla al analizar, pero lo quité porque en el enunciado pone que el antifraude no coge la cuenta ni bloquea ninguna operación.
- **Ficheros y commits:** "caso/Antifraude.h" y "caso/Antifraude.cpp" (commit "d95a730").

### Consulta 2: Orden de los semáforos y del mutex en la cola
- **Fecha:** 2026-11-23
- **Miembro:** Nata
- **Herramienta:** Antigravity
- **Prompt:**
  > Tengo que hacer la cola acotada de tamaño 8 usando el Semaforo propio para los huecos, un counting_semaphore para los elementos y un mutex para la cola. ¿En qué orden se hacen los acquire y release para que no se me quede colgado?
- **Respuesta obtenida:** Detalle del orden de sincronización: primero se adquiere el semáforo correspondiente ("_huecos.acquire()" al meter o "_elementos.acquire()" al sacar) para esperar a que haya espacio o dato, y justo después se protege el acceso a la "std::queue" con "std::lock_guard<std::mutex>". Si se cogiera el mutex antes del semáforo, el hilo se dormiría reteniendo el cerrojo y ningún otro hilo podría entrar para desbloquearlo (interbloqueo).
- **Qué se incorporó:** El orden de "acquire", "lock_guard" y "release" en "encolar()" y "desencolar()".
- **Qué se descartó o corrigió y por qué:** Al principio había dejado "ctx.vigilante.progreso()" dentro del bucle de antifraude (como venía en el código base), pero revisando el enunciado vimos que el progreso solo lo cuentan las operaciones de los clientes; si lo llamaba también antifraude podía tapar un interbloqueo de clientes, así que lo quité.
- **Ficheros y commits:** "caso/Antifraude.cpp" y la tabla de "Antifraude" en "DISENO.md" (commit "d95a730").

---

## Parte P2: Retiradas, Ingresos y Competición (Pouria)

### Consulta 1 — Sincronización de retiradas con espera temporal en variable de condición
- **Fecha:** 2026-11-24
- **Miembro:** Pouria (P2)
- **Herramienta:** Antigravity (Google Deepmind)
- **Prompt:**
  > *"En el caso 3 (Banco), tengo asignada la parte P2 (retiradas con espera de saldo de máx. 20 ms, ingresos que avisan y avisos en transferencias). ¿Cómo se debe estructurar el método retirar() en Cuenta utilizando std::condition_variable y std::unique_lock para respetar el límite de 20 ms y evitar despertares espurios?"*
- **Respuesta obtenida (resumen):** Uso de `cv_.wait_for` pasando como predicado lambda `[this, importe]() { return saldo_ >= importe; }`. Durante la espera se mide el tiempo transcurrido con `std::chrono::steady_clock` y se anota con `estadisticas->registrarEspera("cliente", duracion)`.
- **Qué se incorporó:** La implementación completa de `retirar()` en `caso/Cuenta.h` y `caso/Cuenta.cpp`, y su llamada en `caso/Banco.cpp` junto con `registrarRetirada(60)` cuando tiene éxito.
- **Qué se descartó o corrigió:** Se verificó no usar espera activa ni bucles con sleep manuales; todo se realiza con la variable de condición y RAII.
- **Ficheros y commits:** `caso/Cuenta.h`, `caso/Cuenta.cpp`, `caso/Banco.cpp`.

### Consulta 2 — Mecanismo de notificación desde ingresos y transferencias
- **Fecha:** 2026-11-24
- **Miembro:** Pouria (P2)
- **Herramienta:** Antigravity (Google Deepmind)
- **Prompt:**
  > *"¿Cómo deben coordinarse ingresar() y transferir() con retirar() para que los clientes esperando saldo sean avisados inmediatamente cuando llegue dinero?"*
- **Respuesta obtenida (resumen):** `ingresar()` y `transferir()`/`mover()` deben llamar a `cv_.notify_all()` sobre la cuenta receptora tras incrementar el saldo.
- **Qué se incorporó:** Notificación `cv_.notify_all()` en `Cuenta::ingresar` y conexión con `registrarIngreso(30)` en `Banco::cliente`.
- **Ficheros y commits:** `caso/Cuenta.cpp`, `caso/Banco.cpp`, `DISENO.md`.

### Consulta 3 — Paralelización eficiente de la función de competición
- **Fecha:** 2026-11-24
- **Miembro:** Pouria (P2)
- **Herramienta:** Antigravity (Google Deepmind)
- **Prompt:**
  > *"Tengo que implementar producto(int hilos) en competicion/Producto.cpp para calcular el producto módulo 1 000 000 007 de 2 000 000 valores llamando exactamente una vez a valor(i). ¿Cuál es la forma más rápida y conforme a las reglas usando std::thread?"*
- **Respuesta obtenida (resumen):** Dividir `[0, N_VALORES)` en `hilos` bloques contiguos, acumular localmente por hilo y multiplicar resultados tras `join()`.
- **Qué se incorporó:** Implementación de `competicion/Producto.cpp` verificada con `./competicion --comprobar`.
- **Ficheros y commits:** `competicion/Producto.cpp`, `DISENO.md`.
