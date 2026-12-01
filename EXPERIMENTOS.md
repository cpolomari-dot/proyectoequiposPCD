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