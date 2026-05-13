/*
 * Утилита text_censor: загрузка словаря запрещённых слов в сбалансированное BST (AVL или RB),
 * затем потоковая обработка входного файла. Слова в тексте - непрерывные латинские буквы;
 * проверка в словаре - без учёта регистра (как в bs_tree_word_cmp_ci). Совпадение заменяется
 * звёздочками той же длины; остальные байты копируются как есть.
 */
#include "avl_tree.h"
#include "bs_tree_common.h"
#include "rb_tree.h"
#include "tree_stats.h"

#include <stdio.h>
#include <string.h>

/* Колбэк для каждого валидного слова из файла словаря (например avl_insert / rb_insert). */
typedef bs_tree_status_t (*bs_tree_word_sink_fn)(const char *word, void *ctx);

/*
 * Контекст для потоковой цензуры: указатель на дерево и функция поиска с тем же контрактом,
 * что avl_find/rb_find (без учёта регистра).
 */
typedef struct bs_tree_censor_ctx {
    const void *tree;
    bool (*contains_ci)(const void *tree, const char *word);
} bs_tree_censor_ctx;

/* Размер строки при чтении словаря; отдельный лимит на накопленное слово в потоке текста. */
#define BS_TREE_TEXT_LINE_BUF 128
#define BS_TREE_STREAM_WORD_CAP 2048

/* Пропуск остатка строки */
static void censor_skip_rest_of_line(FILE *dict_file) {
    int next_ch;

    while ((next_ch = fgetc(dict_file)) != EOF && next_ch != '\n') {
    }
}

/* В потоке текста словом считаем только латинские буквы; цифры и прочее разрывают слово. */
static bool censor_is_latin_letter(unsigned char letter_uc) {
    return (letter_uc >= 'a' && letter_uc <= 'z') || (letter_uc >= 'A' && letter_uc <= 'Z');
}

/*
 * Построчное чтение словаря: пустые и невалидные строки пропускаются; длинная строка без \n
 * дочитывается до конца строки во входе, чтобы не зациклиться на одном буфере.
 */
static bs_tree_status_t bs_tree_read_dictionary_lines(const char *path, bs_tree_word_sink_fn sink,
                                                      void *ctx) {
    if (path == NULL || sink == NULL) {
        return BS_TREE_ERR_ARGS;
    }

    FILE *dict_file = fopen(path, "rb");
    if (dict_file == NULL) {
        return BS_TREE_ERR_IO;
    }

    char line[BS_TREE_TEXT_LINE_BUF];
    while (fgets(line, (int)sizeof(line), dict_file) != NULL) {
        size_t len = strlen(line);

        if (len + 1U == sizeof(line) && strchr(line, '\n') == NULL) {
            censor_skip_rest_of_line(dict_file);
        }

        bs_tree_chomp_line(line);

        if (line[0] == '\0') {
            continue;
        }

        if (!bs_tree_dict_word_is_valid(line)) {
            continue;
        }

        bs_tree_status_t sink_status = sink(line, ctx);
        if (sink_status != BS_TREE_OK) {
            fclose(dict_file);
            return sink_status;
        }
    }

    if (ferror(dict_file)) {
        fclose(dict_file);
        return BS_TREE_ERR_IO;
    }

    fclose(dict_file);
    return BS_TREE_OK;
}

/*
 * Один проход по входу: накапливаем латинское слово в буфере; при разрыве (не-буква или EOF)
 * либо печатаем звёздочки (если слово есть в дереве), либо исходные символы слова, затем
 * копируем разделитель. При переполнении буфера текущий хвост сбрасывается в выход как есть.
 */
