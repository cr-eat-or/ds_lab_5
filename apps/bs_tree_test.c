/*
 * Демонстрационная программа bs_tree_test: пошаговые демо малых деревьев,
 * примеры verbose-статистики, затем микробенчмарки AVL vs RB (вставка, поиск, смешанная нагрузка).
 * Результаты дополнительно пишутся в каталог report/results (CSV и краткая сводка в Markdown).
 */
#include "avl_tree.h"
#include "rb_tree.h"
#include "tree_stats.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define BENCH_ROW_CAP 16

/* Параметры нагрузки: размер N, число поисков, число раундов смешанного сценария. */
enum {
    BENCH_N = 2500000U,
    BENCH_FIND_OPS = 5000000U,
    BENCH_MIX_ROUNDS = 5000000U
};

/* Имена реализаций в выводе и CSV. */
#define BENCH_IMPL_AVL "AVL"
#define BENCH_IMPL_RB "RB"

/* Время процессора между двумя отметками clock() в миллисекундах. */
static double bench_cpu_ms(clock_t start_ticks, clock_t end_ticks) {
    if (end_ticks < start_ticks) {
        return 0.0;
    }
    return (double)(end_ticks - start_ticks) * 1000.0 / (double)CLOCKS_PER_SEC;
}

/* Одна строка замера для выгрузки в CSV. */
typedef struct bench_row {
    const char *scenario_id;
    const char *scenario_name;
    const char *implementation;
    double time_ms;
} bench_row_t;

/* Буфер для замеров */
static bench_row_t g_bench_rows[BENCH_ROW_CAP];
static size_t g_bench_row_count;

/* Очистка буфера замеров */
static void bench_rows_clear(void) {
    g_bench_row_count = 0;
}

/* Добавление замера в буфер */
static void bench_row_push(const char *scen_id, const char *scen_name, const char *impl_name,
                           double time_ms) {
    if (g_bench_row_count >= BENCH_ROW_CAP) {
        return;
    }
    g_bench_rows[g_bench_row_count].scenario_id = scen_id;
    g_bench_rows[g_bench_row_count].scenario_name = scen_name;
    g_bench_rows[g_bench_row_count].implementation = impl_name;
    g_bench_rows[g_bench_row_count].time_ms = time_ms;
    g_bench_row_count++;
}


/* Ключ как десятичная строка. */
static void key_from_index(char *buf, size_t cap, unsigned key_index) {
    snprintf(buf, cap, "%u", key_index);
}

/* Заполнение массива порядка вставки. */
static void perm_fill_identity(unsigned *perm, size_t perm_len) {
    for (size_t perm_idx = 0; perm_idx < perm_len; perm_idx++) {
        perm[perm_idx] = (unsigned)perm_idx;
    }
}

/* Перемешивание порядка вставки. Алгоритм Фишера-Йетса, ЛКГ. */
static void perm_shuffle(unsigned *perm, size_t perm_len, unsigned seed) {
    for (size_t remain = perm_len; remain > 1U; remain--) {
        size_t pick = (size_t)((seed = seed * 1103515245U + 12345U) % (unsigned)remain);
        unsigned swap_tmp = perm[remain - 1U];
        perm[remain - 1U] = perm[pick];
        perm[pick] = swap_tmp;
    }
}

/* Запись CSV/Markdown в report/results (UTF-8 BOM) */
static void csv_write_utf8_bom(FILE *csv_file) {
    const unsigned char bom[] = { 0xEF, 0xBB, 0xBF };

    (void)fwrite(bom, 1, sizeof bom, csv_file);
}

/* Запись строки в CSV */
static void csv_write_quoted_field(FILE *csv_file, const char *field) {
    fputc('"', csv_file);
    if (field != NULL) {
        for (; *field != '\0'; field++) {
            if (*field == '"') {
                fputc('"', csv_file);
            }
            fputc(*field, csv_file);
        }
    }
    fputc('"', csv_file);
}

