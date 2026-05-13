#ifndef RB_TREE_H
#define RB_TREE_H

#include <stdbool.h>
#include <stddef.h>

#include "bs_tree_common.h"
#include "tree_stats.h"

/*
 * Непрозрачный тип красно-чёрного дерева (классические инварианты, цвет в узле,
 * восстановление после вставки/удаления).
 */
typedef struct rb_tree rb_tree_t;

/* Создание/удаление экземпляра дерева (порядок ключей - bs_tree_word_cmp_ci). */
rb_tree_t *rb_create(bs_tree_stats_t *stats);
void rb_destroy(rb_tree_t *tree);

/* Базовые операции над деревом. */
bs_tree_status_t rb_insert(rb_tree_t *tree, const char *word);
bs_tree_status_t rb_delete(rb_tree_t *tree, const char *word);
bool rb_find(const rb_tree_t *tree, const char *word);

/* Информационные операции. */
size_t rb_size(const rb_tree_t *tree);
size_t rb_height(const rb_tree_t *tree);
void rb_print(const rb_tree_t *tree);

#endif /* RB_TREE_H */
