#!/usr/bin/env python3
"""Solo el proceso 0 invoca este script; una petición por URL y ejecución."""
import csv
import hashlib
import json
from datetime import datetime, timezone
from pathlib import Path
import re
import sys
from urllib.request import Request, urlopen
from urllib.parse import urlparse


def validar_texto(raw, tipo):
    if 'html' in tipo.lower() or re.search(br'<\s*(?:!doctype\s+html|html|head|body)\b', raw[:8192], re.I):
        raise ValueError('La respuesta es HTML, no texto de un libro')
    if b'\x00' in raw or raw.startswith((b'%PDF', b'PK\x03\x04')):
        raise ValueError('La respuesta es un archivo binario, PDF o EPUB')
    # Los ejemplos usan UTF-8. También se admite Windows-1252 al cambiar fuentes.
    try:
        texto = raw.decode('utf-8-sig')
    except UnicodeDecodeError:
        texto = raw.decode('cp1252')
    if not re.search(r'[A-Za-z]', texto):
        raise ValueError('El archivo no contiene palabras ASCII')
    if sum(ord(c) < 32 and c not in '\n\r\t\f' for c in texto) > len(texto) * 0.01:
        raise ValueError('Demasiados caracteres de control: no parece texto')
    return texto


def main():
    carpeta = Path('data')
    carpeta.mkdir(exist_ok=True)
    manifiesto = carpeta / 'manifest.tsv'
    manifiesto.unlink(missing_ok=True)  # Nunca reutilizar un manifiesto tras un fallo.
    entradas = []
    for n, linea in enumerate(Path('urls.txt').read_text(encoding='utf-8-sig').splitlines(), 1):
        if not linea.strip():
            continue
        campos = linea.split('\t')
        if len(campos) != 2 or not all(c.strip() for c in campos):
            raise ValueError(f'urls.txt línea {n}: se requiere titulo<TAB>url')
        titulo, url = (c.strip() for c in campos)
        if urlparse(url).scheme not in ('https', 'http'):
            raise ValueError(f'URL no HTTP(S) en línea {n}')
        entradas.append((titulo, url))
    if not entradas:
        raise ValueError('urls.txt no contiene libros')
    descargadas = {}  # Si se repite una URL, no descargarla de nuevo.
    registros = []
    for i, (titulo, url) in enumerate(entradas):
        print(f'Descargando {i + 1}/{len(entradas)}: {titulo}', flush=True)
        if url not in descargadas:
            try:
                with urlopen(Request(url, headers={'User-Agent': 'BolsaPalabrasMPI/1.0'}), timeout=90) as respuesta:
                    raw = respuesta.read()
                    tipo = respuesta.headers.get('Content-Type', '')
                    texto = validar_texto(raw, tipo)
                    info = {'url_final': respuesta.geturl(), 'estado_http': respuesta.status,
                            'tipo': tipo, 'bytes': len(raw),
                            'sha256_descarga': hashlib.sha256(raw).hexdigest()}
                descargadas[url] = (texto, info)
            except Exception as e:
                raise RuntimeError(f'No se pudo descargar {titulo}: {url}: {e}') from e
        texto, info = descargadas[url]
        ruta = carpeta / f'libro_{i:04d}.txt'
        ruta.write_text(texto, encoding='utf-8')
        registros.append({'titulo': titulo, 'url': url, 'archivo': str(ruta), **info,
                          'palabras_ascii': len(re.findall('[A-Za-z]+', texto))})
    (carpeta / 'fuentes.json').write_text(json.dumps({
        'fecha_utc': datetime.now(timezone.utc).isoformat(), 'libros': registros
    }, ensure_ascii=False, indent=2), encoding='utf-8')
    # TSV sencillo sin comillas: se rechazaron tabs en el formato de entrada.
    manifiesto.write_text(''.join(f"{r['titulo']}\t{r['archivo']}\n" for r in registros), encoding='utf-8')


if __name__ == '__main__':
    try:
        main()
    except Exception as e:
        print(f'ERROR de descarga: {e}', file=sys.stderr)
        sys.exit(1)
