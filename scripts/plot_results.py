#!/usr/bin/env python3

import csv
import math
import os
import sys
from collections import defaultdict


COLORS = {
    "standard_quicksort": "#2563eb",
    "standard_mergesort": "#dc2626",
    "ternary_string_quicksort": "#16a34a",
    "lcp_string_mergesort": "#9333ea",
    "msd_radix_sort": "#ea580c",
    "msd_radix_sort_with_quicksort": "#0891b2",
}


def fmt_number(value):
    value = float(value)
    if value >= 1_000_000:
        return f"{value / 1_000_000:.1f}M"
    if value >= 1_000:
        return f"{value / 1_000:.0f}k"
    if value >= 10:
        return f"{value:.0f}"
    if value >= 1:
        return f"{value:.1f}"
    return f"{value:.2f}"


def escape(text):
    return (
        str(text)
        .replace("&", "&amp;")
        .replace("<", "&lt;")
        .replace(">", "&gt;")
        .replace('"', "&quot;")
    )


def safe_name(text):
    return "".join(ch if ch.isalnum() or ch in "-_" else "_" for ch in text)


def line_path(points):
    if not points:
        return ""
    return " ".join(f"{x:.2f},{y:.2f}" for x, y in points)


def draw_chart(rows, dataset, metric, title, ylabel, output_path):
    width = 1040
    height = 620
    left_margin = 86
    right_margin = 260
    top_margin = 58
    bottom_margin = 78
    plot_width = width - left_margin - right_margin
    plot_height = height - top_margin - bottom_margin

    grouped = defaultdict(list)
    for row in rows:
        if row["dataset"] != dataset:
            continue
        grouped[row["algorithm"]].append((int(row["n"]), float(row[metric])))

    xs = sorted({x for values in grouped.values() for x, _ in values})
    y_max = max((y for values in grouped.values() for _, y in values), default=1.0)
    y_max = max(y_max, 1.0)
    y_top = y_max * 1.08

    x_min = min(xs)
    x_max = max(xs)

    def sx(x):
        if x_max == x_min:
            return left_margin + plot_width / 2
        return left_margin + (x - x_min) * plot_width / (x_max - x_min)

    def sy(y):
        return top_margin + plot_height - y * plot_height / y_top

    y_ticks = [y_top * i / 5 for i in range(6)]
    x_ticks = xs[:: max(1, len(xs) // 6)]
    if xs[-1] not in x_ticks:
        x_ticks.append(xs[-1])

    parts = [
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{height}" viewBox="0 0 {width} {height}">',
        '<rect width="100%" height="100%" fill="#ffffff"/>',
        f'<text x="{left_margin}" y="34" font-family="Arial, sans-serif" font-size="22" font-weight="700" fill="#111827">{escape(title)}</text>',
        f'<text x="{left_margin + plot_width / 2}" y="{height - 24}" text-anchor="middle" font-family="Arial, sans-serif" font-size="14" fill="#374151">n, number of strings</text>',
        f'<text x="24" y="{top_margin + plot_height / 2}" text-anchor="middle" transform="rotate(-90 24 {top_margin + plot_height / 2})" font-family="Arial, sans-serif" font-size="14" fill="#374151">{escape(ylabel)}</text>',
    ]

    for tick in y_ticks:
        y = sy(tick)
        parts.append(f'<line x1="{left_margin}" y1="{y:.2f}" x2="{left_margin + plot_width}" y2="{y:.2f}" stroke="#e5e7eb"/>')
        parts.append(f'<text x="{left_margin - 10}" y="{y + 4:.2f}" text-anchor="end" font-family="Arial, sans-serif" font-size="12" fill="#4b5563">{fmt_number(tick)}</text>')

    parts.append(f'<line x1="{left_margin}" y1="{top_margin + plot_height}" x2="{left_margin + plot_width}" y2="{top_margin + plot_height}" stroke="#111827"/>')
    parts.append(f'<line x1="{left_margin}" y1="{top_margin}" x2="{left_margin}" y2="{top_margin + plot_height}" stroke="#111827"/>')

    for tick in x_ticks:
        x = sx(tick)
        parts.append(f'<line x1="{x:.2f}" y1="{top_margin + plot_height}" x2="{x:.2f}" y2="{top_margin + plot_height + 5}" stroke="#111827"/>')
        parts.append(f'<text x="{x:.2f}" y="{top_margin + plot_height + 24}" text-anchor="middle" font-family="Arial, sans-serif" font-size="12" fill="#4b5563">{tick}</text>')

    for algorithm, values in grouped.items():
        values.sort()
        points = [(sx(x), sy(y)) for x, y in values]
        color = COLORS.get(algorithm, "#111827")
        parts.append(f'<polyline fill="none" stroke="{color}" stroke-width="2.5" points="{line_path(points)}"/>')
        for x, y in points[:: max(1, len(points) // 12)]:
            parts.append(f'<circle cx="{x:.2f}" cy="{y:.2f}" r="3" fill="{color}"/>')

    legend_x = left_margin + plot_width + 28
    legend_y = top_margin + 12
    for index, algorithm in enumerate(grouped.keys()):
        y = legend_y + index * 26
        color = COLORS.get(algorithm, "#111827")
        parts.append(f'<line x1="{legend_x}" y1="{y}" x2="{legend_x + 22}" y2="{y}" stroke="{color}" stroke-width="3"/>')
        parts.append(f'<text x="{legend_x + 30}" y="{y + 5}" font-family="Arial, sans-serif" font-size="12" fill="#111827">{escape(algorithm)}</text>')

    parts.append("</svg>")

    with open(output_path, "w", encoding="utf-8") as output:
        output.write("\n".join(parts))


def main():
    if len(sys.argv) != 3:
        print("Usage: plot_results.py data/results.csv plots", file=sys.stderr)
        return 1

    csv_path = sys.argv[1]
    output_dir = sys.argv[2]
    os.makedirs(output_dir, exist_ok=True)

    with open(csv_path, newline="", encoding="utf-8") as input_file:
        rows = list(csv.DictReader(input_file))

    if not rows:
        print("No rows found in CSV", file=sys.stderr)
        return 1

    datasets = sorted({row["dataset"] for row in rows})
    for dataset in datasets:
        draw_chart(
            rows,
            dataset,
            "time_ms_avg",
            f"Average time: {dataset}",
            "milliseconds",
            os.path.join(output_dir, f"{safe_name(dataset)}_time.svg"),
        )
        draw_chart(
            rows,
            dataset,
            "char_comparisons_avg",
            f"Character comparisons: {dataset}",
            "character comparisons",
            os.path.join(output_dir, f"{safe_name(dataset)}_comparisons.svg"),
        )
        draw_chart(
            rows,
            dataset,
            "char_inspections_avg",
            f"Character inspections: {dataset}",
            "character inspections",
            os.path.join(output_dir, f"{safe_name(dataset)}_inspections.svg"),
        )

    print(f"Wrote {len(datasets) * 3} SVG charts to {output_dir}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
