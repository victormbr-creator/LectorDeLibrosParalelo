# Bolsa de palabras con C++ y MPI

Proyecto final sencillo de **Cómputo Paralelo y en la Nube**. Cada fila es un libro,
cada columna una palabra y cada celda su frecuencia entera. C++ realiza todo el
procesamiento de vocabulario y conteo; Python descarga los textos y genera el PDF.
Se ejecuta en una sola computadora con un sistema de archivos compartido entre procesos.

## Guía rápida: libros y procesos se eligen por separado

**No necesitas modificar el código C++ para agregar libros ni para cambiar los procesos.**

| Qué quieres cambiar | Dónde se cambia | Ejemplo |
|---|---|---|
| Cantidad de libros (k) | Agrega o quita líneas en `urls.txt` | 8 entradas = 8 libros |
| Cantidad de procesos (q) | Número después de `./run.sh` | `./run.sh 4` = 4 procesos |

Por ejemplo: **para analizar 8 libros con 3 procesos**, deja 8 entradas en
`urls.txt` y ejecuta `./run.sh 3`. No se escribe el número de libros en el comando.
`./run.sh 8 3` es incorrecto: el script recibe un solo número, el de procesos.

## 1. Preparar y ejecutar el proyecto por primera vez

Todos los comandos se escriben en una **terminal**. En Windows, usa una terminal
de Ubuntu dentro de WSL; estos comandos no son para PowerShell ni CMD.
Se necesita Internet para descargar los libros en cada ejecución.

### A. Instalar las herramientas

Se requiere un compilador C++17, MPI (`mpic++` y `mpirun`), Python 3.9 o posterior
y Git si vas a clonar el repositorio. Usa solo el bloque de tu sistema:

**macOS, si ya tienes Homebrew instalado:**

```bash
brew install open-mpi python git
```

**Ubuntu/Debian o Ubuntu dentro de WSL:**

```bash
sudo apt update
sudo apt install build-essential openmpi-bin libopenmpi-dev python3 python3-venv git
```

Comprueba que los comandos estén disponibles:

```bash
mpic++ --version
mpirun --version
python3 --version
```

### B. Entrar a la carpeta correcta

**Si ya tienes la carpeta que se creó en este Mac**, entra directamente a ella:

```bash
cd ~/Desktop/proyecto_bolsa_palabras_mpi
```

**Si vas a descargar el proyecto en otra computadora**, ejecuta:

```bash
git clone https://github.com/victormbr-creator/LectorDeLibrosParalelo.git
cd LectorDeLibrosParalelo
```

Son dos alternativas: elige una. Desde ahora, ejecuta los comandos dentro de la
carpeta que contiene `run.sh`, `urls.txt` y `README.md`.

### C. Preparar Python una sola vez

```bash
python3 -m venv .venv
source .venv/bin/activate
python3 -m pip install -r requirements.txt
chmod +x run.sh
```

El entorno `.venv` guarda las dependencias de este proyecto. `requirements.txt`
instala ReportLab, que genera el PDF. Cada vez que abras una terminal nueva,
vuelve a entrar a la carpeta y ejecuta `source .venv/bin/activate`.
No necesitas crear el entorno ni instalar ReportLab otra vez.

### D. Ejecutar con los seis libros incluidos

```bash
./run.sh 4
```

Este comando hace todo lo siguiente:

1. Compila `src/main.cpp` y crea el ejecutable `bolsa_palabras`.
2. Inicia **4 procesos MPI**. El proceso 0 descarga los libros de `urls.txt` a `data/`.
3. Ejecuta el conteo serial y luego el paralelo; compara ambas matrices.
4. Imprime los tiempos, el speedup y si las matrices coinciden.
5. Guarda el CSV, el resumen y el PDF en `resultados/`.

Abre `resultados/reporte_resultados.pdf` para ver los resultados. La matriz
completa está en `resultados/matriz_bolsa_palabras.csv`; el PDF solo muestra
hasta 10 libros y 10 palabras.

**Cada ejecución vuelve a descargar los libros y reemplaza los resultados
anteriores.** Si quieres conservar una comparación entre distintas cantidades
de procesos, copia la carpeta `resultados/` con otro nombre antes de ejecutar de
nuevo. No ejecutes dos instancias simultáneamente en esta carpeta.

## 2. Agregar, reemplazar o quitar libros

La lista de libros es el archivo **`urls.txt`**, en la raíz del proyecto.
Cada línea no vacía representa un libro; no hay encabezado ni número máximo fijado en seis.

### Agregar un libro paso a paso

1. Consigue una URL **directa de texto plano** de un libro de dominio público,
   preferentemente en inglés. Usa una fuente individual, sin depender de Gutenberg.
   Abre el enlace y verifica que contiene el texto de la obra; un enlace a una
   ficha del libro, un PDF o un EPUB no sirve para este programa.
2. Abre `urls.txt` en un editor de texto, como VS Code.
3. Agrega una línea al final: escribe el título, pulsa **Tab** y pega la URL.
   El editor debe insertar un tabulador real, no varios espacios.
4. Guarda el archivo.
5. Vuelve a ejecutar, por ejemplo, `./run.sh 4`.

El formato es `titulo<TAB>url`: **no escribas literalmente `<TAB>`**.
Esta es una entrada real que ya viene incluida, como ejemplo del formato:

```text
Pride and Prejudice	https://archive.org/download/prideprejudiceno00austuoft/prideprejudiceno00austuoft_djvu.txt
```

Para agregar una obra distinta, usa su propio título y su propia URL. Copiar
otra vez esta misma entrada crea otra fila del mismo libro; no agrega una obra nueva.
Con las seis entradas originales más una nueva, el programa analizará **7 libros**.

