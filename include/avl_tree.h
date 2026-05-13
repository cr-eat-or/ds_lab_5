#ifndef AVL_TREE_H
#define AVL_TREE_H

/*
 * Публичный API AVL-дерева строк: высота в узле, балансировка после вставки/удаления,
 * ключи хранятся в узле (гибкий массив char). Порядок - bs_tree_word_cmp_ci.
 */

#include <stdbool.h>
#include <stddef.h>

#include "bs_tree_common.h"
#include "tree_stats.h"

/* Непрозрачный тип AVL-дерева. */
typedef struct avl_tree avl_tree_t;

/* Создание/удаление экземпляра дерева (порядок ключей - bs_tree_word_cmp_ci). */
avl_tree_t *avl_create(bs_tree_stats_t *stats);
void avl_destroy(avl_tree_t *tree);

/* Базовые операции над деревом. */
bs_tree_status_t avl_insert(avl_tree_t *tree, const char *word);
bs_tree_status_t avl_delete(avl_tree_t *tree, const char *word);
bool avl_find(const avl_tree_t *tree, const char *word);

/* Информационные операции. */
size_t avl_size(const avl_tree_t *tree);
size_t avl_height(const avl_tree_t *tree);
void avl_print(const avl_tree_t *tree);

#endif /* AVL_TREE_H */
