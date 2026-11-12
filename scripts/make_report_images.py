#!/usr/bin/env python3
import csv
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.ticker import FuncFormatter
from PIL import Image, ImageFont, ImageDraw
from matplotlib import font_manager

ROOT = Path(__file__).resolve().parents[1]
DATA = ROOT / "Conditions" / "report_data"
IMAGES = ROOT / "Conditions" / "report_images"
QUERY_COUNT = 200

plt.rcParams["font.family"] = "DejaVu Sans"
plt.rcParams["axes.unicode_minus"] = False

COLORS = {
    "sc": "#2563eb",
    "lb": "#dc2626",
    "mid": "#7c3aed",
    "direct": "#6b7280",
    "indexed": "#15803d",
    "accent": "#d97706",
}


def read_rows(name):
    with (DATA / name).open(newline="", encoding="utf-8") as handle:
        return list(csv.DictReader(handle, delimiter=";"))


def comma(value, digits=2):
    return f"{value:.{digits}f}".replace(".", ",")


def style_axes(ax, title, xlabel, ylabel):
    ax.set_title(title, fontsize=11, pad=8)
    ax.set_xlabel(xlabel)
    ax.set_ylabel(ylabel)
    ax.grid(True, alpha=0.3, linewidth=0.7)
    ax.spines["top"].set_visible(False)
    ax.spines["right"].set_visible(False)


def annotate_bars(ax, bars, values, digits=2, offset=0.02):
    span = max(values) - min(values) if values else 1.0
    for bar, value in zip(bars, values):
        ax.text(bar.get_x() + bar.get_width() / 2.0,
                bar.get_height() + span * offset,
                comma(value, digits), ha="center", va="bottom", fontsize=8)


def save(fig, name):
    fig.tight_layout()
    fig.savefig(IMAGES / name, dpi=200, bbox_inches="tight")
    plt.close(fig)


def draw_line_comparison():
    rows = read_rows("line_comparison.csv")
    labels = ["Сазерленд-\nКоэн", "Лианг-\nБарски", "Средней\nточки"]
    colors = [COLORS["sc"], COLORS["lb"], COLORS["mid"]]
    times = [float(r["milliseconds"]) for r in rows]
    mults = [int(r["multiplications"]) for r in rows]
    divs = [int(r["divisions"]) for r in rows]

    fig, axes = plt.subplots(1, 3, figsize=(12.0, 3.7))
    panels = [
        (axes[0], times, "Время отсечения 20 000 отрезков", "Время, мс", 2),
        (axes[1], mults, "Число умножений", "Умножения", 0),
        (axes[2], divs, "Число делений", "Деления", 0),
    ]
    for ax, values, title, ylabel, digits in panels:
        bars = ax.bar(range(len(labels)), values, color=colors, width=0.62)
        ax.set_xticks(range(len(labels)), labels, fontsize=8)
        style_axes(ax, title, "", ylabel)
        annotate_bars(ax, bars, values, digits=digits)
        if max(values) > 100000:
            ax.yaxis.set_major_formatter(
                FuncFormatter(lambda value, position: f"{int(value/1000):d} тыс.")
            )
    save(fig, "line_comparison.png")


def draw_tree_density():
    rows = read_rows("tree_density.csv")
    segments = [int(r["segments"]) for r in rows]
    direct = [float(r["direct_ms"]) / QUERY_COUNT for r in rows]
    indexed = [float(r["avg_query_ms"]) for r in rows]
    speedup = [float(r["speedup"]) for r in rows]

    fig, axes = plt.subplots(1, 2, figsize=(11.0, 4.2))
    axes[0].plot(segments, direct, marker="o", linewidth=1.8,
                 color=COLORS["direct"], label="полный перебор")
    axes[0].plot(segments, indexed, marker="s", linewidth=1.8,
                 color=COLORS["indexed"], label="quadtree + AABB")
    axes[0].set_xscale("log")
    axes[0].set_yscale("log")
    axes[0].set_xticks(segments, [str(value) for value in segments], rotation=25)
    style_axes(axes[0], "Среднее время одного запроса", "Число отрезков", "Время, мс")
    axes[0].xaxis.set_major_formatter(
        FuncFormatter(lambda value, position: f"{int(value):,}".replace(",", " "))
    )
    axes[0].legend(fontsize=8)

    bars = axes[1].bar(range(len(segments)), speedup, color=COLORS["accent"], width=0.62)
    axes[1].set_xticks(range(len(segments)), [str(value) for value in segments], rotation=25)
    style_axes(axes[1], "Ускорение индексного поиска", "Число отрезков", "Во сколько раз")
    axes[1].set_ylim(0.0, max(speedup) * 1.18)
    annotate_bars(axes[1], bars, speedup, digits=2, offset=0.015)
    save(fig, "tree_density.png")


