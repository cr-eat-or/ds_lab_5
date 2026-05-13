/* Модуль bs_tree_common: общие типы и утилиты для деревьев и text_censor. */
#include "bs_tree_common.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

/* Сравнение и нормализация строк (латиница, tolower) */
int bs_tree_word_cmp_ci(const char *left, const char *right) {
    if (left == NULL || right == NULL) {
        /* Для NULL-указателей используем стабильный порядок сравнения. */
        if (left == right) {
            return 0;
        }
        return (left == NULL) ? -1 : 1;
    }

    /* Посимвольное сравнение в нижнем регистре. */
    while (*left != '\0' && *right != '\0') {
        unsigned char left_uc = (unsigned char)tolower((unsigned char)*left);
        unsigned char right_uc = (unsigned char)tolower((unsigned char)*right);
        if (left_uc != right_uc) {
            return (int)left_uc - (int)right_uc;
        }
        ++left;
        ++right;
    }

    {
        unsigned char left_uc = (unsigned char)tolower((unsigned char)*left);
        unsigned char right_uc = (unsigned char)tolower((unsigned char)*right);
        return (int)left_uc - (int)right_uc;
    }
}

/* Приведение строки к нижнему регистру на месте */
void bs_tree_str_tolower_ascii(char *ascii_text) {
    if (ascii_text == NULL) {
        return;
    }

    while (*ascii_text != '\0') {
        *ascii_text = (char)tolower((unsigned char)*ascii_text);
        ++ascii_text;
    }
}

/* Ограничения словаря: непустая строка, только A-Z/a-z, длина ≤ BS_TREE_DICT_WORD_MAX_LEN. */
bool bs_tree_dict_word_is_valid(const char *word) {
    size_t len = 0;

    if (word == NULL) {
        return false;
    }

    while (word[len] != '\0') {
        unsigned char letter_uc = (unsigned char)word[len];

        if (len >= (size_t)BS_TREE_DICT_WORD_MAX_LEN) {
            return false;
        }
        if (!((letter_uc >= 'a' && letter_uc <= 'z') || (letter_uc >= 'A' && letter_uc <= 'Z'))) {
            return false;
        }
        ++len;
    }

    return len > 0;
}

/* Дублирование строки в malloc-буфер; вызывающий обязан free(*out) при успехе. */
bs_tree_status_t bs_tree_strdup(const char *src, char **out) {
    size_t src_len;
    char *copy;

    if (out == NULL) {
        return BS_TREE_ERR_ARGS;
    }
    *out = NULL;

    if (src == NULL) {
        return BS_TREE_ERR_ARGS;
    }

    src_len = strlen(src);
    copy = malloc(src_len + 1);
    if (copy == NULL) {
        return BS_TREE_ERR_ALLOC;
    }

    memcpy(copy, src, src_len + 1);
    *out = copy;
    return BS_TREE_OK;
}

/* Убираем завершающие \n / \r после fgets - удобно для построчного словаря. */
void bs_tree_chomp_line(char *line_buf) {
    size_t tail_len;

    if (line_buf == NULL) {
        return;
    }

    tail_len = strlen(line_buf);
    while (tail_len > 0) {
        char tail_char = line_buf[tail_len - 1];

        if (tail_char != '\n' && tail_char != '\r') {
            break;
        }
        line_buf[tail_len - 1] = '\0';
        --tail_len;
    }
}
