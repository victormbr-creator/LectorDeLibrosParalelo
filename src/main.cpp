#include <mpi.h>
#include <chrono>
#include <climits>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

using Conteo = unsigned long long;
using Matriz = std::vector<Conteo>; // Matriz plana: fila * columnas + columna.
using Vocabulario = std::map<std::string, std::size_t>;
struct Libro { std::string titulo, texto; };

// Extrae una secuencia de letras ASCII y la convierte a minúsculas.
// Cualquier otro byte separa palabras, incluidos números y letras no ASCII.
// La misma función se usa al preparar el vocabulario y en ambos conteos.
bool siguientePalabra(const std::string& texto, std::size_t& pos, std::string& palabra) {
    palabra.clear();
    while (pos < texto.size()) {
        char c = texto[pos++];
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
        if (c >= 'a' && c <= 'z') palabra += c;
        else if (!palabra.empty()) return true;
    }
    return !palabra.empty();
}

std::vector<Libro> leerLibros() {
    std::ifstream lista("data/manifest.tsv");
    if (!lista) throw std::runtime_error("No se pudo abrir data/manifest.tsv");
    std::vector<Libro> libros;
    std::string linea;
    while (std::getline(lista, linea)) {
        auto tab = linea.find('\t');
        if (tab == std::string::npos) throw std::runtime_error("Manifiesto incorrecto");
        std::string ruta = linea.substr(tab + 1);
        std::ifstream archivo(ruta, std::ios::binary);
        if (!archivo) throw std::runtime_error("No se pudo abrir " + ruta);
        std::string texto((std::istreambuf_iterator<char>(archivo)), {});
        libros.push_back({linea.substr(0, tab), std::move(texto)});
    }
    if (libros.empty()) throw std::runtime_error("No hay libros");
    return libros;
}

Vocabulario prepararVocabulario(const std::vector<Libro>& libros) {
    Vocabulario vocabulario;
    for (const auto& libro : libros) {
        std::size_t pos = 0;
        std::string palabra;
        while (siguientePalabra(libro.texto, pos, palabra)) vocabulario.emplace(palabra, 0);
    }
    // std::map ordena alfabéticamente. Cada proceso lee los mismos archivos
    // y obtiene exactamente los mismos índices, sin depender del orden de inserción.
    std::size_t columna = 0;
    for (auto& entrada : vocabulario) entrada.second = columna++;
    return vocabulario;
}

void contarLibro(const Libro& libro, std::size_t fila, const Vocabulario& vocabulario,
                 Matriz& matriz) {
    std::size_t pos = 0;
    std::string palabra;
    while (siguientePalabra(libro.texto, pos, palabra)) {
        std::size_t columna = vocabulario.at(palabra);
        ++matriz[fila * vocabulario.size() + columna];
    }
}

// VERSIÓN SERIAL: solo la llama el proceso 0. Recorre TODOS los libros,
// uno después de otro, y conserva la matriz completa para verificar MPI.
Matriz contarSerial(const std::vector<Libro>& libros, const Vocabulario& vocabulario) {
    Matriz matriz(libros.size() * vocabulario.size(), 0);
    for (std::size_t fila = 0; fila < libros.size(); ++fila)
        contarLibro(libros[fila], fila, vocabulario, matriz);
    return matriz;
}