def draw_tree_depth():
    rows = read_rows("tree_depth.csv")
    depths = [int(r["depth"]) for r in rows]
    average = [float(r["avg_query_ms"]) for r in rows]
    build = [float(r["build_ms"]) for r in rows]
    speedup = [float(r["speedup"]) for r in rows]
    labels = [str(value) for value in depths]

    fig, axes = plt.subplots(1, 3, figsize=(12.0, 3.8))
    bars = axes[0].bar(labels, average, color=COLORS["indexed"], width=0.62)
    style_axes(axes[0], "Средний запрос от глубины", "Глубина", "Время, мс")
    annotate_bars(axes[0], bars, average, digits=3)

    bars = axes[1].bar(labels, build, color=COLORS["direct"], width=0.62)
    style_axes(axes[1], "Время построения дерева", "Глубина", "Время, мс")
    annotate_bars(axes[1], bars, build, digits=1)

    bars = axes[2].bar(labels, speedup, color=COLORS["accent"], width=0.62)
    style_axes(axes[2], "Ускорение от глубины", "Глубина", "Во сколько раз")
    axes[2].set_ylim(0.0, max(speedup) * 1.18)
    annotate_bars(axes[2], bars, speedup, digits=2, offset=0.015)
    save(fig, "tree_depth.png")


def draw_tree_large():
    rows = read_rows("tree_large.csv")
    labels = [f"глубина {r['depth']}" for r in rows]
    direct = [float(r["direct_ms"]) / QUERY_COUNT for r in rows]
    indexed = [float(r["avg_query_ms"]) for r in rows]
    speedup = [float(r["speedup"]) for r in rows]

    fig, ax = plt.subplots(figsize=(8.0, 3.9))
    x = list(range(len(rows)))
    width = 0.34
    first = ax.bar([value - width / 2.0 for value in x], direct,
                   width=width, color=COLORS["direct"], label="полный перебор")
    second = ax.bar([value + width / 2.0 for value in x], indexed,
                    width=width, color=COLORS["indexed"], label="quadtree + AABB")
    ax.set_xticks(x, labels)
    style_axes(ax, "500 000 отрезков, среднее время одного запроса",
               "", "Время, мс")
    ax.legend(fontsize=8)
    for bar, value in zip(first, direct):
        ax.text(bar.get_x() + bar.get_width() / 2.0, bar.get_height(),
                comma(value, 3), ha="center", va="bottom", fontsize=8)
    for bar, value, factor in zip(second, indexed, speedup):
        ax.text(bar.get_x() + bar.get_width() / 2.0, bar.get_height(),
                comma(value, 3), ha="center", va="bottom", fontsize=8)
        ax.text(bar.get_x() + bar.get_width() / 2.0, bar.get_height() * 0.55,
                f"×{comma(factor, 2)}", ha="center", va="center",
                fontsize=8, color="white")
    save(fig, "tree_large.png")


def crop_canvas(path):
    image = Image.open(path).convert("RGB")
    width, height = image.size
    factors = (width / 1280.0, height / 820.0)
    box = (0,
           int(97 * factors[1]),
           width,
           int(792 * factors[1]))
    return image.crop(box)


def draw_scene_composites():
    ui_lines = IMAGES / "ui_lines.png"
    ui_large = IMAGES / "ui_large.png"
    if ui_lines.exists():
        crop_canvas(ui_lines).save(IMAGES / "line_scene.png")
        Image.open(ui_lines).save(IMAGES / "ui.png")
    if ui_large.exists():
        crop_canvas(ui_large).save(IMAGES / "large_scene.png")

    items = [
        ("ui_polygon.png", "Выпуклые многоугольники"),
        ("ui_holes.png", "W-A: многоугольник с дырами"),
        ("ui_self.png", "W-A: самопересечение"),
    ]
    available = [(name, title) for name, title in items if (IMAGES / name).exists()]
    if not available:
        return
    fig, axes = plt.subplots(1, len(available), figsize=(12.0, 2.9))
    if len(available) == 1:
        axes = [axes]
    for ax, (name, title) in zip(axes, available):
        ax.imshow(crop_canvas(IMAGES / name))
        ax.set_title(title, fontsize=10, pad=5)
        ax.axis("off")
    fig.tight_layout()
    fig.savefig(IMAGES / "polygon_examples.png", dpi=200, bbox_inches="tight")
    plt.close(fig)


def main():
    IMAGES.mkdir(parents=True, exist_ok=True)
    draw_line_comparison()
    draw_tree_density()
    draw_tree_depth()
    draw_tree_large()
    draw_scene_composites()
    print("Готово: изображения в", IMAGES)


if __name__ == "__main__":
    main()