/* Запись метаданных в CSV */
static void write_benchmark_meta_csv(void) {
    FILE *meta_file = fopen(BS_TREE_REPORT_RESULTS_DIR "/benchmark_meta.csv", "wb");
    if (meta_file == NULL) {
        return;
    }
    csv_write_utf8_bom(meta_file);
    fprintf(meta_file, "parameter,value\n");
    fprintf(meta_file, "bench_N,%d\n", BENCH_N);
    fprintf(meta_file, "bench_find_ops,%d\n", BENCH_FIND_OPS);
    fprintf(meta_file, "bench_mix_rounds,%d\n", BENCH_MIX_ROUNDS);
    fprintf(meta_file, "timer,standard_clock()\n");
    fclose(meta_file);
}

/* Запись времени в CSV */
static void write_benchmark_times_csv(void) {
    FILE *times_file = fopen(BS_TREE_REPORT_RESULTS_DIR "/benchmark_times.csv", "wb");

    if (times_file == NULL) {
        return;
    }
    csv_write_utf8_bom(times_file);
    fprintf(times_file, "scenario_id,scenario,implementation,time_ms\n");
    for (size_t row_idx = 0; row_idx < g_bench_row_count; row_idx++) {
        fprintf(times_file, "%s,", g_bench_rows[row_idx].scenario_id);
        csv_write_quoted_field(times_file, g_bench_rows[row_idx].scenario_name);
        fprintf(times_file, ",");
        csv_write_quoted_field(times_file, g_bench_rows[row_idx].implementation);
        fprintf(times_file, ",%.2f\n", g_bench_rows[row_idx].time_ms);
    }
    fclose(times_file);
}

/* Сводная таблица для markdown файла. */
static void write_benchmark_summary_md(void) {
    FILE *summary_file = fopen(BS_TREE_REPORT_RESULTS_DIR "/benchmark_summary.md", "wb");

    if (summary_file == NULL) {
        return;
    }
    fputs("# Сводка замеров (AVL vs RB)\n\n", summary_file);
    fputs("Сгенерировано `bs_tree_test`. Время в миллисекундах.\n\n", summary_file);
    fputs("| scenario_id | Сценарий | AVL (мс) | RB (мс) |\n", summary_file);
    fputs("|:---|:---|---:|---:|\n", summary_file);
    for (size_t pair_idx = 0; pair_idx + 1U < g_bench_row_count; pair_idx += 2U) {
        fprintf(summary_file, "| %s | %s | %.2f | %.2f |\n",
                g_bench_rows[pair_idx].scenario_id,
                g_bench_rows[pair_idx].scenario_name,
                g_bench_rows[pair_idx].time_ms,
                g_bench_rows[pair_idx + 1U].time_ms);
    }
    fclose(summary_file);
}

/* Запись артефактов в отчет */
static void write_benchmark_artifacts(void) {
    write_benchmark_meta_csv();
    write_benchmark_times_csv();
    write_benchmark_summary_md();
    printf("\nФайлы отчёта: %s/benchmark_meta.csv, benchmark_times.csv, benchmark_summary.md\n",
           BS_TREE_REPORT_RESULTS_DIR);
}

/* Демо: те же 10 ключей для AVL и RB (вставка, поиск ci, печать, удаление) */
static void demo_small_tree_avl(void) {
    static const char *const demo_keys[] = {
        "antelope", "bear", "cat", "dog", "fox",
        "goat", "hawk", "ibex", "jackal", "koala"
    };
    const size_t demo_key_count = sizeof demo_keys / sizeof demo_keys[0];

    printf("-- %s --\n", BENCH_IMPL_AVL);
    puts("\tШаг 0: создаём пустое AVL-дерево.");
    avl_tree_t *tree = avl_create(NULL);
    if (tree == NULL) {
        puts("\tОшибка: не удалось выделить дерево.");
        return;
    }

    for (size_t key_idx = 0; key_idx < demo_key_count; key_idx++) {
        printf("\tШаг %zu: вставляем ключ \"%s\".\n", key_idx + 1U, demo_keys[key_idx]);
        avl_insert(tree, demo_keys[key_idx]);
    }

    printf("\tТекущее состояние: размер (число узлов) = %zu, высота = %zu.\n", avl_size(tree),
           avl_height(tree));
    puts("\tИщем \"Cat\" - сравнение без учёта регистра; ключ \"cat\" уже в дереве.");
    printf("\tРезультат поиска: ключ %s.\n", avl_find(tree, "Cat") ? "найден" : "не найден");

    puts("\tПечать дерева (preorder: узел - левое - правое), отступ по глубине:");
    avl_print(tree);

    puts("\tУдаляем узел с ключом \"cat\".");
    avl_delete(tree, "cat");
    puts("\tСнова ищем \"cat\" - узел должен отсутствовать.");
    printf("\tРезультат поиска: ключ %s.\n", avl_find(tree, "cat") ? "найден" : "не найден");

    puts("\tОсвобождаем дерево.");
    avl_destroy(tree);
}

