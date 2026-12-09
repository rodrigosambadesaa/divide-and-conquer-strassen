#!/usr/bin/env python3
"""Generate an SVG chart and a Spanish PDF from algorithm-comparison CSV."""

import csv
import math
import os
import sys
from collections import defaultdict

from reportlab.lib import colors
from reportlab.lib.enums import TA_CENTER
from reportlab.lib.pagesizes import A4
from reportlab.lib.styles import getSampleStyleSheet, ParagraphStyle
from reportlab.lib.units import cm
from reportlab.platypus import SimpleDocTemplate, Paragraph, Spacer, Table, TableStyle, Flowable, PageBreak


COLORS = {"conventional": "#d95f02", "blocked": "#1b9e77", "winograd": "#7570b3", "strassen": "#e7298a"}
LABELS = {"conventional": "Convencional", "blocked": "Convencional por bloques", "winograd": "Winograd", "strassen": "Strassen"}


def load_csv(path):
    data = defaultdict(list)
    with open(path, newline="", encoding="utf-8") as handle:
        for row in csv.DictReader(handle):
            data[row["algorithm"]].append((int(row["size"]), float(row["seconds"])))
    return data


def chart_points(data, width, height, margin):
    sizes = [size for rows in data.values() for size, _ in rows]
    times = [seconds for rows in data.values() for _, seconds in rows if seconds > 0]
    min_x, max_x = math.log2(min(sizes)), math.log2(max(sizes))
    min_y, max_y = math.log10(min(times)), math.log10(max(times))
    if max_y == min_y:
        max_y += 1

    def point(size, seconds):
        x = margin + (math.log2(size) - min_x) / max(1, max_x - min_x) * (width - 2 * margin)
        y = height - margin - (math.log10(max(seconds, 1e-12)) - min_y) / (max_y - min_y) * (height - 2 * margin)
        return x, y

    return point, min_x, max_x, min_y, max_y


def write_svg(data, path):
    width, height, margin = 1000, 620, 80
    point, min_x, max_x, min_y, max_y = chart_points(data, width, height, margin)
    out = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{height}" viewBox="0 0 {width} {height}">']
    out.append('<rect width="100%" height="100%" fill="white"/>')
    out.append('<text x="500" y="35" text-anchor="middle" font-family="sans-serif" font-size="22" font-weight="bold">Tiempo de multiplicacion de matrices</text>')
    out.append(f'<line x1="{margin}" y1="{height-margin}" x2="{width-margin}" y2="{height-margin}" stroke="#333"/>')
    out.append(f'<line x1="{margin}" y1="{margin}" x2="{margin}" y2="{height-margin}" stroke="#333"/>')
    for exponent in range(math.ceil(min_x), math.floor(max_x) + 1):
        x, _ = point(2 ** exponent, max(10 ** min_y, 1e-12))
        out.append(f'<line x1="{x:.2f}" y1="{margin}" x2="{x:.2f}" y2="{height-margin}" stroke="#eee"/>')
        out.append(f'<text x="{x:.2f}" y="{height-margin+24}" text-anchor="middle" font-family="sans-serif" font-size="13">{2**exponent}</text>')
    for algorithm, rows in data.items():
        rows.sort()
        points = " ".join(f"{point(size, seconds)[0]:.2f},{point(size, seconds)[1]:.2f}" for size, seconds in rows)
        color = COLORS.get(algorithm, "#333333")
        out.append(f'<polyline points="{points}" fill="none" stroke="{color}" stroke-width="3"/>')
        for size, seconds in rows:
            x, y = point(size, seconds)
            out.append(f'<circle cx="{x:.2f}" cy="{y:.2f}" r="4" fill="{color}"/>')
    legend_x = margin + 10
    for index, algorithm in enumerate(data):
        x = legend_x + index * 205
        color = COLORS.get(algorithm, "#333333")
        out.append(f'<line x1="{x}" y1="{height-25}" x2="{x+25}" y2="{height-25}" stroke="{color}" stroke-width="4"/>')
        out.append(f'<text x="{x+32}" y="{height-20}" font-family="sans-serif" font-size="13">{LABELS.get(algorithm, algorithm)}</text>')
    out.append(f'<text x="500" y="{height-2}" text-anchor="middle" font-family="sans-serif" font-size="14">Tamano n (escala logaritmica base 2)</text>')
    out.append(f'<text x="18" y="310" transform="rotate(-90 18 310)" text-anchor="middle" font-family="sans-serif" font-size="14">Tiempo en segundos (escala logaritmica)</text>')
    out.append("</svg>")
    with open(path, "w", encoding="utf-8") as handle:
        handle.write("\n".join(out))


