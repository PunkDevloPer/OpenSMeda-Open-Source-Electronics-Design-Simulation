# Circuitos de referencia

Circuitos escritos a mano para el modo por lotes de upstream (`simulide -test <carpeta>`).
Se ejecutan con:

```bash
tests/run_circuit_tests.sh
```

Devuelve 0 si todo cumple lo esperado. El script usa un `XDG_DATA_HOME` temporal, Qt
offscreen y, si `unshare -rn` está disponible, se ejecuta sin red.

| Carpeta | Fichero | Qué comprueba | Esperado |
|---|---|---|---|
| `analog/` | `divider_5V_2x1k.sim2` | Rail 5 V → 1 kΩ → nodo → 1 kΩ → masa; AnalogTest a 1 ms | 2,5 V ± 1 µV → PASA |
| `analog/` | `rc_1k_1uF_step5V.sim2` | Escalón de 5 V → 1 kΩ → 1 µF; AnalogTest a t = τ = 1 ms | 3,160603 V (analítico) ± 1,5 mV → PASA |
| `analog/` | `rc_1k_1uF_step5V_engine_characterization.sim2` | El mismo RC con el valor exacto del motor actual | 3,161522 V ± 1 µV → PASA |
| `digital/` | `and2_truth_ok.sim2` | TestUnit recorre las 4 combinaciones de una AND de 2 entradas; tabla `0,0,0,1` | PASA |
| `negative/` | `and2_truth_wrong.sim2` | La misma AND con la tabla incorrecta `0,0,0,0` | FALLA |
| `negative/` | `no_test_units.sim2` | Circuito sin unidades de prueba | FALLA ("no test units") |
| `negative/` | `divider_wrong_expected.sim2` | Divisor esperando 2,6 V | FALLA |

Cada carpeta que no sea `negative/` debe salir con 0. Cada circuito de `negative/` se
ejecuta por separado y debe salir con 1. Los controles negativos garantizan que el harness
sigue siendo capaz de informar de fallos.

## AnalogTest
Componente "Analog Test" (categoría Other), propiedades `TestTime` (s), `Expected` (V) y
`Tolerance` (V, absoluta). Solo actúa en modo `-test`.
- El pin de entrada es un `Pin` pasivo que no estampa admitancia: **no carga** el nodo.
- Lee a `TestTime + 1 ps`, porque los eventos de un instante se ejecutan antes de resolver la
  matriz en ese instante. Leer en `TestTime` daría la solución del paso anterior.
- Informa desde el hilo de la GUI (`updateStep`). Un NaN cuenta como fallo.

## Justificación de las tolerancias
- **Divisor:** el error del modelo procede de la impedancia interna de la fuente y de la
  masa (1e-7 Ω), ≈ 2,5e-10 V. Tolerancia de 1 µV: unas 4000 veces ese error, pero detecta
  una carga espuria de 1 GΩ en el nodo (≈ 1,25 µV).
- **RC analítico:** 5·(1−e⁻¹) = 3,160603 V. El motor usa Euler implícito con dt = 1 µs
  (`reaStep`), con un error de truncamiento de ≈ 0,92 mV. Tolerancia de 1,5 mV: cubre ese
  error y falla con un desfase de un paso hacia atrás (error de 2,76 mV).
- **RC de caracterización:** el motor aplica un paso completo del condensador ya en la
  primera resolución (t = 0), así que en t la tensión equivale a Euler implícito con
  `t/dt + 1` pasos: 5·(1 − 1,001⁻¹⁰⁰¹) = 3,1615220 V (medido: 3,16152196). Tolerancia de
  1 µV: cualquier cambio en el integrador, en el paso o en el orden de eventos la rompe.
  **Si un cambio del motor es intencionado, se actualiza este valor justificándolo, nunca
  ampliando la tolerancia.**

## Añadir una prueba
1. Monta el circuito en la GUI con una `TestUnit` (digital) o una `AnalogTest` (tensión
   con tolerancia justificada por el modelo), y guarda el `.sim2` en
   `tests/circuits/<suite>/`. El osciloscopio (`PlotBase`) solo compara contra una
   grabación de sí mismo: no sirve como referencia analítica.
2. Ejecuta `tests/run_circuit_tests.sh` y comprueba que la prueba **falla** si estropeas a
   propósito el valor esperado.

Límites: solo mide tensiones respecto a masa, en un único instante por unidad (se pueden
poner varias AnalogTest en un mismo circuito). Corrientes y diferencias de tensión, todavía
no.