static bs_tree_status_t bs_tree_censor_file_streaming(const char *input_path, const char *output_path,
                                                      bs_tree_censor_ctx *censor) {
    if (input_path == NULL || output_path == NULL || censor == NULL || censor->tree == NULL
        || censor->contains_ci == NULL) {
        return BS_TREE_ERR_ARGS;
    }

    FILE *input_file = fopen(input_path, "rb");
    if (input_file == NULL) {
        return BS_TREE_ERR_IO;
    }

    FILE *output_file = fopen(output_path, "wb");
    if (output_file == NULL) {
        fclose(input_file);
        return BS_TREE_ERR_IO;
    }

    char word[BS_TREE_STREAM_WORD_CAP];
    size_t word_len = 0;

    while (1) {
        int next_ch = fgetc(input_file);
        if (next_ch == EOF) {
            break;
        }
        unsigned char input_byte = (unsigned char)next_ch;

        if (censor_is_latin_letter(input_byte)) {
            if (word_len + 1U >= sizeof(word)) {
                if (fwrite(word, 1, word_len, output_file) != word_len) {
                    fclose(input_file);
                    fclose(output_file);
                    return BS_TREE_ERR_IO;
                }
                word_len = 0;
                word[word_len++] = (char)input_byte;
            } else {
                word[word_len++] = (char)input_byte;
            }
            continue;
        }

        if (word_len > 0U) {
            word[word_len] = '\0';
            if (censor->contains_ci(censor->tree, word)) {
                for (size_t star_idx = 0; star_idx < word_len; star_idx++) {
                    if (fputc('*', output_file) == EOF) {
                        fclose(input_file);
                        fclose(output_file);
                        return BS_TREE_ERR_IO;
                    }
                }
            } else {
                if (fwrite(word, 1, word_len, output_file) != word_len) {
                    fclose(input_file);
                    fclose(output_file);
                    return BS_TREE_ERR_IO;
                }
            }
            word_len = 0;
        }

        if (fputc(next_ch, output_file) == EOF) {
            fclose(input_file);
            fclose(output_file);
            return BS_TREE_ERR_IO;
        }
    }

    /* Обработка последнего слова в буфере. */

    if (word_len > 0U) {
        word[word_len] = '\0';
        if (censor->contains_ci(censor->tree, word)) {
            for (size_t star_idx = 0; star_idx < word_len; star_idx++) {
                if (fputc('*', output_file) == EOF) {
                    fclose(input_file);
                    fclose(output_file);
                    return BS_TREE_ERR_IO;
                }
            }
        } else {
            if (fwrite(word, 1, word_len, output_file) != word_len) {
                fclose(input_file);
                fclose(output_file);
                return BS_TREE_ERR_IO;
            }
        }
    }

    if (ferror(input_file)) {
        fclose(input_file);
        fclose(output_file);
        return BS_TREE_ERR_IO;
    }

    fclose(input_file);
    if (fflush(output_file) != 0 || ferror(output_file)) {
        fclose(output_file);
        return BS_TREE_ERR_IO;
    }
    fclose(output_file);
    return BS_TREE_OK;
}

/* Справка и связка с конкретным видом дерева */
static void print_usage(FILE *usage_stream, const char *program_name) {
    if (usage_stream == NULL) {
        return;
    }
    fprintf(usage_stream,
            "Usage: %s [avl|rb] <dict_path> <input_path> <output_path> [verbose]\n"
            "  Вид дерева: первый аргумент avl или rb; если его нет - используется avl (<dict_path> = argv[1]).\n",
            (program_name != NULL) ? program_name : "text_censor");
}

/* Вставка слова в дерево */
static bs_tree_status_t dict_sink_avl(const char *word, void *ctx) {
    return avl_insert((avl_tree_t *)ctx, word);
}

/* Поиск словав  дереве */
static bool censor_contains_avl(const void *tree, const char *word) {
    return avl_find((const avl_tree_t *)tree, word);
}

static bs_tree_status_t dict_sink_rb(const char *word, void *ctx) {
    return rb_insert((rb_tree_t *)ctx, word);
}

static bool censor_contains_rb(const void *tree, const char *word) {
    return rb_find((const rb_tree_t *)tree, word);
}

/*
 * Общий сценарий для AVL/RB: создать дерево, загрузить словарь, прогнать поток, при verbose
 * вывести счётчики операций, освободить память.
 */