class ChartFlowable(Flowable):
    def __init__(self, data, width=17 * cm, height=10 * cm):
        Flowable.__init__(self)
        self.data, self.width, self.height = data, width, height

    def draw(self):
        canvas = self.canv
        margin = 35
        point, min_x, max_x, min_y, max_y = chart_points(self.data, self.width, self.height, margin)
        canvas.setStrokeColor(colors.HexColor("#333333")); canvas.line(margin, margin, self.width-margin, margin); canvas.line(margin, margin, margin, self.height-margin)
        for algorithm, rows in self.data.items():
            rows.sort()
            color = colors.HexColor(COLORS.get(algorithm, "#333333"))
            canvas.setStrokeColor(color); canvas.setLineWidth(1.7)
            previous = None
            for size, seconds in rows:
                x, y = point(size, seconds)
                if previous: canvas.line(previous[0], previous[1], x, y)
                canvas.circle(x, y, 2, stroke=1, fill=1)
                previous = (x, y)
        canvas.setFont("Helvetica", 7)
        for exponent in range(math.ceil(min_x), math.floor(max_x) + 1):
            x, _ = point(2 ** exponent, max(10 ** min_y, 1e-12)); canvas.drawCentredString(x, margin-12, str(2**exponent))
        canvas.setFont("Helvetica-Bold", 8); canvas.drawCentredString(self.width/2, self.height-12, "Tiempo de ejecucion: escala logaritmica")


def generate_pdf(data, output_path):
    os.makedirs(os.path.dirname(output_path), exist_ok=True)
    styles = getSampleStyleSheet()
    styles.add(ParagraphStyle(name="TitleEs", parent=styles["Title"], alignment=TA_CENTER, fontSize=18, leading=22, spaceAfter=12))
    doc = SimpleDocTemplate(output_path, pagesize=A4, rightMargin=1.6*cm, leftMargin=1.6*cm, topMargin=1.5*cm, bottomMargin=1.5*cm)
    story = [Paragraph("Evaluacion de algoritmos de multiplicacion de matrices", styles["TitleEs"]), Paragraph("Implementacion en C con enteros arbitrariamente grandes de GMP", styles["Normal"]), Spacer(1, 0.4*cm)]
    story.append(Paragraph("Objetivo", styles["Heading2"]))
    story.append(Paragraph("Se comparan la multiplicacion convencional, la variante convencional por bloques, Winograd y Strassen. Todas las implementaciones trabajan con enteros exactos mpz_t y se ejecutan sobre matrices cuadradas de tamano potencia de dos.", styles["BodyText"]))
    story.append(Spacer(1, 0.25*cm))
    story.append(Paragraph("Complejidad teorica", styles["Heading2"]))
    story.append(Paragraph("La multiplicacion convencional, la version por bloques y Winograd tienen coste asintotico Theta(n^3). Strassen tiene coste Theta(n^log2(7)), aproximadamente Theta(n^2,807). En esta implementacion el coste real tambien depende del numero de bits de cada entero y de las reservas temporales de GMP.", styles["BodyText"]))
    story.append(Spacer(1, 0.25*cm)); story.append(ChartFlowable(data)); story.append(Spacer(1, 0.25*cm))
    table_data = [["Algoritmo", "Complejidad", "Ventaja principal", "Coste principal"]]
    table_data += [["Convencional", "O(n^3)", "Simplicidad", "Muchas multiplicaciones"], ["Por bloques", "O(n^3)", "Mejor localidad de cache", "Sigue siendo cubico"], ["Winograd", "O(n^3)", "Reduce multiplicaciones", "Mas sumas y temporales"], ["Strassen", "O(n^2,807)", "Mejor escalabilidad", "Copias, sumas y memoria"]]
    table = Table(table_data, colWidths=[3.0*cm, 2.5*cm, 5.0*cm, 5.0*cm])
    table.setStyle(TableStyle([("BACKGROUND", (0,0), (-1,0), colors.HexColor("#25364a")), ("TEXTCOLOR", (0,0), (-1,0), colors.white), ("GRID", (0,0), (-1,-1), 0.3, colors.grey), ("FONTNAME", (0,0), (-1,0), "Helvetica-Bold"), ("FONTSIZE", (0,0), (-1,-1), 8), ("VALIGN", (0,0), (-1,-1), "TOP"), ("ROWBACKGROUNDS", (0,1), (-1,-1), [colors.white, colors.HexColor("#eef3f7")])]))
    story += [table, Spacer(1, 0.3*cm), Paragraph("Interpretacion", styles["Heading2"]), Paragraph("No existe un mejor, medio y peor caso diferente para estas rutinas: para una matriz valida ejecutan una estructura fija de operaciones. El punto de cruce depende del hardware, del tamano de los enteros y del umbral del caso base. En general, el algoritmo convencional o el bloqueado ganan en tamanos pequenos; Strassen empieza a compensar cuando domina el coste de las multiplicaciones y el tamano es suficientemente grande. Los resultados del CSV son la referencia experimental de esta ejecucion.", styles["BodyText"]), Spacer(1, 0.3*cm), Paragraph("Advertencia", styles["Heading2"]), Paragraph("Los algoritmos avanzados con exponentes teoricos inferiores a 2,807, como Coppersmith-Winograd y sus mejoras, no son una alternativa practica para este proyecto: tienen constantes enormes, son complejos y no suelen superar a Strassen en tamanos ejecutables. Por eso se incluyen comparaciones practicas con algoritmos clasicos y Winograd, no una implementacion academica de esos metodos.", styles["BodyText"])]
    doc.build(story)


def main():
    if len(sys.argv) != 2:
        raise SystemExit("Uso: generate_report.py comparison.csv")
    csv_path = sys.argv[1]
    data = load_csv(csv_path)
    write_svg(data, "docs/algorithm-comparison.svg")
    generate_pdf(data, "output/pdf/informe-evaluacion-algoritmos.pdf")


if __name__ == "__main__":
    main()
