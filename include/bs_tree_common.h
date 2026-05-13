#ifndef BS_TREE_COMMON_H
#define BS_TREE_COMMON_H

/*
 * Общие соглашения для AVL/RB и утилит (text_censor, тесты): коды ошибок, сравнение ключей
 * без учёта регистра, проверка слов словаря, работа со строками в куче.
 */

#include <stdbool.h>
#include <stddef.h>

/* Слова в словаре - только латиница, не длиннее этого числа. */
#define BS_TREE_DICT_WORD_MAX_LEN 10

/* Каталог для CSV/Markdown отчётов бенчмарка (должен существовать до записи). */
#define BS_TREE_REPORT_RESULTS_DIR "report/results"

/* Унифицированные коды статуса функций проекта. */
typedef enum {
    BS_TREE_OK = 0,
    BS_TREE_ERR_ALLOC = 1,
    BS_TREE_ERR_IO = 2,
    BS_TREE_ERR_ARGS = 3,
    BS_TREE_ERR_STATE = 4,
    BS_TREE_ERR_NOT_FOUND = 5,
    BS_TREE_ERR_NOT_IMPLEMENTED = 6
} bs_tree_status_t;

/*
 * Сравнение строк без учёта регистра (латинские буквы и прочие символы через tolower).
 * NULL меньше любой не-NULL строки; два NULL равны.
 */
int bs_tree_word_cmp_ci(const char *left, const char *right);

/* Приведение строки к нижнему регистру на месте. */
void bs_tree_str_tolower_ascii(char *ascii_text);

/*
 * Слово подходит для словаря: непустое, длина не больше BS_TREE_DICT_WORD_MAX_LEN,
 * только символы латинского алфавита A-Z / a-z.
 */
bool bs_tree_dict_word_is_valid(const char *word);

/*
 * Копия строки в куче. При успехе *out указывает на выделенный буфер (нужен free).
 * При ошибке *out == NULL.
 */
bs_tree_status_t bs_tree_strdup(const char *src, char **out);

/*
 * Убирает с конца буфера символы перевода строки (\n, \r).
 * Модифицируется на месте.
 */
void bs_tree_chomp_line(char *line_buf);

#endif /* BS_TREE_COMMON_H */
