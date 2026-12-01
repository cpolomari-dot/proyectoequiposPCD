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

## P5 — Manuel Alcantud

### Uso de inteligencia artificial

Durante el desarrollo de mi parte del proyecto he utilizado ChatGPT como herramienta de apoyo para resolver dudas, obtener propuestas de código y comprender mejor los conceptos de programación concurrente.

Principalmente, me ha ayudado con:

- La implementación de los métodos del semáforo.
- La preparación de las pruebas con varios hilos.
- La comprensión de los mutex y las variables de condición.
- Los comentarios y las explicaciones del código.
- La configuración del programa principal del banco.
- La utilización de Git y GitHub.

He incorporado el código de forma progresiva en Visual Studio, realizando las pruebas y subiendo los avances mediante mis propios commits.

El objetivo de utilizar esta herramienta ha sido facilitar el desarrollo de mi parte del proyecto y comprender el funcionamiento del código para poder explicarlo durante la defensa.


### Registro de ayuda recibida

**Miembro:** Manuel Alcantud (P5)
**Herramienta:** ChatGPT
**Fechas:** 23 y 24 de noviembre de 2026.

Durante el desarrollo he utilizado ChatGPT para obtener propuestas de implementación, resolver dudas y comprender el funcionamiento del código. He ido incorporando los cambios en Visual Studio y registrando los avances en mi rama personal `p5-manuel`.

### Relación de aportaciones y commits

| Trabajo realizado con apoyo de IA | Commit |
|---|---|
| Configuración de `.gitignore` | `6eb79c9` |
| Implementación de `acquire()` | `65c995d` |
| Implementación de `release()` | `1b8039b` |
| Implementación de `tryAcquireFor()` | `7f2993d` |
| Primera prueba del semáforo | `a578377` |
| Prueba de devolución de permisos | `132c339` |
| Prueba de bloqueo y desbloqueo | `3ab50c0` |
| Prueba de concurrencia con 10 hilos | `14b302f` |
| Configuración inicial del banco | `a7c4f68` |
| Configuración de las seis claves | `6f13888` |
| Adaptación a 12 hilos y 20 repeticiones | `80aa403` |
| Prueba con `counting_semaphore` | `ab0c8bd` |
| Documentación del monitor | `3889832` |
| Documentación del semáforo en README | `9461944` |

### Correcciones realizadas

Durante el desarrollo se ha adaptado la prueba inicial de concurrencia a los requisitos exactos del enunciado, pasando de 10 hilos a 12 e incorporando 20 repeticiones por hilo.

También se ha añadido la comparación con el semáforo estándar de C++.

Se intentó integrar el trabajo de los compañeros, pero apareció un conflicto en `caso/main.cpp`. Se canceló temporalmente la integración para conservar las aportaciones de cada integrante.

### Valoración personal

La inteligencia artificial me ha servido como apoyo durante la práctica, tanto para desarrollar el código como para comprenderlo. He trabajado de forma progresiva, incorporando los cambios y realizando los commits individualmente.

### Integración final de P5 - 24/11/2026

Se ha utilizado ChatGPT como apoyo para la integración del código, la resolución de errores y la preparación de las pruebas.

Se han incorporado las aportaciones de los compañeros y se ha comprobado que el proyecto compila correctamente, quedando pendientes algunas incidencias de funcionamiento del equipo.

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

### P3: Quique: auditor, nómina, invariantes y depuración de `Banco.h` / `Banco.cpp`

* **Fecha:** 2026-12-01
* **Autor / Rol:** Quique (P3 — Auditor, nómina, invariantes y análisis experimental)
* **Herramienta:** Asistente de IA (Gemini)
* **Resumen de prompts:** Consultas sobre dónde ubicar los métodos en `Banco.cpp` y `Banco.h`, comentarios explicativos del funcionamiento, plan de tareas pendientes (comprobación de invariantes, coordinación con P1/P2/P5 y documentación), propuesta de las firmas para `Banco.h` y la corrección de errores de compilación/referencia en `Banco.h` y `Banco.cpp`.
* **Aporte relevante de la respuesta:**
  * Orientación sobre la separación de responsabilidades entre `Banco.h` (declaraciones y atributos privados de sincronización/contadores), `Banco.cpp` (implementación de `auditor`, `nomina`, cierre ordenado e invariantes) y `main.cpp` (lanzamiento, `join()` y comprobación final).
  * Explicación detallada y comentada del ciclo de vida del auditor (espera con `wait_for`, orden de bloqueo de cuentas `0..N-1` y rama `--fallo inanicion` con `try_to_lock` y liberación RAII) y de la nómina (ingresos periódicos de `10` cada `30` ms con `1` ms por cuenta y cierre limpio mediante `condition_variable`).
  * Guía para estructurar la comprobación de invariantes (saldo no negativo y consistencia de la suma total frente a ingresos y retiradas) y alinear las llamadas con `Estadísticas`.
  * Identificación y corrección de los fallos detectados en la revisión y la compilación: cabeceras faltantes (`<vector>`, `<mutex>`, `<condition_variable>`, `<chrono>`, `<thread>`, `<string>`), `#pragma once`, duplicidades/llaves sobrantes, cierre de las llaves en `Banco.cpp`, coherencia de los nombres entre la declaración y la definición, y el diagnóstico de los métodos pendientes/distintos en `Cuenta` (`mutex`, lectura de saldo bloqueado e ingreso).
