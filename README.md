# Bolsa de palabras con C++ y MPI

Proyecto final sencillo de **Cómputo Paralelo y en la Nube**. Cada fila es un libro,
cada columna una palabra y cada celda su frecuencia entera. C++ realiza todo el
procesamiento de vocabulario y conteo; Python descarga los textos y genera el PDF.
Se ejecuta en una sola computadora con un sistema de archivos compartido entre procesos.

## Instalación y ejecución

Requisitos: compilador C++17, una implementación MPI (por ejemplo Open MPI) con
`mpic++` y `mpirun` disponibles en PATH, Python 3.9 o posterior, ReportLab e Internet.
No hay rutas de MPI específicas codificadas. Ejemplos habituales de instalación:

- macOS con Homebrew: `brew install open-mpi python`.
- Ubuntu/Debian: `sudo apt install build-essential openmpi-bin libopenmpi-dev python3 python3-venv`.
- Windows: usar WSL con Ubuntu y los comandos anteriores dentro de WSL.

Desde la carpeta del proyecto:

```bash
python3 -m venv .venv
source .venv/bin/activate
python3 -m pip install -r requirements.txt
chmod +x run.sh
./run.sh 4
```

`4` es **q**, el número de procesos. El script compila, ejecuta
`mpirun -np 4 ./bolsa_palabras` y genera el PDF. Sin argumento usa 4.
Se puede ejecutar con `./run.sh 1`, `./run.sh 2` o `./run.sh 6`.
Cada ejecución vuelve a descargar una vez cada URL desde el proceso 0 y reemplaza
los resultados anteriores. No ejecutar dos instancias simultáneas en esta carpeta.
Si el equipo no ofrece suficientes slots MPI, usar menos procesos. Para demostrar
q > k se puede usar `mpirun --oversubscribe -np 8 ./bolsa_palabras` con Open MPI;
la sobresuscripción puede perjudicar los tiempos y no se activa por defecto.

También se puede ejecutar manualmente, siempre desde la raíz del proyecto:

```bash
mpic++ -std=c++17 -O2 -Wall -Wextra -pedantic src/main.cpp -o bolsa_palabras
mpirun -np 4 ./bolsa_palabras
python3 scripts/generar_reporte.py
```

El ejecutable MPI invoca el descargador: **no hace falta descargar por separado**.
Para seleccionar otro intérprete: `PYTHON=/ruta/a/python3 ./run.sh 4`.
Ese intérprete debe tener ReportLab instalado. `run.sh` comprueba la dependencia
antes de empezar; si falta, muestra cómo instalarla.

## Archivos

- `src/main.cpp`: preparación del vocabulario, funciones serial y MPI, medición y CSV.
- `urls.txt`: seis títulos y URLs TXT individuales; define k.
- `scripts/descargar_libros.py`: valida respuestas, guarda `data/libro_0000.txt`, etc.
- `scripts/generar_reporte.py`: valida dimensiones del CSV y construye el PDF.
- `data/manifest.tsv`: títulos y rutas locales para C++.
- `data/fuentes.json`: fecha UTC, URL solicitada/final, HTTP, bytes y SHA-256.
- `resultados/matriz_bolsa_palabras.csv`: matriz **completa**, sin truncar.
- `resultados/resumen.csv`: k, vocabulario, q, tiempos en segundos, speedup y coincidencia.
- `resultados/reporte_resultados.pdf`: métricas, muestra de hasta 10 x 10 y fuentes.
- `FUENTES.md`: fuentes y verificación de las seis obras de ejemplo.
- `VERIFICACION.md`: comprobaciones realizadas durante la entrega.

## Cómo cambiar los libros

Editar `urls.txt` con una entrada por línea: `titulo<TAB>url`. Debe ser un tabulador
real, no espacios ni los caracteres literales `\\t`. No hay encabezado; se ignoran
líneas vacías. El número de entradas es k y no está limitado a seis.
Las URLs deben responder con texto plano HTTP(S). El título puede contener comas
y comillas (se escapan en CSV), pero no tabuladores ni saltos de línea.
Se admiten UTF-8 y, como alternativa, Windows-1252; se guardan los textos en UTF-8.

El descargador detecta errores HTTP, HTML, respuestas vacías/sin letras y algunos
formatos binarios. No puede reconocer automáticamente si cualquier URL nueva es
realmente el libro anunciado: al cambiar fuentes, verificar también su contenido.
Una URL repetida se descarga una sola vez y puede representar dos filas. No hay
reintentos ocultos ni dependencia del catálogo, API o servidor de Gutenberg.
Un error de descarga detiene MPI con `MPI_Abort`, sin presentar resultados antiguos
como actuales. Los archivos de texto que ya existan no se usan como caché.