static int run_censor_avl(const char *dict_path, const char *in_path, const char *out_path,
                          bool verbose) {
    bs_tree_stats_t stats;
    bs_tree_stats_init(&stats, verbose);

    avl_tree_t *tree = avl_create(verbose ? &stats : NULL);
    if (tree == NULL) {
        fprintf(stderr, "text_censor: не удалось создать AVL\n");
        return 1;
    }

    bs_tree_status_t status = bs_tree_read_dictionary_lines(dict_path, dict_sink_avl, tree);
    if (status != BS_TREE_OK) {
        fprintf(stderr, "text_censor: ошибка чтения словаря\n");
        avl_destroy(tree);
        return 1;
    }

    bs_tree_censor_ctx cctx;
    cctx.tree = tree;
    cctx.contains_ci = censor_contains_avl;

    status = bs_tree_censor_file_streaming(in_path, out_path, &cctx);
    if (status != BS_TREE_OK) {
        fprintf(stderr, "text_censor: ошибка обработки текста\n");
        avl_destroy(tree);
        return 1;
    }

    if (verbose) {
        bs_tree_stats_print(stderr, &stats, "text_censor_avl");
    }

    avl_destroy(tree);
    return 0;
}

/* Запуск цензуры для RB дерева */
static int run_censor_rb(const char *dict_path, const char *in_path, const char *out_path,
                         bool verbose) {
    bs_tree_stats_t stats;
    bs_tree_stats_init(&stats, verbose);

    rb_tree_t *tree = rb_create(verbose ? &stats : NULL);
    if (tree == NULL) {
        fprintf(stderr, "text_censor: не удалось создать RB-дерево\n");
        return 1;
    }

    bs_tree_status_t status = bs_tree_read_dictionary_lines(dict_path, dict_sink_rb, tree);
    if (status != BS_TREE_OK) {
        fprintf(stderr, "text_censor: ошибка чтения словаря\n");
        rb_destroy(tree);
        return 1;
    }

    bs_tree_censor_ctx cctx;
    cctx.tree = tree;
    cctx.contains_ci = censor_contains_rb;

    status = bs_tree_censor_file_streaming(in_path, out_path, &cctx);
    if (status != BS_TREE_OK) {
        fprintf(stderr, "text_censor: ошибка обработки текста\n");
        rb_destroy(tree);
        return 1;
    }

    if (verbose) {
        bs_tree_stats_print(stderr, &stats, "text_censor_rb");
    }

    rb_destroy(tree);
    return 0;
}

/*
 * Разбор argv: первый аргумент может быть avl или rb;
 * иначе - формат без префикса, всегда AVL. Флаг verbose - последний аргумент, строка "verbose".
 */
int main(int argc, char **argv) {
    bool use_rb = false;
    const char *dict_path;
    const char *in_path;
    const char *out_path;
    bool verbose;

    if (argc >= 2 && strcmp(argv[1], "rb") == 0) {
        use_rb = true;
        if (argc != 5 && argc != 6) {
            print_usage(stderr, (argc > 0) ? argv[0] : "text_censor");
            return 1;
        }
        dict_path = argv[2];
        in_path = argv[3];
        out_path = argv[4];
        verbose = (argc == 6);
        if (verbose && strcmp(argv[5], "verbose") != 0) {
            print_usage(stderr, argv[0]);
            return 1;
        }
    } else if (argc >= 2 && strcmp(argv[1], "avl") == 0) {
        use_rb = false;
        if (argc != 5 && argc != 6) {
            print_usage(stderr, (argc > 0) ? argv[0] : "text_censor");
            return 1;
        }
        dict_path = argv[2];
        in_path = argv[3];
        out_path = argv[4];
        verbose = (argc == 6);
        if (verbose && strcmp(argv[5], "verbose") != 0) {
            print_usage(stderr, argv[0]);
            return 1;
        }
    } else {
        /* Совместимость: без явного вида дерева - AVL, argv[1]=словарь. */
        if (argc < 4 || argc > 5) {
            print_usage(stderr, (argc > 0) ? argv[0] : "text_censor");
            return 1;
        }
        use_rb = false;
        dict_path = argv[1];
        in_path = argv[2];
        out_path = argv[3];
        verbose = (argc == 5);
        if (verbose && strcmp(argv[4], "verbose") != 0) {
            print_usage(stderr, argv[0]);
            return 1;
        }
    }

    if (use_rb) {
        return run_censor_rb(dict_path, in_path, out_path, verbose);
    }
    return run_censor_avl(dict_path, in_path, out_path, verbose);
}
