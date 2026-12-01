# Verificación de la entrega

Realizada el 30 de noviembre de 2026 (Ciudad de México; 1 de diciembre UTC).
Entorno: macOS 26.5.2 ARM64, Open MPI 5.0.11, Apple Clang 21.0.0,
Python 3.12.14 y ReportLab 4.4.9. Se usó el intérprete Python del entorno
bundled de Codex para ejecutar ReportLab; esa ruta no es una dependencia del proyecto.
Para reproducir en otro entorno, instalar requirements.txt como indica README.md.

## Ejecución real entregada

- Compilación con C++17, -O2, -Wall, -Wextra y -pedantic: sin errores ni advertencias.
- Se ejecutó run.sh con q=4 y las seis URLs de urls.txt.
- Las seis descargas respondieron HTTP 200 con texto plano UTF-8.
- Total: 6 libros, 1,551,922 palabras ASCII y 47,912 palabras únicas.
- Tiempo serial: 0.149814 s.
- Tiempo paralelo: 0.050945 s.
- Speedup: aproximadamente 2.9407.
- Comparación C++ celda por celda: coinciden.
- Segunda comprobación independiente con Python re.findall('[A-Za-z]+') y
  collections.Counter sobre los seis archivos: coinciden todas las frecuencias
  del CSV y los totales de cada libro. Este control se hizo fuera del cronometraje
  y no forma parte del procesamiento principal.
- CSV: encabezado y seis filas, 47,913 columnas contando el título.
- PDF: dos páginas; extracción de texto verifica tiempos, speedup, coincidencia,
  muestra y títulos. Ambas páginas se renderizaron y revisaron visualmente,
  sin recortes ni superposiciones.

## Casos pequeños en una carpeta temporal

Se sirvieron dos textos conocidos desde un servidor HTTP local de prueba; no se
modificaron los libros ni los resultados entregados.

- q=1: conteos exactos esperados y coincidencia serial/MPI.
- q=4, k=2: procesos sin filas asignadas; reducción correcta sin bloqueo.
- Mayúsculas, números, puntuación, guiones, apóstrofos y una letra acentuada:
  comportamiento ASCII esperado; la última palabra sin separador se cuenta.
- Título con coma y comillas: el lector CSV recupera el título original.
- Reporte para menos de 10 libros y palabras: generación correcta.
- Respuesta HTML con HTTP exitoso: rechazo, salida no cero y MPI_Abort; se verifica
  que no queden CSV/PDF previos que puedan confundirse con resultados actuales.

Los tiempos entregados proceden de una sola ejecución del conjunto real. Las
pruebas pequeñas son de corrección y no se usaron para seleccionar el speedup.
La aceleración puede cambiar en otra computadora o al volver a ejecutar.