### Si no sabes insertar el tabulador

Desde la carpeta del proyecto, puedes ejecutar este comando. Te pedirá el título
y la URL, e insertará el tabulador automáticamente al final de `urls.txt`:

```bash
python3 -c 'from pathlib import Path; p=Path("urls.txt"); titulo=input("Título del nuevo libro: ").strip(); url=input("URL directa del texto: ").strip(); assert titulo and url and "\t" not in titulo and "\t" not in url, "Título y URL son obligatorios y no deben contener tabs"; contenido=p.read_text(encoding="utf-8"); p.write_text(contenido.rstrip("\n") + "\n" + titulo + "\t" + url + "\n", encoding="utf-8")'
```

Este comando **solo agrega la entrada**; la descarga y la comprobación de la URL
ocurren al ejecutar `./run.sh 4` después. Si te equivocas, corrige o elimina la
línea en `urls.txt` antes de ejecutar.

### Reemplazar o quitar libros

- Para reemplazar uno, cambia su título y URL en la misma línea.
- Para quitar uno, elimina su línea completa.
- Para usar solo dos libros, deja solo dos entradas. Puedes seguir usando `./run.sh 4`,
  aunque en ese caso dos procesos quedarán sin libros que contar.

**No copies los libros manualmente a `data/` para agregarlos:** el programa toma
la lista de `urls.txt`, crea sus archivos y los vuelve a descargar en cada ejecución.
No necesitas modificar `main.cpp` ni indicar k en ningún otro lugar.

Los títulos pueden tener comas y comillas, pero no tabs ni saltos de línea.
Se admiten textos UTF-8 y, como alternativa, Windows-1252. El descargador rechaza
errores HTTP, HTML y algunos formatos binarios. Si falla un libro, cancela la
ejecución y muestra su título y URL: corrige esa entrada o elimínala y vuelve a
intentar. La validación no puede certificar que cualquier texto corresponda al
título indicado; por eso debes revisar el contenido al elegir una fuente nueva.

## 3. Elegir cuántos procesos usar

Cambia únicamente el número después de `./run.sh`:

| Comando | Procesos MPI | Libros que se analizan |
|---|---:|---|
| `./run.sh 1` | 1 | Todos los de `urls.txt` |
| `./run.sh 2` | 2 | Todos los de `urls.txt` |
| `./run.sh 4` | 4 | Todos los de `urls.txt` |
| `./run.sh 6` | 6 | Todos los de `urls.txt` |
| `./run.sh` | 4 por defecto | Todos los de `urls.txt` |

Elige **uno** de estos comandos para cada ejecución. El número debe ser un entero
positivo. Incluso con `./run.sh 1` se ejecutan ambas versiones: la serial y la
versión MPI con un solo proceso.

Un proceso es una instancia del programa que participa en el trabajo MPI. No
necesitas varias computadoras. El proceso 0 también cuenta libros en la fase paralela;
no es un proceso extra que debas sumar al número solicitado.

Con 6 libros y `./run.sh 4`, el reparto es:

| Proceso | Libros asignados (según su posición en `urls.txt`) |
|---|---|
| 0 | 1.º y 5.º |
| 1 | 2.º y 6.º |
| 2 | 3.º |
| 3 | 4.º |

La cantidad de procesos no tiene que coincidir con la de libros. Si pides más
procesos que libros, algunos no contarán ninguno. Más procesos no garantizan menor
tiempo: depende del equipo, del tamaño de los libros y del costo de comunicación.

Si MPI muestra un error de **slots insuficientes**, prueba con un número menor,
por ejemplo `./run.sh 2`. Para una demostración con Open MPI que permita más
procesos que los recursos asignados, consulta la ejecución manual de abajo.

## 4. Dónde modificar el código y cómo ejecutarlo manualmente

Para cambiar la lógica del programa, edita `src/main.cpp`:

- `siguientePalabra(...)`: define cómo se extrae y normaliza cada palabra.
- `prepararVocabulario(...)`: construye las columnas en orden alfabético.
- `contarSerial(...)`: cuenta todos los libros desde el proceso 0.
- `contarParaleloMPI(...)`: reparte los libros y reúne las matrices con `MPI_Reduce`.
- `main(...)`: coordina la descarga, los cronómetros y la comparación.

Después de guardar tus cambios, ejecuta `./run.sh 4`: el script **vuelve a compilar**
antes de ejecutar, por lo que no tienes que compilar aparte.

Si quieres mostrar cada paso por separado en clase, con el entorno Python activado
y desde la carpeta del proyecto:

```bash
# 1. Compilar el programa C++.
mpic++ -std=c++17 -O2 -Wall -Wextra -pedantic src/main.cpp -o bolsa_palabras

# 2. Ejecutar con 3 procesos. Cambia el 3 para elegir otra cantidad.
mpirun -np 3 ./bolsa_palabras

# 3. Generar el PDF, solo si la ejecución anterior terminó correctamente.
python3 scripts/generar_reporte.py
```

`-np 3` significa «iniciar 3 procesos». `mpirun -np 3 ./bolsa_palabras` incluye
la descarga, ambos conteos y los CSV; el último comando agrega el PDF.
El ejecutable invoca el descargador: no hace falta descargar por separado.

Opcionalmente, para demostrar 8 procesos con Open MPI aunque no haya suficientes
slots, después de compilar:

```bash
mpirun --oversubscribe -np 8 ./bolsa_palabras
python3 scripts/generar_reporte.py
```

La sobresuscripción puede empeorar los tiempos; `run.sh` no la activa por defecto.
Para elegir otro intérprete Python puedes usar
`PYTHON=/ruta/a/python3 ./run.sh 4`; ese intérprete debe tener ReportLab instalado.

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
