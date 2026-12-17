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
| `resistive/` | `bridge_unbalanced.sim2` | Puente de Wheatstone desequilibrado (10 V; 1k/2k/3k/4k y 5k en el puente) | B = 7,411765 V, C = 6,823529 V ± ~7 nV |
| `resistive/` | `r2r_dac_4bit_code1011.sim2` | DAC R-2R de 4 bits (10k/20k), código 1011 | salida 5·11/16 = 3,4375 V exactos y los 3 nodos intermedios, ± ~4 nV |
| `resistive/` | `two_sources.sim2` | Dos fuentes (12 V y 5 V), valores E-series: superposición | N1 = 7,857650 V, N2 = 5,175400 V ± ~6 nV |
| `resistive/` | `wide_range_10R_1M.sim2` | Rango 10 Ω a 1 MΩ (condicionamiento de la LU sin pivotaje) | 3 nodos, de 10 V a 1e-4 V, ± 10 nV |
| `resistive/` | `closed_switch_5V.sim2` | Rail 5 V → interruptor cerrado → AnalogTest | 5 V ± 1 µV, sin diagnóstico (descarta falsos positivos con interruptores) |
| `invalid/` | `floating_node.sim2` | Nodo sin admitancia (2 resistencias colgando) | diagnóstico de circuito → PASA |
| `invalid/` | `floating_loop_singular.sim2` | Lazo de 2 nodos sin referencia: matriz singular | diagnóstico → PASA |
| `invalid/` | `open_switch_dangling.sim2` | Rail → interruptor abierto → nodo colgando | diagnóstico → PASA |
| `invalid/` | `current_source_open.sim2` | Fuente de corriente de 1 mA en circuito abierto | diagnóstico → PASA |
| `invalid/` | `source_conflict_5V_3V.sim2` | Fuentes de 5 V y 3 V unidas (el motor da 4 V) | diagnóstico → PASA |
| `resistive/` | `equal_sources_tied.sim2` | Dos rails de 5 V unidos y dos masas unidas, 1 kΩ | 5 V ± 1 µV, sin diagnóstico (falso positivo descartado) |
| `digital/` | `and2_truth_ok.sim2` | TestUnit recorre las 4 combinaciones de una AND de 2 entradas; tabla `0,0,0,1` | PASA |
| `negative/` | `and2_truth_wrong.sim2` | La misma AND con la tabla incorrecta `0,0,0,0` | FALLA |
| `negative/` | `no_test_units.sim2` | Circuito sin unidades de prueba | FALLA ("no test units") |
| `negative/` | `divider_wrong_expected.sim2` | Divisor esperando 2,6 V | FALLA |
| `negative/` | `floating_node_undeclared.sim2` | Nodo flotante sin `ExpectError` | FALLA: diagnóstico inesperado |
| `meters/` | `ammeter_10V_1k.sim2` | Rail 10 V → 1 kΩ → amperímetro → masa; salida del medidor a 300 ms | 9,99999999 mA (incluye 1 µΩ del amperímetro) ± 1e-9 relativo |
| `meters/` | `ammeter_10V_1k_reversed.sim2` | Igual con el amperímetro girado | −9,99999999 mA: signo positivo de lPin a rPin |
| `meters/` | `voltmeter_divider_1k_3k.sim2` | Divisor 10 V con 1 kΩ / 3 kΩ; voltímetro sobre los 3 kΩ | 7,4994375 V: incluye la carga de 10 MΩ del voltímetro (sin carga, 7,5 V) |
| `digital/` | `clock_10kHz.sim2` | Reloj de 10 kHz muestreado 1 µs antes y después de flancos cerca de 10 ms | 0/5 V: frecuencia a 1e-4 y ciclo del 50 % |
| `digital/` | `wavegen_square_10kHz_duty25.sim2` | Generador cuadrado de 10 kHz, duty 25 % | Alto solo de 75 a 100 µs de cada periodo |
| `digital/` | `dff_divider_10kHz.sim2` | Biestable D con D ← /Q y reset RC al encender | Q cambia en cada flanco de subida: divide por 2 |
| `digital/` | `bincounter_4bit_10kHz.sim2` | Contador binario de 4 bits | Valor = flancos de subida mod 16, los 4 bits antes y después del flanco 101 |
| `events/` | `dac_1us_delay_high_phase.sim2` | Reloj 1 MHz (bajo los primeros 500 ns) → DAC de 1 bit con retardo 1 µs; medida a 1000,7 µs = entrada de 999,7 µs | 5 V ± 1 µV, sin descartes |
| `events/` | `dac_1us_delay_low_phase.sim2` | Igual, medida a 1000,2 µs = entrada de 999,2 µs | 0 V ± 1 µV, sin descartes (upstream daba 5 V) |
| `events/` | `dac_10ns_delay_no_drops.sim2` | Igual con retardo 10 ns; medida a 1000,2 µs | 0 V ± 1 µV, sin descartes |
| `events/` | `mux_analog_100MHz_drops.sim2` | Reloj 100 MHz en la dirección de un mux analógico (retardo fijo 10 ns); se mide el Rail de 5 V | 5 V ± 1 µV y descartes declarados (1000 en 10 µs). La tensión no depende del mux: la prueba vigila el contador |
| `analog/` | `lm555_monostable_high_1096us.sim2` | 555 monoestable, 10 kΩ y 100 nF, disparo al encender; salida a 1096 µs | 3,7 V ± 1 µV (aún en alto) |
| `analog/` | `lm555_monostable_low_1103us.sim2` | Igual, salida a 1103 µs | 0 V ± 1 µV (ya en bajo) |
| `events/` | `lm555_reset_1MHz_before_delay.sim2` | 555 con Trigger a masa y Reset desde reloj de 1 MHz; salida 8 ns tras el flanco de bajada de 1000 µs | 3,7 V ± 1 µV, sin descartes |
| `events/` | `lm555_reset_1MHz_after_delay.sim2` | Igual, 12 ns tras el flanco | 0 V ± 1 µV: retardo de propagación de 10 ns |
| `events/` | `lm555_reset_100MHz_rejected.sim2` | Igual con reloj de 100 MHz (semiperiodos de 5 ns) | 3,7 V ± 1 µV y descartes declarados: pulsos más cortos que el retardo rechazados |
| `negative/` | `mux_drops_undeclared.sim2` | `mux_analog_100MHz_drops` sin `ExpectDropped` | FALLA: descartes inesperados |
| `negative/` | `bridge_off_by_5uV.sim2` | Puente con B esperado +5 µV (tolerancia ~7 nV) | FALLA |

