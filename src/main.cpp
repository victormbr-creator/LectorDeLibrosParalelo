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

// VERSIÓN PARALELA: todos los procesos llaman a esta función.
Matriz contarParaleloMPI(const std::vector<Libro>& libros, const Vocabulario& vocabulario,
                        int rango, int procesos) {
    std::size_t celdas = libros.size() * vocabulario.size();
    Matriz local(celdas, 0);
    Matriz global;
    if (rango == 0) global.resize(celdas, 0);
    // Reparto cíclico: r, r+q, r+2q... No se divide el texto de un libro.
    // Si q > k, algunos procesos no cuentan libros, pero participan en Reduce.
    for (std::size_t fila = rango; fila < libros.size(); fila += procesos)
        contarLibro(libros[fila], fila, vocabulario, local);
    // Las filas no asignadas permanecen en CERO. Cada fila tiene un solo dueño.
    // Por eso SUM de las matrices locales reconstruye los conteos globales
    // sin duplicar palabras. El resultado completo solo se recibe en el rango 0.
    MPI_Reduce(local.data(), rango == 0 ? global.data() : nullptr,
               static_cast<int>(celdas), MPI_UNSIGNED_LONG_LONG, MPI_SUM, 0, MPI_COMM_WORLD);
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
    std::string nota = "Medición única; tiempos de conteo, sin descarga ni vocabulario.";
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
    MPI_Init(&argc, &argv);
    int rango = 0, procesos = 0;
    MPI_Comm_rank(MPI_COMM_WORLD, &rango);
    MPI_Comm_size(MPI_COMM_WORLD, &procesos);
    try {
        if (rango == 0) {
            std::filesystem::create_directories("resultados");
            // Eliminar solo productos anteriores para no confundirlos con esta ejecución.
            for (const auto& nombre : {"resumen.csv", "matriz_bolsa_palabras.csv", "reporte_resultados.pdf"})
                std::filesystem::remove(std::filesystem::path("resultados") / nombre);
            const char* python = std::getenv("PYTHON");
            std::string comando = citarShell(python ? python : "python3") + " scripts/descargar_libros.py";
            if (std::system(comando.c_str()) != 0) throw std::runtime_error("Falló la descarga; ejecución cancelada.");
        }
        // Nadie lee los archivos hasta que el proceso 0 haya terminado la descarga.
        MPI_Barrier(MPI_COMM_WORLD);
        auto libros = leerLibros();
        auto vocabulario = prepararVocabulario(libros);
        if (vocabulario.empty()) throw std::runtime_error("Vocabulario vacío");
        // MPI_Reduce básico usa un count de tipo int. Rechazar tamaños fuera de rango.
        if (libros.size() > static_cast<std::size_t>(INT_MAX) / vocabulario.size())
            throw std::runtime_error("Matriz demasiado grande para MPI_Reduce con count int");
        Matriz serial;
        double tiempoSerial = 0;
        if (rango == 0) {
            auto inicio = std::chrono::steady_clock::now();
            serial = contarSerial(libros, vocabulario);
            tiempoSerial = std::chrono::duration<double>(std::chrono::steady_clock::now() - inicio).count();
        }
        // Sincronización previa: ningún rango inicia MPI mientras 0 cuenta en serial.
        // Los textos y el vocabulario ya están en memoria, fuera de ambos cronómetros.
        MPI_Barrier(MPI_COMM_WORLD);
        double inicio = MPI_Wtime();
        auto paralelo = contarParaleloMPI(libros, vocabulario, rango, procesos);
        // La barrera final hace que el tiempo en 0 abarque la terminación de todos,
        // incluyendo el conteo, MPI_Reduce y esta sincronización final.
        MPI_Barrier(MPI_COMM_WORLD);
        double tiempoParalelo = MPI_Wtime() - inicio;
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
        MPI_Finalize();
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "ERROR en proceso " << rango << ": " << e.what() << '\n';
        // Evita dejar otros rangos bloqueados en una operación colectiva tras un fallo.
        MPI_Abort(MPI_COMM_WORLD, 1);
        return 1;
    }
}
