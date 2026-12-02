#!/usr/bin/env python3
"""Registra los TXT locales para C++ y el reporte, sin modificar los libros."""
from datetime import datetime, timezone
import hashlib
import json
from pathlib import Path
import re
import sys


def main():
    carpeta = Path('data')
    carpeta.mkdir(exist_ok=True)
    manifiesto = carpeta / 'manifest.tsv'
    manifiesto.unlink(missing_ok=True)
    # Solo archivos directamente en data/, sin recorrer subcarpetas.
    archivos = sorted((p for p in carpeta.iterdir()
                       if p.is_file() and p.suffix.lower() == '.txt'), key=lambda p: p.name)
    if not archivos:
        raise ValueError('No hay libros .txt en data/. Copia tus archivos en esa carpeta.')
    registros = []
    for ruta in archivos:
        if any(c in ruta.name for c in '\t\r\n'):
            raise ValueError(f'El nombre del archivo contiene tabuladores o saltos de línea: {ruta!s}')
        raw = ruta.read_bytes()
        if b'\x00' in raw or raw.startswith((b'%PDF', b'PK\x03\x04')):
            raise ValueError(f'{ruta}: se requiere texto plano, no un archivo binario o UTF-16')
        if re.search(br'<\s*(?:!doctype\s+html|html|head|body)\b', raw[:8192], re.I):
            raise ValueError(f'{ruta}: contiene HTML, no texto plano')
        if not re.search(br'[A-Za-z]', raw):
            raise ValueError(f'{ruta}: no contiene palabras ASCII')
        registros.append({'titulo': ruta.stem, 'archivo': ruta.as_posix(),
                          'bytes': len(raw), 'sha256': hashlib.sha256(raw).hexdigest(),
                          'palabras_ascii': len(re.findall(br'[A-Za-z]+', raw))})
    # C++ leerá estos mismos archivos, sin renombrarlos ni reescribir su contenido.
    (carpeta / 'fuentes.json').write_text(json.dumps({
        'fecha_utc': datetime.now(timezone.utc).isoformat(), 'libros': registros
    }, ensure_ascii=False, indent=2), encoding='utf-8')
    manifiesto.write_text(''.join(f"{r['titulo']}\t{r['archivo']}\n" for r in registros), encoding='utf-8')
    print(f'Entrada local: {len(registros)} libros TXT en data/.', flush=True)


if __name__ == '__main__':
    try:
        main()
    except Exception as e:
        print(f'ERROR de entrada: {e}', file=sys.stderr)
        sys.exit(1)