static void demo_small_tree_rb(void) {
    static const char *const demo_keys[] = {
        "antelope", "bear", "cat", "dog", "fox",
        "goat", "hawk", "ibex", "jackal", "koala"
    };
    const size_t demo_key_count = sizeof demo_keys / sizeof demo_keys[0];

    printf("-- %s --\n", BENCH_IMPL_RB);
    puts("\tШаг 0: создаём пустое красно-чёрное дерево.");
    rb_tree_t *tree = rb_create(NULL);
    if (tree == NULL) {
        puts("\tОшибка: не удалось выделить дерево.");
        return;
    }

    for (size_t key_idx = 0; key_idx < demo_key_count; key_idx++) {
        printf("\tШаг %zu: вставляем ключ \"%s\".\n", key_idx + 1U, demo_keys[key_idx]);
        rb_insert(tree, demo_keys[key_idx]);
    }

    printf("\tТекущее состояние: размер (число узлов) = %zu, высота = %zu.\n", rb_size(tree),
           rb_height(tree));
    puts("\tИщем \"Cat\" - сравнение без учёта регистра; ключ \"cat\" уже в дереве.");
    printf("\tРезультат поиска: ключ %s.\n", rb_find(tree, "Cat") ? "найден" : "не найден");

    puts("\tПечать дерева (preorder: узел - левое - правое), отступ по глубине:");
    rb_print(tree);

    puts("\tУдаляем узел с ключом \"cat\".");
    rb_delete(tree, "cat");
    puts("\tСнова ищем \"cat\" - узел должен отсутствовать.");
    printf("\tРезультат поиска: ключ %s.\n", rb_find(tree, "cat") ? "найден" : "не найден");

    puts("\tОсвобождаем дерево.");
    rb_destroy(tree);
}

/* Бенчмарки: только вставка / поиск по готовому дереву / смешанные операции */
static double bench_insert_perm_avl(const unsigned *perm, size_t key_count) {
    avl_tree_t *tree = avl_create(NULL);
    if (tree == NULL) {
        return -1.0;
    }

    char buf[32];
    clock_t bench_start = clock();
    for (size_t ins_idx = 0; ins_idx < key_count; ins_idx++) {
        key_from_index(buf, sizeof buf, perm[ins_idx]);
        avl_insert(tree, buf);
    }
    clock_t bench_end = clock();

    avl_destroy(tree);
    return bench_cpu_ms(bench_start, bench_end);
}

/* Вставка в случайном порядке */
static double bench_insert_perm_rb(const unsigned *perm, size_t key_count) {
    rb_tree_t *tree = rb_create(NULL);
    if (tree == NULL) {
        return -1.0;
    }

    char buf[32];
    clock_t bench_start = clock();
    for (size_t ins_idx = 0; ins_idx < key_count; ins_idx++) {
        key_from_index(buf, sizeof buf, perm[ins_idx]);
        rb_insert(tree, buf);
    }
    clock_t bench_end = clock();

    rb_destroy(tree);
    return bench_cpu_ms(bench_start, bench_end);
}

