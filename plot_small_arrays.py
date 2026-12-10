# читаем результаты замеров из папки проекта
import csv
from pathlib import Path

import matplotlib.pyplot as plt

folder = Path(__file__).resolve().parent / "benchmark-results"
with (folder / "small-arrays.csv").open(encoding="utf-8-sig") as source:
    rows = list(csv.DictReader(source))

lengths = [int(row["size"]) for row in rows]
for element_type in ("int", "string"):
    insertion = [float(row[element_type + "_insertion_ns"]) for row in rows]
    quick = [float(row[element_type + "_quick_ns"]) for row in rows]
    figure, axes = plt.subplots(figsize=(9, 5))
    axes.plot(lengths, insertion, label="Insertion Sort")
    axes.plot(lengths, quick, label="QuickSort без вставок")
    # отмечаем переходы от преимущества вставок к преимуществу quicksort
    crossings = []
    for index in range(1, len(rows)):
        if insertion[index - 1] <= quick[index - 1] and insertion[index] > quick[index]:
            crossings.append((lengths[index - 1], lengths[index]))
            axes.axvspan(lengths[index - 1], lengths[index], color="gray", alpha=0.2)
    axes.set(title="Сравнение сортировок для " + element_type,
             xlabel="Длина массива", ylabel="Среднее время одной сортировки, нс")
    axes.grid(alpha=0.3)
    axes.legend()
    figure.tight_layout()
    figure.savefig(folder / ("small-arrays-" + element_type + ".png"), dpi=160)
    plt.close(figure)
    print(element_type, "переходы от Insertion Sort к QuickSort", crossings)