## Algoritmo y explicación para clase

1. El proceso 0 descarga todos los libros. Una barrera impide que los demás lean
   antes de que termine. Cada proceso lee los mismos archivos completos en memoria.
2. Cada proceso recorre los textos para construir el mismo `std::map`. El mapa
   elimina duplicados y ordena alfabéticamente; después se asigna un índice a cada
   palabra. Es preparación redundante deliberada para evitar comunicaciones extra.
3. `contarSerial(...)`, llamada **solo en el proceso 0**, inicializa la matriz en
   cero y cuenta todos los libros de principio a fin, con `<chrono>`.
4. Una barrera sincroniza a todos. Se inicia `MPI_Wtime` y se llama
   `contarParaleloMPI(...)`: el rango r cuenta r, r+q, r+2q, etc.
5. Cada rango crea una matriz completa en cero. Solo modifica las filas asignadas.
   `MPI_Reduce(..., MPI_UNSIGNED_LONG_LONG, MPI_SUM, 0, ...)` suma las matrices.
   Una fila tiene un único dueño; sumar los ceros de los otros rangos no altera
   sus frecuencias. El resultado completo queda en el proceso 0.
6. Una barrera final y `MPI_Wtime` cierran la medición. El proceso 0 compara cada
   celda con la matriz serial, calcula `tiempo_serial / tiempo_paralelo` y escribe
   los resultados. Si hay una diferencia, escribe `coinciden=NO` y aborta sin
   entregar un CSV de matriz validado. Si el tiempo paralelo es cero, usa `N/D`.
7. Python verifica el encabezado, las dimensiones, los títulos y los conteos
   enteros no negativos del CSV antes de crear el PDF.

Ejemplo con k=6 y q=4: rango 0 procesa libros 0 y 4; rango 1 procesa 1 y 5;
rango 2 procesa 2; rango 3 procesa 3. Con q > k quedan rangos sin libros; sus
matrices son cero y aun así participan en todas las operaciones colectivas.

La matriz es un vector plano: `matriz[fila * numero_palabras + columna]`.
Las frecuencias usan `unsigned long long`. El tamaño debe caber en la RAM y el
número de celdas no debe superar `INT_MAX`, límite de `count` en el `MPI_Reduce`
básico usado aquí; se reporta un error si se excede.

## Qué es una palabra

Una secuencia de letras **ASCII** A-Z o a-z, normalizada a minúsculas. Todo lo demás
separa palabras: `Hello, HELLO 123 cat-dog` produce `hello=2, cat=1, dog=1`.
`don't` produce `don` y `t`. Una letra acentuada separa secuencias; no hay análisis
Unicode, lematización ni eliminación de palabras comunes. Esta decisión cumple
el alcance para libros en inglés y hace el resultado reproducible.

Se conserva íntegro el texto descargado, incluidos prólogos, índices y avisos.
Los textos de ejemplo provienen de OCR: sus errores también generan palabras y
pueden aparecer en las primeras columnas alfabéticas del PDF. No se corrigen
silenciosamente ni se sustituyen las primeras columnas por palabras más bonitas.

## Cómo interpretar los tiempos

Se compara **la fase de conteo de la matriz**, incluyendo recorrer/tokenizar los
textos en memoria, buscar columnas e inicializar matrices. El paralelo incluye
además la reducción MPI y una barrera final. No incluye descarga, lectura de
archivos, preparación del vocabulario, verificación, CSV ni PDF. Por tanto, el
speedup NO representa la aceleración del flujo completo de principio a fin.

La preparación lee todos los libros en cada rango y ocupa memoria redundante.
Los procesos distintos del 0 esperan mientras se realiza el conteo serial.
El paralelo se mide después del serial: caché, actividad del sistema y planificación
pueden afectar los resultados. Se hace **una medición por versión**, sin repetir
trabajo, escoger el mejor tiempo ni modificar artificialmente el speedup.

Con pocos libros, longitudes desiguales o demasiados procesos, la comunicación y
la competencia por CPU/memoria pueden reducir o anular la mejora. Si el speedup
es menor que 1.2, el resumen y PDF lo explican y recomiendan probar libros más
largos o menos procesos. No se garantiza una aceleración.