/* Поиск после вставки */
static double bench_search_after_build_avl(const unsigned *perm, size_t key_count,
                                           unsigned find_ops) {
    avl_tree_t *tree = avl_create(NULL);
    if (tree == NULL) {
        return -1.0;
    }

    char buf[32];
    for (size_t key_idx = 0; key_idx < key_count; key_idx++) {
        key_from_index(buf, sizeof buf, perm[key_idx]);
        avl_insert(tree, buf);
    }

    clock_t bench_start = clock();
    for (unsigned find_idx = 0; find_idx < find_ops; find_idx++) {
        key_from_index(buf, sizeof buf, perm[find_idx % key_count]);
        avl_find(tree, buf);
    }
    clock_t bench_end = clock();

    avl_destroy(tree);
    return bench_cpu_ms(bench_start, bench_end);
}

static double bench_search_after_build_rb(const unsigned *perm, size_t key_count,
                                          unsigned find_ops) {
    rb_tree_t *tree = rb_create(NULL);
    if (tree == NULL) {
        return -1.0;
    }

    char buf[32];
    for (size_t key_idx = 0; key_idx < key_count; key_idx++) {
        key_from_index(buf, sizeof buf, perm[key_idx]);
        rb_insert(tree, buf);
    }

    clock_t bench_start = clock();
    for (unsigned find_idx = 0; find_idx < find_ops; find_idx++) {
        key_from_index(buf, sizeof buf, perm[find_idx % key_count]);
        rb_find(tree, buf);
    }
    clock_t bench_end = clock();

    rb_destroy(tree);
    return bench_cpu_ms(bench_start, bench_end);
}

/*
 * Смешанный сценарий: дерево уже из N случайных ключей; циклы - поиск, вставка нового ключа,
 * удаление существующего (индекс из перестановки).
 */
static double bench_mixed_avl(unsigned *perm, size_t key_count) {
    avl_tree_t *tree = avl_create(NULL);
    if (tree == NULL) {
        return -1.0;
    }

    char buf[32];
    char extra[32];
    unsigned next_new = (unsigned)key_count;

    for (size_t build_idx = 0; build_idx < key_count; build_idx++) {
        key_from_index(buf, sizeof buf, perm[build_idx]);
        avl_insert(tree, buf);
    }
    
    clock_t bench_start = clock();
    for (unsigned round_idx = 0; round_idx < BENCH_MIX_ROUNDS; round_idx++) {
        unsigned mix_roll = (round_idx * 7919u + 37u) % 10u;

        if (mix_roll < 5U) {
            key_from_index(buf, sizeof buf, perm[round_idx % key_count]);
            avl_find(tree, buf);
        } else if (mix_roll < 8U) {
            key_from_index(extra, sizeof extra, next_new++);
            avl_insert(tree, extra);
        } else {
            key_from_index(buf, sizeof buf, perm[round_idx % key_count]);
            avl_delete(tree, buf);
        }
    }
    clock_t bench_end = clock();

    avl_destroy(tree);
    return bench_cpu_ms(bench_start, bench_end);
}

static double bench_mixed_rb(unsigned *perm, size_t key_count) {
    rb_tree_t *tree = rb_create(NULL);
    if (tree == NULL) {
        return -1.0;
    }

    char buf[32];
    char extra[32];
    unsigned next_new = (unsigned)key_count;

    for (size_t build_idx = 0; build_idx < key_count; build_idx++) {
        key_from_index(buf, sizeof buf, perm[build_idx]);
        rb_insert(tree, buf);
    }

    clock_t bench_start = clock();
    for (unsigned round_idx = 0; round_idx < BENCH_MIX_ROUNDS; round_idx++) {
        unsigned mix_roll = (round_idx * 7919u + 37u) % 10u;

        if (mix_roll < 5U) {
            key_from_index(buf, sizeof buf, perm[round_idx % key_count]);
            rb_find(tree, buf);
        } else if (mix_roll < 8U) {
            key_from_index(extra, sizeof extra, next_new++);
            rb_insert(tree, extra);
        } else {
            key_from_index(buf, sizeof buf, perm[round_idx % key_count]);
            rb_delete(tree, buf);
        }
    }
    clock_t bench_end = clock();

    rb_destroy(tree);
    return bench_cpu_ms(bench_start, bench_end);
}

