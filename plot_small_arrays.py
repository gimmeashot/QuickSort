# читаем результаты замеров из папки проекта
import csv
from io import BytesIO
from pathlib import Path

import matplotlib.pyplot as plt
import xlsxwriter

project_folder = Path(__file__).resolve().parent
folder = project_folder / "benchmark-results"
with (folder / "small-arrays.csv").open(encoding="utf-8-sig") as source:
    rows = list(csv.DictReader(source))

# сохраняем числа в обычные ячейки, начиная с первой строки
result_path = project_folder / "quicksort_res.xlsx"
temporary_path = project_folder / "quicksort_res.tmp.xlsx"
workbook = xlsxwriter.Workbook(temporary_path)
worksheet = workbook.add_worksheet("Результаты")
headers = ["Длина массива", "int, вставки, нс", "int, QuickSort, нс",
           "строки, вставки, нс", "строки, QuickSort, нс"]
worksheet.write_row(0, 0, headers)
worksheet.set_column("A:E", 23)
for row_number, row in enumerate(rows, 1):
    worksheet.write_row(row_number, 0, [int(row["size"]),
        float(row["int_insertion_ns"]), float(row["int_quick_ns"]),
        float(row["string_insertion_ns"]), float(row["string_quick_ns"])])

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
    # помещаем рисунок в книгу без создания отдельного png-файла
    image = BytesIO()
    figure.savefig(image, format="png", dpi=100)
    image.seek(0)
    anchor = "G1" if element_type == "int" else "G28"
    worksheet.insert_image(anchor, element_type + ".png", {"image_data": image})
    plt.close(figure)
    print(element_type, "переходы от Insertion Sort к QuickSort", crossings)

# сравниваем пороги на отдельном листе той же книги
with (folder / "thresholds.csv").open(encoding="utf-8-sig") as source:
    thresholds = list(csv.DictReader(source))
best_int = min(float(row["int_ms"]) for row in thresholds)
best_string = min(float(row["string_ms"]) for row in thresholds)
threshold_sheet = workbook.add_worksheet("Пороги")
threshold_sheet.write_row(0, 0, ["Порог", "int, мс", "строки, мс",
                               "int / минимум", "строки / минимум", "Общая оценка"])
threshold_sheet.set_column("A:F", 23)
for row_number, row in enumerate(thresholds, 1):
    threshold_sheet.write_row(row_number, 0, [int(row["threshold"]),
        float(row["int_ms"]), float(row["string_ms"])])
    excel_row = row_number + 1
    threshold_sheet.write_formula(row_number, 3, f"=B{excel_row}/MIN(B$2:B$11)", None, float(row["int_ms"]) / best_int)
    threshold_sheet.write_formula(row_number, 4, f"=C{excel_row}/MIN(C$2:C$11)", None, float(row["string_ms"]) / best_string)
    score = ((float(row["int_ms"]) / best_int) *
             (float(row["string_ms"]) / best_string)) ** 0.5
    threshold_sheet.write_formula(row_number, 5,
        f"=SQRT(D{excel_row}*E{excel_row})", None, score)
threshold_sheet.write("A14", "Лучший общий порог")

threshold_sheet.write("A16", "Массивы по 4096 элементов, медиана пяти замеров")
threshold_sheet.write("A17", "Общая оценка — геометрическое среднее относительных времён")
threshold_sheet.write("A18", "Меньшая оценка лучше, числа и строки имеют одинаковый вес")
best = min(thresholds, key=lambda row:
    (float(row["int_ms"]) / best_int) * (float(row["string_ms"]) / best_string))
threshold_sheet.write_formula("B14", "=INDEX(A2:A11,MATCH(MIN(F2:F11),F2:F11,0))",
                              None, int(best["threshold"]))
print("Лучший общий порог", best["threshold"])

# заменяем готовую книгу только после успешного сохранения
workbook.close()
try:
    temporary_path.replace(result_path)
except PermissionError:
    raise SystemExit("Закройте quicksort_res.xlsx в Excel и запустите скрипт ещё раз. "
                     "Готовая новая книга сохранена как quicksort_res.tmp.xlsx")
print("Сохранено", result_path)
