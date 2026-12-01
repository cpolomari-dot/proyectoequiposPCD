## P5 — Predicción del experimento

Antes de realizar las pruebas, considero que el periodo del auditor afectará al número de comprobaciones realizadas y a la competencia por los mutex de las cuentas.

- **Periodo de 2 ms:** espero que el auditor intente realizar más comprobaciones y que exista mayor competencia por los recursos.
- **Periodo de 20 ms:** espero un comportamiento intermedio entre las comprobaciones del auditor y las operaciones de los clientes.
- **Periodo de 200 ms:** espero que se realicen menos comprobaciones y que el auditor interfiera menos en las operaciones.

Con el modo de fallo `inanicion`, el auditor intentará adquirir los mutex mediante `try_lock`. Si alguna cuenta está ocupada, abandonará la pasada y volverá a intentarlo después de 1 ms.

Mi predicción es que, cuando exista mucha competencia entre los clientes, aumentará el número de pasadas fallidas del auditor.

## Resultados de la integración

Se ejecutó `banco --periodo_auditor N` una vez por periodo con los demás parámetros por defecto.

| Periodo configurado | Pasadas del auditor | Invariantes |
|---:|---:|---|
| 2 ms | 28 | OK |
| 20 ms | 15 | OK |
| 200 ms | 9 | OK |

En estas ejecuciones, el número de pasadas descendió al aumentar el periodo. En una ejecución separada de `banco --fallo inanicion`, el auditor registró 163 intentos fallidos. Los recuentos pueden variar con la planificación de los hilos.

## P3: Quique ------> Experimento del auditor y nómina (`Banco`)

### Predicción (antes de ejecutar las pruebas)

Al variar `--periodo_auditor` entre `2`, `20` y `200` ms manteniendo el resto de parámetros por defecto, espero que el comportamiento del auditor cambie de la siguiente forma:

* Con `--periodo_auditor 2`, el auditor intentará revisar las cuentas con mucha frecuencia, por lo que hará más pasadas en total, pero también chocará más veces con los clientes y la nómina. Sin fallo, esperará más rato acumulado o más veces que con periodos largos; con `--fallo inanicion`, espero que se disparen las `"pasadas fallidas del auditor"` porque el `try_lock` encontrará cuentas ocupadas con facilidad.
* Con `--periodo_auditor 20`, espero un punto intermedio: un número moderado de pasadas completas y una contención razonable frente a las operaciones de los clientes.
* Con `--periodo_auditor 200`, el auditor despertará pocas veces, hará pocas pasadas y apenas molestará a los clientes ni a la nómina, y con `--fallo inanicion` debería tener menos intentos fallidos que con `2` ms al haber menos coincidencia en el tiempo.
* En cuanto a la nómina (cada `30 ms`), irá sumando `10 €` por cuenta de forma escalonada y avisando por si hay retiradas esperando saldo, sin que por sí sola rompa el cuadre total mientras se sume bien en el invariante.

### Resultados y análisis

*(Rellena aquí los datos reales de tus ejecuciones con `--periodo_auditor 2`, `20` y `200`, tanto sin fallo como con `--fallo inanicion` y `--estres 10`, anotando `"pasadas del auditor"`, `"pasadas fallidas del auditor"` y la espera del auditor.)*

* **Comparativa sin fallo vs. `--fallo inanicion`:** Explica aquí si los datos reales coinciden con la predicción y por qué con `try_lock` el auditor suelta lo que lleva cogido y reintenta `1 ms` después cuando alguna cuenta está ocupada, lo que puede hacer que acumule pasadas fallidas si coincide con clientes o con la nómina.
* **Variación entre ejecuciones:** Comenta brevemente por qué al repetir con `--estres 10` salen números distintos de pasadas hechas o fallidas según cómo reparta el planificador el tiempo entre hilos.