Cada carpeta que no sea `negative/` ni `known_defects/` debe salir con 0. Cada circuito de
`negative/` y de `known_defects/` se ejecuta por separado y debe salir con 1. Un
`known_defects/` que empiece a pasar hace fallar el script: es la señal para pasarlo a su
suite. Los controles negativos garantizan que el harness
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

## Redes resistivas y Kirchhoff
Los circuitos de `resistive/` (salvo `closed_switch_5V.sim2` y `equal_sources_tied.sim2`, escritos a mano) y
`negative/bridge_off_by_5uV.sim2` se **generan** con
`python3 tests/tools/gen_resistive.py`; los `lm555_*` con
`python3 -I tests/tools/gen_lm555.py`; `meters/` con `gen_meters.py` y los secuenciales de
`digital/` con `gen_digital.py` (misma carpeta). No se editan a mano.
- **Referencia exacta:** análisis nodal con aritmética racional (`fractions`). La salida
  del generador lista, por nodo, la tensión, la desviación por parásitos, la tolerancia y la
  cota de KCL.
- **Tolerancia** = max(1e-9·|V| + 1 pV, 10 × desviación por parásitos). El suelo es
  relativo: el anterior, fijo en 1 µV, equivalía a un 1 % en los nodos de 0,1 mV. Los parásitos modelados son
  los del motor en el peor caso: resistencia serie de la fuente (IoPin source) ≤ 1e-7 Ω y
  salida del Ground a `cero_doub` = 1e-9 V. Comprobado: en `wide_range` N2 y N3 miden
  +1,0e-9 V sobre la solución ideal, justo el desfase de la masa.
- **KVL:** se cumple por construcción en análisis nodal (un potencial por nodo; la suma de
  caídas en cualquier malla es idénticamente cero). No necesita prueba propia.
- **KCL:** es la ecuación que resuelve el solver. El generador comprueba que la referencia
  cumple KCL de forma exacta (residuo 0), y si cada tensión coincide en ±tol, el residuo de
  corriente en cada nodo queda acotado por tol·ΣG del nodo: entre 5e-13 A y 1,1e-9 A.
- **Sabotaje verificado:** admitancia ×(1+1e-6) solo en resistencias > 2 kΩ
  (`eResistor::setResistance`) → fallan 4 de 13 tensiones. Con el suelo anterior de
  1 µV, un error de 1e-5 en la matriz se escapaba en los nodos de 0,1 mV.

## Medidores y digital secuencial
- **Medidores:** amperímetro y voltímetro calculan la lectura en el hilo de la GUI
  (`updateStep`, cada 50 ms) y la ponen en su pin de salida; por eso se leen a 300 ms.
  Una máquina muy lenta podría no haber refrescado aún (anotado como `shortcut:` en el
  generador). Sabotaje: lectura del amperímetro ×1,000001 → falla `meters/`.
