# Лабораторная работа №5

Сравнение **AVL** и **красно-черного (RB)** дерева: операции вставки, поиска, удаления; бенчмарки по `clock()`; утилита **цензуры текста** `text_censor` (словарь в **AVL** или **RB** на выбор).

## Схема каталогов


| Каталог           | Назначение                                                                                    |
| ----------------- | --------------------------------------------------------------------------------------------- |
| `include/`        | Заголовки (`avl_tree.h`, `rb_tree.h`, `tree_stats.h`, `bs_tree_common.h`).                    |
| `src/`            | Реализации деревьев, общих утилит и статистики.                                               |
| `apps/`           | `bs_tree_test.c`, `text_censor.c` (потоковая цензура).                                        |
| `tests/`          | Юнит-тесты деревьев: `test_avl_basic`, `test_rb_basic`.                                       |
| `data/`           | Примеры: `block_list.txt`, `sample_text.txt`, `sample_out.txt`.                               |
| `build/`          | Собранные бинарники (после `make`).                                                           |
| `report/results/` | CSV и сводка бенчмарков после `bs_tree_test`; в репозитории держится `.gitkeep`, сами `*.csv`/`*.md` в `.gitignore` (не коммитятся). |
| `report/`         | `notes.md` - краткий вывод по замерам и интерпретация (по данным из `report/results/`).       |
| `.vscode/`        | `launch.json` и `tasks.json` для отладки в VS Code / Cursor (GDB, задача `make (debug)`).     |


## Сборка

Нужны **GCC** и **GNU Make**.

```sh
make              # всё: bs_tree_test, text_censor, unit_tests
make bs_tree_test # только бенчмарк/демо
make text_censor
make unit_tests   # или: make tests
make clean
```

**Отладочная сборка** (символы для GDB: `-g`, без оптимизаций: `-O0`):

```sh
make clean
make DEBUG=1 all
```

Обычная сборка `make` без `DEBUG=1` не добавляет эти флаги.

## Запуск

**Демо и бенчмарки** (вывод в консоль + при успехе запись в `report/results/`):

```sh
./build/bs_tree_test
```

Файлы: `benchmark_meta.csv`, `benchmark_times.csv`, `benchmark_summary.md`.

Параметры масштаба замеров - константы `BENCH_N`, `BENCH_FIND_OPS`, `BENCH_MIX_ROUNDS` в начале `apps/bs_tree_test.c`.

**Цензор** (первый аргумент `avl` или `rb`, затем словарь, вход, выход; последним можно указать `verbose`):

```sh
./build/text_censor avl data/block_list.txt data/sample_text.txt data/sample_out.txt
./build/text_censor rb  data/block_list.txt data/sample_text.txt data/sample_out.txt verbose
```

Без явного вида дерева используется **AVL**:

```sh
./build/text_censor data/block_list.txt data/sample_text.txt data/sample_out.txt
./build/text_censor data/block_list.txt data/sample_text.txt data/sample_out.txt verbose
```

**Юнит-тесты**:

```sh
./build/unit_tests
```

## Выводы по замерам

Краткий разбор результатов бенчмарков и юнит-тестов см. в **`report/notes.md`**. Цифры в заметке соответствуют последнему локальному прогону `bs_tree_test` (файлы в `report/results/` после запуска).

## Отладка (VS Code / Cursor)

1. Расширение **C/C++** (Microsoft) и **GDB** в `PATH` (тот же toolchain, что и `gcc`).
2. **Run and Debug** - выбрать конфигурацию (например, `text_censor (AVL, sample)`) и **F5**.
3. Перед запуском выполняется задача **`make (debug)`** (`make DEBUG=1 all`).

Файлы: `.vscode/launch.json`, `.vscode/tasks.json`, `.vscode/extensions.json` (рекомендация расширения). Если GDB не находится, укажите полный путь в `miDebuggerPath` в `launch.json`.

После отладки: `make clean && make` (сборка без `-g`/`-O0`).

## Git / GitHub

В корне есть **`.gitignore`**: каталог `build/`, `*.exe`, сгенерированные файлы в `report/results/`, локальные `out_debug.txt` и пр. **`.gitattributes`** задает `text=auto` и тип файлов для диффов.

Первый push (пример):

```sh
git init
git add .
git status   # убедитесь, что build/ и report/results/*.csv не попали
git commit -m "Initial commit: AVL/RB trees, text_censor, benchmarks"
git branch -M main
git remote add origin https://github.com/<user>/<repo>.git
git push -u origin main
```

## Makefile

Сборка без промежуточных `.o`: один вызов `gcc` на каждую цель. Список исходников тестов задается в `Makefile` в правиле `build/unit_tests`. Флаг **`DEBUG=1`** добавляет к `CFLAGS` опции `-g -O0` (см. верх `Makefile`).