* **Qué incorporé / Qué descarté o adapté:**
  * **He incorporado** la estructura de métodos y atributos en `Banco.h` y `Banco.cpp`, la lógica de cierre con `mtx_estado_` y `cv_cierre_`, el registro de esperas/métricas/violaciones en `Estadísticas` y las correcciones sintácticas y de cabeceras.
  * **He adaptado** los nombres de los métodos de `Cuenta` y los parámetros/llamadas finales del constructor y `main.cpp` se ajustan a lo acordado con P1, P2 y P5 conforme avanzan las integraciones.
* **Ficheros y commits relacionados:** `caso/Banco.h`, `caso/Banco.cpp` (commits: `[hash_commit_1]`, `[hash_commit_2]`).
## Parte P1: Cuentas y transferencias (Carlos Polo Marí)

### Consulta 1: Reparto del trabajo entre las 5 personas
- **Miembro:** [Carlos]
- **Herramienta:** Claude (Anthropic)
- **Prompt:**
  > necesito que distrubuyas el trabajo sobre el problema de el banco somos 5 personas

  (adjunté el PDF del enunciado)

  > no des nada echo solo la estructura de trabajo de que debe hacer casda persona y cuando ya que abran cosas que conecten entre si y se necesitaran primero que otras
- **Respuesta obtenida:** Reparto de las 5 partes según el enunciado (cuentas y transferencias, retiradas, auditor y nómina, antifraude, Semaforo y modos de fallo), con las dependencias entre ellas (por ejemplo, "Semaforo" antes que "Antifraude") y un calendario por semanas. Sin código.
- **Qué se incorporó:**  el reparto que acordó el equipo y el orden de dependencias.
- **Qué se descartó o corrigió y por qué:** .
- **Ficheros y commits:** Ninguno (planificación).
  ### Consulta 2: Plan de mi parte 
- **Miembro:** [Carlos]
- **Herramienta:** Claude (Anthropic)
- **Prompt:**
  > necesito que me ayudes a organizar mi parte del proyecto te adjunto mis apuntes para que veas que hemos dado y como lo podemos hacer (no devuelvas codigo)

  (después adjunté el PDF de apuntes de los temas 1 a 8)
- **Respuesta obtenida:** propuso avanzar por pasos: "Cuenta", la transferencia, el hilo cliente y las pruebas. Con el PDF leyó los temas 4, 5, 7 y 8 y relacionó cada decisión de mi parte con un apartado (5.7, 5.8, 7.2, 8.5 y 8.6).
- **Qué se incorporó:** El orden de trabajo por pasos y las referencias a los apuntes para poder justificar las decisiones en la defensa.
- **Ficheros y commits:** Ninguno.
  ### Consulta 3: Qué queda por hacer y de quién depende
- **Miembro:** [Carlos]
- **Herramienta:** Claude (Anthropic)
- **Prompt:**
  > eso es todo lo que tengo que hacer o falta algo ?

  > lo que queda es solo testear el codigo?

  > quiero que de esto me digas de quien te hace faslta cada parte

  > dime de que parte es cada cosa

  > tengo que esperar a mis compañeros para poder seguir avanzando ?

  > ya esta que queda de codigo que pueda hgacer yo

  > que queda por hacer
- **Respuesta obtenida:** Listas de lo que me quedaba por hacer, de qué parte es cada fichero o método y qué depende de P2, P3, P4 y P5.
- **Qué se incorporó:** El orden en que se hicieron las tareas y que queda por hacer.
  ### Consulta 4: Errores de VS Code, CMake y depuración
- **Miembro:** [Carlos]
- **Herramienta:** Claude (Anthropic)
- **Prompt:**
  > sale este error al hacer debug

  > sigue saliendo el mismo error

  > falta inicializar cuenta

  > sale esto al guardar

  > sale esto ahora

  > si que esta

  > he cambiado el main de ejemplo por el mio esta bien ?

  > desde donde debo hacer debug?

  > pero desde la carpeta del main?

  > el debug lo debo hacer cuando estoy en main.cpp no?

  > donde

  > sale esto cual uso

  (con capturas de los errores)
- **Respuesta obtenida:** Diagnóstico del error C2789, del aviso "content is newer" al guardar, del error LNK2019 (VS Code compilaba solo el fichero abierto con "cl.exe" y no usaba el "CMakeLists.txt") y de la elección del compilador. Explicó cómo compilar y depurar con la extensión CMake Tools.
- **Qué se incorporó:** Compilar y depurar con CMake Tools, con el compilador "Visual Studio Community 2026 Release - amd64", y recuperar el "main.cpp" de ejemplo.
### Consulta 5: Git (rama propia, "gitignore" y merge)
- **Miembro:** [Carlos]
- **Herramienta:** Claude (Anthropic)
- **Prompt:**
  > he subido el build sin querer ayudame a borrarlo

  > me acabo de dar cuenta que he trabjado todo el rato desde el main y no me he echo una rama propia al ser mi parte la base de todo pasa algo ?

  > vale como puedo crear una rama ahora y cambiar todo ahi

  > lo que pasa es que mis compañeros ya han cargado codigo y hay cosas que no son mias

  > alguien externo puede borrar mi rama o solo la puedo tocar yo ?

  > necesito trarme a mi rama todo el trabajo dem mis compañeros

  > quiero traer el trabajo de mis compañeros a mi rama
- **Respuesta obtenida:** Pasos de git ("rm --cached", "switch -c", "fetch", "merge" y resolución de conflictos) y quién puede borrar una rama remota.
- **Qué se incorporó:**  mi rama propia y el merge con "origin/main".