- **Biestables:** `FlipFlopBase::stamp()` arranca con un estado **aleatorio**
  (`std::rand()`, sin semilla: depende de cuántas veces se haya llamado antes en el
  proceso). La prueba usa un reset RC al encender, como un circuito real; pasa con el
  estado inicial forzado a 0 y a 1. Sabotaje: D invertida → falla.
- **Reloj:** un error del 0,01 % en el periodo (1 µs a 10 ms) hace fallar `digital/` y
  `events/`.

## Simulación inválida
El motor marca `Simulator::circuitError()` cuando la tensión de un nodo queda
**indeterminada** (se le asigna un valor de relleno, 0 V) o **sobredeterminada**:
- nodo aislado sin ninguna conexión de admitancia (`CircMatrix::analyze`);
- pivote nulo o casi nulo en la LU, |pivote| ≤ 1e-12·|diagonal original|
  (`CircMatrix::luSolve`): grupo flotante o nodo colgado tras un interruptor abierto;
- dos o más fuentes ideales en el mismo nodo con tensiones distintas en más de 1 µV
  (`eNode::checkSources`, en cada `stampMatrix`). Fuente ideal = conexión a la masa
  interna con admitancia ≥ 1e6 S (≤ 1 µΩ); su tensión es corriente Norton / admitancia.
  Cubre Rail, Ground, fuentes fijas y salidas IoPin (puertas, pines de MCU en salida).

Los cálculos no cambian (los valores medidos son idénticos bit a bit a los de antes); solo
se añade el diagnóstico, que también muestra el aviso existente "Probably Circuit Error"
(desde 2026-12-16 «Circuit Error», en rojo y fijo en la barra de estado hasta detener la simulación).
- `AnalogTest` con `ExpectError="true"` pasa solo si el circuito produce el diagnóstico.
  El valor medido se trata como relleno y se ignora.
- **Todo circuito del lote** falla si produce un diagnóstico que no ha declarado, o si
  declara uno que no se produce. Así, cualquier circuito válido de la suite vigila también
  que no aparezcan datos inventados.
- **Sabotaje verificado:** desactivar la comprobación de `luSolve` hace fallar
  `invalid/`; desactivar la de `analyze` hace fallar `invalid/` y el control
  `negative/floating_node_undeclared`; desactivar `checkSources` hace fallar
  `invalid/source_conflict_5V_3V`.
- **Límites de `checkSources`:** el umbral de 1e6 S es un criterio de diagnóstico, no del
  modelo: una fuente con resistencia interna > 1 µΩ no cuenta como ideal. Dos salidas
  digitales unidas en estados distintos se marcan (es un cortocircuito real). Las
  fuentes conectadas a través de un componente (no en el mismo nodo) no se comparan.

## Eventos descartados
Cada elemento admite un solo evento pendiente. `Simulator::addEventAt()` ignora un
`addEvent()` si el elemento ya tiene uno; ahora lo cuenta en `Simulator::droppedEvents()`
(se reinicia al arrancar; al parar se imprime en el log si no es cero). No se cambia el
comportamiento.
- **No siempre es un error.** Algunos modelos usan el descarte para agrupar cambios: al
  ejecutarse leen el valor más reciente. Pero si la entrada cambia más rápido que el
  retardo, muestrean siempre la misma fase y **pierden transiciones**. Por eso no activa
  `circuitError()`.
- **DAC (corregido en este árbol):** con reloj de 1 MHz y retardo de 1 µs, upstream dejaba
  la salida fija en 5 V. Ahora usa la cola de salidas de `IoComponent` (como las puertas):
  cada cambio se aplica exactamente un retardo después y no descarta eventos.
- **555 (auditado, sin cambios):** mismo patrón con retardo fijo de 10 ns, pero el estado
  lógico se actualiza al instante y el evento aplica el último. Efecto: un pulso más corto
  que 10 ns se rechaza y un cambio puede salir hasta 10 ns antes de tiempo. Equivale a un
  retardo inercial y no afecta al uso normal: el monoestable y el reset a 1 MHz no
  descartan eventos. Ancho del monoestable: teoría 1099,5 µs (incluye los 10 MΩ que el
  modelo deja en Descarga); el motor conmuta entre 1100 y 1101 µs por el paso reactivo de
  1 µs. Ventana de prueba ± 3,5 µs. Sabotajes detectados: retardo de 20 ns y umbral de
  0,6·Vcc.
- **Mux analógico:** mismo patrón con retardo fijo de 10 ns; descarta con direcciones de
  más de 50 MHz. No corregido (fuera del uso realista del modelo).
