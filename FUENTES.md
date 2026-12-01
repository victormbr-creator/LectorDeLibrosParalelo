# Fuentes y comprobación de las descargas

Verificación real: 2026-12-01T01:15:28.230109+00:00 (UTC; 30 de noviembre de 2026 en Ciudad de México).

Se revisó primero [Pride and Prejudice en Standard Ebooks](https://standardebooks.org/ebooks/jane-austen/pride-and-prejudice). La página ofrecía EPUB, AZW3 y KEPUB; no se encontró un enlace TXT en esa página. Se eligieron ediciones individuales de Internet Archive con archivos OCR de texto plano. No se usa ningún catálogo, API ni servidor de Project Gutenberg durante la ejecución.

Las seis obras son clásicos de autores del siglo XIX; se eligieron las ediciones antiguas indicadas abajo. Las fichas de Pride and Prejudice, Jane Eyre y David Copperfield incluyen NOT_IN_COPYRIGHT en sus metadatos. Las otras ediciones están fechadas en 1851, 1848 y 1874.

Se comprobó HTTP 200, Content-Type text/plain; charset=utf-8, texto extenso, páginas iniciales y finales con contenido de la obra. Los seis enlaces fueron descargados correctamente; no quedan URLs sin verificar. Eso describe esta comprobación, no garantiza disponibilidad futura. El programa volverá a verificarlos en cada ejecución.

| Libro | Edición digitalizada | Bytes descargados | Palabras ASCII |
|---|---|---:|---:|
| Pride and Prejudice | 1833 | 834587 | 126322 |
| Jane Eyre | c. 1890 | 1239592 | 191155 |
| Moby-Dick | 1851 | 1498349 | 225655 |
| Vanity Fair | 1848 | 2076363 | 318373 |
| David Copperfield | c. 1910 | 2332570 | 362231 |
| Middlemarch | 1874 | 2143942 | 328186 |

## Enlaces individuales

### Pride and Prejudice

- [Ficha de la edición](https://archive.org/details/prideprejudiceno00austuoft)
- [Texto plano verificado](https://archive.org/download/prideprejudiceno00austuoft/prideprejudiceno00austuoft_djvu.txt)
- SHA-256 de los bytes originales: `d6bebacf675e11a5b5482a003ac0daf983ea62cd06a2365d63240ed3feffa10c`

### Jane Eyre

- [Ficha de la edición](https://archive.org/details/janeeyreautobiog00bronuoft)
- [Texto plano verificado](https://archive.org/download/janeeyreautobiog00bronuoft/janeeyreautobiog00bronuoft_djvu.txt)
- SHA-256 de los bytes originales: `1a1a4697c225f3ae65562d32dbb5a533f19028346dc4f4d0d816373562a833fe`

### Moby-Dick

- [Ficha de la edición](https://archive.org/details/mobydickorwhale01melv)
- [Texto plano verificado](https://archive.org/download/mobydickorwhale01melv/mobydickorwhale01melv_djvu.txt)
- SHA-256 de los bytes originales: `34b155ef5ecb3e7493d1fd93ad9c497d1803acfd484b76ffe4a63b9f49c162dc`

### Vanity Fair

- [Ficha de la edición](https://archive.org/details/vanityfairnovelw1848thac)
- [Texto plano verificado](https://archive.org/download/vanityfairnovelw1848thac/vanityfairnovelw1848thac_djvu.txt)
- SHA-256 de los bytes originales: `d569edba05c1ba6454c4d15f26da0ce400a8c3ee43dc84208a552fb90722a141`

### David Copperfield

- [Ficha de la edición](https://archive.org/details/personalhistoryo00dickuoft)
- [Texto plano verificado](https://archive.org/download/personalhistoryo00dickuoft/personalhistoryo00dickuoft_djvu.txt)
- SHA-256 de los bytes originales: `171f54ebf249229492a4ec3f8c9d43fd76164301f0bda66befa19ecec88a0b0c`

### Middlemarch

- [Ficha de la edición](https://archive.org/details/middlemarchastu12eliogoog)
- [Texto plano verificado](https://archive.org/download/middlemarchastu12eliogoog/middlemarchastu12eliogoog_djvu.txt)
- SHA-256 de los bytes originales: `634cf97599af420e2c57daed4558b17eb7eb3332b318b6924d91a9b960771e52`

## Calidad del texto

Son transcripciones OCR de libros escaneados, no HTML ni páginas de error. Contienen errores de reconocimiento, páginas preliminares, sellos de bibliotecas y en algunos casos anuncios editoriales. Se conserva todo el texto, de forma idéntica en ambas versiones. Esto explica palabras poco habituales en el vocabulario alfabético. Los títulos y el contenido narrativo fueron revisados, incluidos finales de obra; no se exige coincidencia exacta de títulos dentro del texto, pues el OCR puede deformarlos.

`data/fuentes.json` conserva también las URLs finales tras redirecciones. Las URLs de entrada permanecen editables en `urls.txt`. La escritura local convierte a UTF-8; la huella indicada corresponde a los bytes originales descargados.