#!/usr/bin/env python3
"""Valida los archivos producidos por C++ y presenta una muestra en PDF."""
import csv
import json
from pathlib import Path
import sys
from xml.sax.saxutils import escape
from reportlab.lib import colors
from reportlab.lib.enums import TA_CENTER
from reportlab.lib.pagesizes import A4, landscape
from reportlab.lib.styles import getSampleStyleSheet, ParagraphStyle
from reportlab.platypus import SimpleDocTemplate, Paragraph, Spacer, Table, TableStyle, PageBreak


def main():
    salida = Path('resultados')
    with (salida / 'resumen.csv').open(encoding='utf-8', newline='') as f:
        resumen = next(csv.DictReader(f))
    fuentes = json.loads(Path('data/fuentes.json').read_text(encoding='utf-8'))
    k, v = int(resumen['libros']), int(resumen['palabras_unicas'])
    if resumen['coinciden'] != 'SI':
        raise ValueError('Las matrices NO coinciden; no se genera un informe de éxito')
    if len(fuentes['libros']) != k:
        raise ValueError('El número de fuentes no coincide con el resumen')
    muestra = []
    with (salida / 'matriz_bolsa_palabras.csv').open(encoding='utf-8', newline='') as f:
        lector = csv.reader(f)
        encabezado = next(lector)
        if len(encabezado) != v + 1 or encabezado[0] != 'libro':
            raise ValueError('Encabezado CSV incorrecto')
        if encabezado[1:] != sorted(set(encabezado[1:])):
            raise ValueError('Vocabulario sin orden alfabético o con duplicados')
        filas = 0
        for fila in lector:
            if len(fila) != len(encabezado) or not all(c.isdecimal() for c in fila[1:]):
                raise ValueError('CSV con dimensiones o frecuencias incorrectas')
            if filas >= k or fila[0] != fuentes['libros'][filas]['titulo']:
                raise ValueError('Título o número de filas incorrecto')
            if filas < 10:
                muestra.append(fila[:11])
            filas += 1
        if filas != k:
            raise ValueError('El CSV no contiene una fila por libro')
    estilos = getSampleStyleSheet()
    estilos.add(ParagraphStyle('Celda', fontName='Helvetica', fontSize=9, leading=11))
    estilos.add(ParagraphStyle('Numero', parent=estilos['Celda'], alignment=TA_CENTER))
    estilos.add(ParagraphStyle('Fuente', fontSize=8, leading=11, wordWrap='CJK'))
    def p(texto, estilo='BodyText'):
        return Paragraph(escape(str(texto)), estilos[estilo])
    documento = SimpleDocTemplate(str(salida / 'reporte_resultados.pdf'), pagesize=landscape(A4),
                                 rightMargin=32, leftMargin=32, topMargin=30, bottomMargin=30,
                                 title='Bolsa de palabras: comparación serial y MPI', author='Proyecto Cómputo Paralelo y en la Nube')
    partes = [p('Bolsa de palabras: comparación serial y MPI', 'Title'),
              p('Proyecto final - Cómputo Paralelo y en la Nube'),
              p('Descarga realizada (UTC): ' + fuentes['fecha_utc']), Spacer(1, 12)]
    speedup = resumen['speedup']
    datos = [['Libros', 'Palabras únicas', 'Procesos', 'Serial (s)', 'Paralelo (s)', 'Speedup'],
             [str(k), str(v), resumen['procesos'], f"{float(resumen['tiempo_serial']):.6f}",
              f"{float(resumen['tiempo_paralelo']):.6f}", 'N/D' if speedup == 'N/D' else f'{float(speedup):.3f}']]
    tabla = Table(datos, colWidths=[105, 140, 100, 135, 135, 120])
    tabla.setStyle(TableStyle([('BACKGROUND', (0,0), (-1,0), colors.HexColor('#17384d')),
                              ('TEXTCOLOR', (0,0), (-1,0), colors.white),
                              ('ALIGN', (0,0), (-1,-1), 'CENTER'), ('FONTSIZE',(0,0),(-1,-1),10),
                              ('TOPPADDING',(0,0),(-1,-1),9), ('BOTTOMPADDING',(0,0),(-1,-1),9),
                              ('BACKGROUND',(0,1),(-1,1),colors.HexColor('#eef3f5'))]))
    partes += [tabla, Spacer(1, 10), p('Matrices serial y paralela coinciden: SÍ (comparación celda por celda en C++).'),
               p('Speedup = tiempo serial / tiempo paralelo. ' + resumen['observacion']),
               p('Se mide una ejecución de cada conteo sobre textos en memoria. Se incluye la inicialización de matrices; '
                 'en MPI también se incluyen la reducción y la barrera final. Se excluyen descarga, lectura de archivos, '
                 'preparación del vocabulario, comparación y escritura de resultados.'), Spacer(1, 12),
               p('Muestra de la matriz: primeras 10 filas y 10 palabras', 'Heading2'),
               p(f'Se muestran {min(10,k)} libros y {min(10,v)} palabras, además del título. '
                 'La matriz COMPLETA se entrega en matriz_bolsa_palabras.csv.'), Spacer(1, 8)]
    celdas = [[p(x, 'Celda' if j == 0 else 'Numero') for j,x in enumerate(fila)]
              for fila in [encabezado[:11]] + muestra]
    ancho = (documento.width - 195) / min(10,v)
    tabla = Table(celdas, colWidths=[195] + [ancho]*min(10,v), repeatRows=1)
    tabla.setStyle(TableStyle([('BACKGROUND',(0,0),(-1,0),colors.HexColor('#dce7ed')),
                              ('GRID',(0,0),(-1,-1),0.4,colors.HexColor('#b7c8d2')),
                              ('VALIGN',(0,0),(-1,-1),'MIDDLE'), ('TOPPADDING',(0,0),(-1,-1),7),
                              ('BOTTOMPADDING',(0,0),(-1,-1),7)]))
    partes += [tabla, Spacer(1, 8), p('Una palabra es una secuencia de letras ASCII A-Z o a-z convertida a minúsculas. '
                                    'Se conserva el texto descargado, incluidos preliminares y posibles errores de OCR.'),
               PageBreak(), p('Libros procesados y fuentes', 'Title'),
               p('URLs individuales de texto plano. Las redirecciones y huellas SHA-256 de esta descarga '
                 'se registran en data/fuentes.json.'), Spacer(1, 10)]
    for i, libro in enumerate(fuentes['libros'], 1):
        partes += [p(f"{i}. {libro['titulo']}", 'Heading3'), p(libro['url'], 'Fuente'),
                   p(f"HTTP {libro['estado_http']} | {libro['bytes']:,} bytes | "
                     f"{libro['palabras_ascii']:,} palabras ASCII", 'Fuente'), Spacer(1, 7)]
    def pie(canvas, doc):
        canvas.setFont('Helvetica', 8)
        canvas.drawRightString(landscape(A4)[0]-32, 16, f'Página {doc.page}')
    documento.build(partes, onFirstPage=pie, onLaterPages=pie)
    print(f'CSV validado: {k} filas y {v} palabras. PDF: {salida / "reporte_resultados.pdf"}')


if __name__ == '__main__':
    try:
        main()
    except Exception as e:
        print(f'ERROR al generar reporte: {e}', file=sys.stderr)
        sys.exit(1)