// ==================== VERSIÓN PARALELA CON MPI ====================
// IDEA CENTRAL: mpirun inicia q procesos que ejecutan este mismo programa.
// Cada proceso tiene su propia memoria: su variable "local" NO es compartida
// con los demás. El trabajo avanza concurrentemente entre procesos; dentro
// de cada proceso, los libros asignados se cuentan uno después de otro.
//
// Parámetros que recibe CADA proceso:
// - libros: vector con los k libros completos, en el orden del manifiesto de archivos locales.
// - vocabulario: mapa palabra -> columna; tiene las mismas columnas en todos.
// - rango: identificador de ESTE proceso (r), entre 0 y q-1.
// - procesos: cantidad TOTAL de procesos (q), indicada con mpirun -np q.
// "const ...&" permite consultar libros y vocabulario sin copiarlos al llamar
// a la función y sin modificarlos. Es una referencia dentro del propio proceso;
// NO convierte estos objetos en memoria compartida entre procesos MPI.
// La función devuelve una Matriz: completa en el proceso 0, vacía en los otros.
Matriz contarParaleloMPI(const std::vector<Libro>& libros, const Vocabulario& vocabulario,
                        int rango, int procesos) {
    // k filas por V columnas = k*V celdas. size_t es el tipo de los tamaños
    // e índices de los vectores. Por ejemplo: 6 libros * 100 palabras = 600 celdas.
    std::size_t celdas = libros.size() * vocabulario.size();

    // TODOS los procesos reservan una matriz del tamaño completo, llena de ceros.
    // Matriz es vector<Conteo>; Conteo es unsigned long long (frecuencia entera).
    // Aunque sea un vector, representa una tabla: posición = fila * V + columna.
    // Cada proceso cambiará únicamente las filas de los libros que le correspondan.
    Matriz local(celdas, 0);

    // "global" existe en cada proceso, pero inicialmente es un vector vacío.
    // El nombre no significa que la variable se comparta: será el resultado reunido.
    Matriz global;

    // Solo el proceso 0 reserva espacio para RECIBIR la matriz completa.
    // El proceso 0 es la raíz de la reducción y también cuenta sus propios libros.
    if (rango == 0) global.resize(celdas, 0);

    // AQUÍ SE REPARTE EL CONTEO: cada proceso ejecuta este bucle con SU rango.
    // - fila = rango: el primer libro asignado es el que tiene índice r.
    // - fila < libros.size(): continuar mientras el índice corresponda a un libro.
    // - fila += procesos: avanzar q posiciones, no una, para no repetir el trabajo.
    // Ejemplo k=6, q=4 (índices desde 0):
    //   rango 0 -> libros 0 y 4; rango 1 -> 1 y 5; rango 2 -> 2; rango 3 -> 3.
    // El "for" no crea procesos: ya los inició mpirun. Lo paralelo es que varios
    // procesos cuentan sus libros concurrentemente. Cada libro tiene un solo dueño.
    // Si rango >= k, no se entra al bucle y toda la matriz local permanece en cero.
    for (std::size_t fila = rango; fila < libros.size(); fila += procesos)
        // libros[fila]: texto a analizar; fila: renglón donde guardar los conteos;
        // vocabulario: permite buscar la columna de cada palabra;
        // local: matriz de ESTE proceso, que contarLibro recibe por referencia.
        // contarLibro recorre las palabras y aumenta local[fila * V + columna].
        // Es la única instrucción del bucle, por eso no necesita llaves.
        contarLibro(libros[fila], fila, vocabulario, local);

    // AQUÍ SE REÚNEN LOS RESULTADOS: todos los procesos deben llamar a Reduce,
    // incluso los que no recibieron libros. Es una operación colectiva.
    // Se suma cada posición del vector con la misma posición de los otros vectores.
    // Ejemplo: si la frecuencia de "cat" en el libro 2 la calculó el rango 2,
    // esa celda puede contener 0, 0, 7, 0 entre cuatro procesos; la suma da 7.
    // Las filas no asignadas siguen en cero, por eso NO se multiplican los conteos.
    MPI_Reduce(
        local.data(),                         // Envío: dirección del primer conteo local.
        rango == 0 ? global.data() : nullptr, // Recepción: buffer solo en 0; se ignora en los demás.
        static_cast<int>(celdas),             // Cantidad de elementos, NO de bytes. main comprueba INT_MAX.
        MPI_UNSIGNED_LONG_LONG,              // Tipo MPI que corresponde al tipo C++ Conteo.
        MPI_SUM,                             // Operación: sumar las frecuencias celda por celda.
        0,                                   // Raíz: rango que recibe el resultado (proceso 0).
        MPI_COMM_WORLD                       // Comunicador: grupo de todos los procesos de esta ejecución.
    );

    // Reduce entrega el resultado solo a la raíz; no lo difunde a todos.
    // Por eso main compara y guarda esta matriz únicamente cuando rango == 0.
    return global;
}

std::string escaparCSV(const std::string& texto) {
    std::string resultado = "\"";
    for (char c : texto) { if (c == '"') resultado += '"'; resultado += c; }
    return resultado + '"';
}