/* Запуск бенчмарков */
static void run_benchmarks(void) {
    const char *test1 = "Вставка в случайном порядке (уникальные ключи 0..N-1)";
    const char *test2 = "Вставка в отсортированном порядке (стресс для наивного BST)";
    const char *test3 = "Преобладание поиска после случайной сборки дерева";
    const char *test4 = "Смешанный сценарий (поиск / вставка / удаление, 50%% / 30%% / 20%%)";

    unsigned *perm = (unsigned *)malloc(sizeof(unsigned) * (size_t)BENCH_N);
    if (perm == NULL) {
        puts("Ошибка: не удалось выделить память под перестановку.");
        return;
    }

    bench_rows_clear();

    printf("Параметры: N=%d вставок; поисков в сценарии «поиск» = %d; раундов «смешанный» = %d\n\n",
           BENCH_N, BENCH_FIND_OPS, BENCH_MIX_ROUNDS);

    puts("1) Вставка в случайном порядке (уникальные ключи 0..N-1):");
    perm_fill_identity(perm, (size_t)BENCH_N);
    perm_shuffle(perm, (size_t)BENCH_N, 2463534242U);

    double time_avl_ms = bench_insert_perm_avl(perm, (size_t)BENCH_N);
    double time_rb_ms = bench_insert_perm_rb(perm, (size_t)BENCH_N);

    printf("\t%-10s  %8.2f ms\n", BENCH_IMPL_AVL, time_avl_ms);
    printf("\t%-10s  %8.2f ms\n", BENCH_IMPL_RB, time_rb_ms);
    bench_row_push("random_insert", test1, BENCH_IMPL_AVL, time_avl_ms);
    bench_row_push("random_insert", test1, BENCH_IMPL_RB, time_rb_ms);

    puts("\n2) Вставка в отсортированном порядке (стресс для несбалансированного BST):");
    perm_fill_identity(perm, (size_t)BENCH_N);

    time_avl_ms = bench_insert_perm_avl(perm, (size_t)BENCH_N);
    time_rb_ms = bench_insert_perm_rb(perm, (size_t)BENCH_N);

    printf("\t%-10s  %8.2f ms\n", BENCH_IMPL_AVL, time_avl_ms);
    printf("\t%-10s  %8.2f ms\n", BENCH_IMPL_RB, time_rb_ms);
    bench_row_push("sorted_insert", test2, BENCH_IMPL_AVL, time_avl_ms);
    bench_row_push("sorted_insert", test2, BENCH_IMPL_RB, time_rb_ms);

    puts("\n3) Преобладание поиска (после случайной сборки дерева):");
    perm_fill_identity(perm, (size_t)BENCH_N);
    perm_shuffle(perm, (size_t)BENCH_N, 987654321U);

    time_avl_ms = bench_search_after_build_avl(perm, (size_t)BENCH_N, BENCH_FIND_OPS);
    time_rb_ms = bench_search_after_build_rb(perm, (size_t)BENCH_N, BENCH_FIND_OPS);

    printf("\t%-10s  %8.2f ms\n", BENCH_IMPL_AVL, time_avl_ms);
    printf("\t%-10s  %8.2f ms\n", BENCH_IMPL_RB, time_rb_ms);
    bench_row_push("search_heavy", test3, BENCH_IMPL_AVL, time_avl_ms);
    bench_row_push("search_heavy", test3, BENCH_IMPL_RB, time_rb_ms);

    puts("\n4) Смешанный сценарий (поиск / вставка / удаление, доли ~50%% / 30%% / 20%%):");
    perm_fill_identity(perm, (size_t)BENCH_N);
    perm_shuffle(perm, (size_t)BENCH_N, 1357924680U);
    time_avl_ms = bench_mixed_avl(perm, (size_t)BENCH_N);
    perm_fill_identity(perm, (size_t)BENCH_N);
    perm_shuffle(perm, (size_t)BENCH_N, 1357924680U);
    time_rb_ms = bench_mixed_rb(perm, (size_t)BENCH_N);
    printf("\t%-10s  %8.2f ms\n", BENCH_IMPL_AVL, time_avl_ms);
    printf("\t%-10s  %8.2f ms\n", BENCH_IMPL_RB, time_rb_ms);
    bench_row_push("mixed_ops", test4, BENCH_IMPL_AVL, time_avl_ms);
    bench_row_push("mixed_ops", test4, BENCH_IMPL_RB, time_rb_ms);

    free(perm);
    write_benchmark_artifacts();
}