- `AnalogTest` con `ExpectDropped="true"` declara que el circuito descarta eventos; la
  tensión se sigue comprobando. **Todo circuito del lote** falla si descarta eventos sin
  declararlo, o si los declara y no ocurren.
- Los diagnósticos (`circuitError()` y descartes) se toman en el instante de la medida
  (hilo del solver), porque la simulación sigue corriendo hasta que la GUI informa. Los
  circuitos que solo tienen `TestUnit` usan el valor del momento del informe.
- Las puertas lógicas (`IoComponent`) usan una cola de salidas e `IoPin` cancela antes de
  reprogramar: no descartan eventos. Sin auditar: modelos de
  `components/micro`.
- **Sabotaje verificado:** quitar el incremento del contador hace fallar
  `events/mux_analog_100MHz_drops`; volver al DAC de upstream hace fallar
  `dac_1us_delay_high_phase` (descartes no declarados) y `dac_1us_delay_low_phase` (5 V).
- `known_defects/` queda vacía; el script la sigue admitiendo.
- **Falsos positivos posibles:** cualquier nodo con tensión realmente indefinida (p. ej. un
  cable que solo cuelga de un interruptor abierto) muestra el aviso. Con interruptores
  cerrados, o abiertos pero con otra referencia (LED, entrada IoPin), no aparece. Los
  circuitos MCU no están cubiertos por la suite.

## Persistencia
- **Cada circuito del lote se guarda y se reabre antes de ejecutarse:** BatchTest lo
  guarda en una carpeta temporal con el `Circuit::saveString` real, lo reabre, exige que
  `circuitToString()` no cambie y ejecuta la prueba sobre la copia. Toda la suite comprueba
  así que guardar y reabrir conserva componentes, conexiones y propiedades.
- **Hallazgo:** upstream guardaba las propiedades numéricas con 6 cifras significativas
  (`NumProp::getStr`, `QString::number` por defecto): 3,161522 V pasaba a 3,16152 V y
  1000,008 µs a 1000,01 µs. Ahora se escriben con 15 cifras; los valores cortos quedan
  igual (`1 kΩ`). Sabotaje: volver a 6 cifras hace fallar `analog/`, `events/`, `meters/` y
  `resistive/`.
- **Guardado atómico:** circuitos (y su copia de seguridad), paquetes de subcircuito y
  código del editor usan `QSaveFile`: se escribe un temporal y solo sustituye al original
  si toda la escritura fue bien. Si la carpeta no admite crear archivos se escribe en el
  sitio como antes (`setDirectWriteFallback`), sin atomicidad.
- `persist_disk_full` (en el script): la carpeta temporal está en un tmpfs lleno; el
  guardado debe fallar con "save failed". Con el código de upstream el guardado se daba por
  bueno y el fallo aparecía después, de forma engañosa. En modo lote el error va al log en
  vez de abrir un diálogo modal, que colgaba la ejecución `-nogui`.
- Limitación: rutas relativas a archivos externos (firmware, subcircuitos) cambian al
  guardar en otra carpeta; la suite no tiene circuitos con archivos externos.

## Comparación con ngspice

`tests/tools/spice_compare.py` convierte los circuitos hechos solo de Rail, Ground,
Resistor, Capacitor y Node en una netlist SPICE, los ejecuta con `ngspice -b` y compara cada
AnalogTest con su valor esperado y su tolerancia. Comprueba los valores de referencia con un
simulador independiente; no ejecuta el motor. Necesita el paquete `ngspice` (Debian 13: 44.2).

```bash
python3 tests/tools/spice_compare.py tests/circuits/analog tests/circuits/resistive tests/circuits/negative
```

Resultado (2026-12-17, ngspice 44.2): 9 coinciden, 0 fallos. Los circuitos resistivos
coinciden con diferencias de hasta ~5e-12 V; el RC de 1 ms da 3,16060304 V (37 nV sobre el
valor esperado, error de integración de ngspice con paso de 1 µs). `negative/` debe
discrepar y discrepa. El RC de «caracterización del motor» se informa aparte: el motor da
3,161522 V, 0,92 mV por encima de ngspice. Se omiten, sin contarlos como aprobados, los
circuitos con otros componentes, los inválidos a propósito (`ExpectError`) y los que tienen
una sonda sin camino hasta masa (ngspice les daría 0 V por `gmin`, el motor da un error).

Detalles de la conversión: el condensador lleva su resistencia serie de 1 µΩ por defecto y
arranca descargado (`uic`); dos fuentes iguales en paralelo se fusionan (SPICE no admite el
lazo); los valores se imprimen con 15 cifras y el transitorio termina en el instante de cada
sonda, porque `.meas` redondea su resultado a 7 cifras.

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