// Se cita el intérprete de forma segura al invocar el script desde C++.
std::string citarShell(const std::string& valor) {
    std::string salida = "'";
    for (char c : valor) salida += c == '\'' ? "'\\''" : std::string(1, c);
    return salida + "'";
}

void guardar(const std::vector<Libro>& libros, const Vocabulario& vocabulario,
             const Matriz& matriz, int procesos, double serial, double paralelo, bool iguales) {
    std::ofstream resumen("resultados/resumen.csv");
    resumen.exceptions(std::ios::failbit | std::ios::badbit);
    resumen << "libros,palabras_unicas,procesos,tiempo_serial,tiempo_paralelo,speedup,coinciden,observacion\n";
    const double speedup = paralelo > 0 ? serial / paralelo : 0;
    std::string nota = "Medición única; tiempos de conteo, sin lectura de archivos ni vocabulario.";
    if (paralelo <= 0) nota = "Tiempo paralelo igual a cero: speedup no definido.";
    else if (speedup < 1.2) nota += " Speedup menor que 1.2: comunicación, reparto desigual y competencia por CPU pueden dominar. Probar libros más largos o menos procesos.";
    if (!iguales) nota = "ERROR: las matrices serial y paralela no coinciden.";
    resumen << std::setprecision(17) << libros.size() << ',' << vocabulario.size() << ','
            << procesos << ',' << serial << ',' << paralelo << ',';
    if (paralelo > 0) resumen << speedup; else resumen << "N/D";
    resumen << ',' << (iguales ? "SI" : "NO") << ',' << escaparCSV(nota) << '\n';
    resumen.close();
    if (!iguales) throw std::runtime_error("Las matrices NO coinciden. No se genera el CSV de matriz.");
    std::ofstream csv("resultados/matriz_bolsa_palabras.csv");
    csv.exceptions(std::ios::failbit | std::ios::badbit);
    csv << "libro";
    for (const auto& entrada : vocabulario) csv << ',' << escaparCSV(entrada.first);
    csv << '\n';
    for (std::size_t fila = 0; fila < libros.size(); ++fila) {
        csv << escaparCSV(libros[fila].titulo);
        for (std::size_t col = 0; col < vocabulario.size(); ++col)
            csv << ',' << matriz[fila * vocabulario.size() + col];
        csv << '\n';
    }
    csv.close();
    std::cout << std::setprecision(9) << "Procesos: " << procesos
              << "\nTiempo serial (s): " << serial << "\nTiempo paralelo (s): " << paralelo
              << "\nSpeedup: ";
    if (paralelo > 0) std::cout << speedup; else std::cout << "N/D";
    std::cout << "\nMatrices coinciden: SI\n" << nota << '\n';
}

