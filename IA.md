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