/* Демо счётчиков: несколько вставок + find, печать bs_tree_stats_print */
static void demo_verbose_stats_avl(void) {
    bs_tree_stats_t stats;

    puts("\n=== Пример verbose-статистики (AVL) ===");
    puts("Счётчики включены: фиксируются пользовательские вызовы (insert/find/...) и");
    puts("служебная работа балансировки (повороты, пересчёт метаданных и т.д.).\n");

    bs_tree_stats_init(&stats, true);
    avl_tree_t *tree = avl_create(&stats);
    if (tree == NULL) {
        puts("\tОшибка: не удалось создать AVL с блоком статистики.");
        return;
    }

    puts("\tДействие: вставка \"alpha\" - первый узел, дерево из одного ключа.");
    avl_insert(tree, "alpha");
    puts("\tДействие: вставка \"beta\" - ключ больше \"alpha\", уходит в правое поддерево.");
    avl_insert(tree, "beta");
    puts("\tДействие: вставка \"gamma\" - может потребоваться балансировка (ротации).");
    avl_insert(tree, "gamma");
    puts("\tДействие: вставка \"delta\" - расширяем дерево четвёртым ключом.");
    avl_insert(tree, "delta");
    puts("\tДействие: вставка \"epsilon\" - пятый ключ; итого пять узлов для наглядности.");
    avl_insert(tree, "epsilon");
    puts("\tДействие: поиск \"beta\" - обход без изменения структуры; счётчик find увеличится.");
    avl_find(tree, "beta");

    puts("\n\tСводка счётчиков после перечисленных операций:");
    bs_tree_stats_print(stdout, &stats, "demo_avl");
    avl_destroy(tree);
}

static void demo_verbose_stats_rb(void) {
    bs_tree_stats_t stats;

    puts("\n=== Пример verbose-статистики (красно-чёрное дерево) ===");
    puts("Тот же сценарий, что и для AVL, чтобы можно было сравнить число поворотов,");
    puts("перекрашиваний и прочих служебных операций у RB.\n");

    bs_tree_stats_init(&stats, true);
    rb_tree_t *tree = rb_create(&stats);
    if (tree == NULL) {
        puts("\tОшибка: не удалось создать RB-дерево с блоком статистики.");
        return;
    }

    puts("\tДействие: вставка \"alpha\" - первый узел, дерево из одного ключа.");
    rb_insert(tree, "alpha");
    puts("\tДействие: вставка \"beta\" - ключ больше \"alpha\", уходит в правое поддерево.");
    rb_insert(tree, "beta");
    puts("\tДействие: вставка \"gamma\" - баланс RB через перекраску и/или вращения.");
    rb_insert(tree, "gamma");
    puts("\tДействие: вставка \"delta\" - расширяем дерево четвёртым ключом.");
    rb_insert(tree, "delta");
    puts("\tДействие: вставка \"epsilon\" - пятый ключ; итого пять узлов для наглядности.");
    rb_insert(tree, "epsilon");
    puts("\tДействие: поиск \"beta\" - обход без изменения структуры; счётчик find увеличится.");
    rb_find(tree, "beta");

    puts("\n\tСводка счётчиков после перечисленных операций:");
    bs_tree_stats_print(stdout, &stats, "demo_rb");
    rb_destroy(tree);
}

/* Точка входа: демо -> статистика -> тяжёлые замеры и файлы отчёта. */
int main(void) {
    puts("Сравнение AVL и красно-чёрного дерева\n");
    puts("=== Демонстрация операций (малые деревья) ===\n");
    demo_small_tree_avl();
    putchar('\n');
    demo_small_tree_rb();

    demo_verbose_stats_avl();
    demo_verbose_stats_rb();

    puts("\n=== Замеры времени (clock(), процессорное время) ===\n");
    run_benchmarks();

    puts("\nГотово. Смотрите также CSV и сводную таблицу в " BS_TREE_REPORT_RESULTS_DIR ".");
    return 0;
}