int main(int argc, char** argv) {
    // TODOS los procesos entran a main. MPI_Init prepara MPI en cada uno.
    // argc y argv son los argumentos del programa; & pasa sus direcciones a MPI.
    MPI_Init(&argc, &argv);

    // Variables privadas de cada proceso, cuyos valores se consultan a MPI abajo.
    // rango identifica quién soy; procesos indica cuántos somos en total.
    int rango = 0, procesos = 0;
    // MPI_COMM_WORLD agrupa todos los procesos. &rango permite que MPI escriba
    // el identificador de este proceso: con -np 4, los rangos son 0, 1, 2 y 3.
    MPI_Comm_rank(MPI_COMM_WORLD, &rango);
    // &procesos recibe q. Con -np 4, esta variable vale 4 en TODOS los rangos.
    MPI_Comm_size(MPI_COMM_WORLD, &procesos);
    try {
        // SOLO EL PROCESO 0 registra los TXT locales y prepara la salida. Los demás
        // saltan este bloque para no escribir simultáneamente el manifiesto.
        if (rango == 0) {
            std::filesystem::create_directories("resultados");
            // Eliminar solo productos anteriores para no confundirlos con esta ejecución.
            for (const auto& nombre : {"resumen.csv", "matriz_bolsa_palabras.csv", "reporte_resultados.pdf"})
                std::filesystem::remove(std::filesystem::path("resultados") / nombre);
            const char* python = std::getenv("PYTHON");
            std::string comando = citarShell(python ? python : "python3") + " scripts/preparar_libros.py";
            if (std::system(comando.c_str()) != 0) throw std::runtime_error("Falló la preparación de los TXT locales; ejecución cancelada.");
        }
        // TODOS llegan a esta barrera: quien llega antes espera a los demás.
        // Así nadie lee antes de que 0 termine de preparar el manifiesto. La barrera sincroniza;
        // no transmite los textos. Los archivos son accesibles desde la misma PC.
        MPI_Barrier(MPI_COMM_WORLD);
        // Cada proceso carga su propia copia de los textos desde los archivos.
        auto libros = leerLibros();
        // Cada proceso prepara el mismo mapa alfabético. Es trabajo redundante
        // previo a la medición; no es el conteo distribuido que queremos comparar.
        auto vocabulario = prepararVocabulario(libros);
        if (vocabulario.empty()) throw std::runtime_error("Vocabulario vacío");
        // MPI_Reduce básico usa un count de tipo int. Rechazar tamaños fuera de rango.
        if (libros.size() > static_cast<std::size_t>(INT_MAX) / vocabulario.size())
            throw std::runtime_error("Matriz demasiado grande para MPI_Reduce con count int");
        // La referencia serial solo se llena en 0; en los demás queda vacía.
        Matriz serial;
        double tiempoSerial = 0;
        // SECCIÓN SERIAL: solo 0 recorre TODOS los libros. Los otros procesos
        // omiten este bloque y esperan en la barrera que aparece a continuación.
        if (rango == 0) {
            auto inicio = std::chrono::steady_clock::now();
            serial = contarSerial(libros, vocabulario);
            tiempoSerial = std::chrono::duration<double>(std::chrono::steady_clock::now() - inicio).count();
        }
        // INICIO DE LA MEDICIÓN PARALELA: todos deben haber terminado la
        // preparación y 0 debe haber acabado el serial antes de continuar.
        // La barrera no garantiza que salgan en el mismo instante exacto.
        MPI_Barrier(MPI_COMM_WORLD);

        // MPI_Wtime devuelve segundos de un reloj local. Cada proceso guarda
        // su propio inicio. Esta barrera previa queda fuera del tiempo medido.
        double inicio = MPI_Wtime();

        // TODOS llaman a la función, cada uno con su rango distinto y el mismo q.
        // Aquí se inicializan matrices, se cuenta el subconjunto asignado y se reduce.
        // "auto" deduce el tipo Matriz: llena en 0, vacía en los otros procesos.
        auto paralelo = contarParaleloMPI(libros, vocabulario, rango, procesos);

        // TODOS esperan hasta que los demás hayan regresado de la función.
        // Reduce no sustituye una barrera general. Esta barrera final sí forma
        // parte del tiempo medido, junto con el conteo y la reducción.
        MPI_Barrier(MPI_COMM_WORLD);

        // Restar dos lecturas del MISMO reloj da una duración en segundos.
        // No restamos relojes de procesos distintos ni sumamos sus duraciones.
        // Se informa la duración del proceso 0, que incluye la espera final.
        double tiempoParalelo = MPI_Wtime() - inicio;

        // FIN DEL CONTEO PARALELO. Solo 0 tiene ambas matrices completas y
        // realiza la verificación y la escritura, ya fuera de los cronómetros.
        if (rango == 0) {
            bool iguales = serial.size() == paralelo.size();
            // Comparación explícita CELDA POR CELDA, fuera de los cronómetros.
            for (std::size_t i = 0; i < serial.size() && iguales; ++i) {
                if (serial[i] != paralelo[i]) {
                    iguales = false;
                    std::cerr << "Diferencia en fila " << i / vocabulario.size()
                              << ", columna " << i % vocabulario.size() << '\n';
                }
            }
            guardar(libros, vocabulario, paralelo, procesos, tiempoSerial, tiempoParalelo, iguales);
        }
        // TODOS los procesos finalizan MPI, no solo la raíz. A partir de aquí
        // el programa no debe realizar más comunicaciones MPI.
        MPI_Finalize();
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "ERROR en proceso " << rango << ": " << e.what() << '\n';
        // Si un proceso falla, terminar solo ese proceso podría dejar a otros
        // esperando en Barrier o Reduce. Abort solicita terminar el grupo completo;
        // 1 es el código de error. Es la salida de emergencia, no la salida normal.
        MPI_Abort(MPI_COMM_WORLD, 1);
        return 1;
    }
}
