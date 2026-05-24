# String sorting empirical study

Готовый комплект для исследования сортировок строк.

## Быстрый запуск

```bash
make self-test
./build/string_sort_benchmark --repeats 7 --out data/results.csv
python3 scripts/plot_results.py data/results.csv plots
make cf
```

## Что где лежит

- `report.md` — готовый отчет.
- `data/results.csv` — исходные результаты эксперимента.
- `plots/*.svg` — графики.
- `include/StringGenerator.hpp`, `src/StringGenerator.cpp` — `StringGenerator`.
- `include/StringSortTester.hpp`, `src/StringSortTester.cpp` — `StringSortTester`.
- `codeforces/*.cpp` — автономные файлы для A1m, A1q, A1r, A1rq.
