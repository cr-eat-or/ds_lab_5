#ifndef TREE_STATS_H
#define TREE_STATS_H

/*
 * Опциональные счётчики для демонстраций и отладки: сколько раз вызывали публичные методы дерева
 * и сколько раз сработали внутренние шаги (повороты, балансировка, перекраска и т.д.).
 */

#include <stdbool.h>
#include <stdio.h>
#include <stddef.h>

/* Счетчики пользовательских операций над деревом. */
typedef struct {
    size_t insert_calls;
    size_t delete_calls;
    size_t find_calls;
    size_t size_calls;
    size_t height_calls;
    size_t print_calls;
} bs_tree_user_ops_t;

/* Счетчики служебных операций балансировки и поддержки метаданных. */
typedef struct {
    size_t rotate_left_calls;
    size_t rotate_right_calls;
    size_t rebalance_calls;
    size_t metadata_updates;
    size_t recolor_calls;
} bs_tree_service_ops_t;

/* Статистика дерева */
typedef struct {
    bool enabled;
    bs_tree_user_ops_t user;
    bs_tree_service_ops_t service;
} bs_tree_stats_t;

/* Идентификаторы пользовательских операций для инкремента счетчиков. */
typedef enum {
    BS_TREE_USER_INSERT = 0,
    BS_TREE_USER_DELETE = 1,
    BS_TREE_USER_FIND = 2,
    BS_TREE_USER_SIZE = 3,
    BS_TREE_USER_HEIGHT = 4,
    BS_TREE_USER_PRINT = 5
} bs_tree_user_op_kind_t;

/* Идентификаторы служебных операций для инкремента счетчиков. */
typedef enum {
    BS_TREE_SERVICE_ROTATE_LEFT = 0,
    BS_TREE_SERVICE_ROTATE_RIGHT = 1,
    BS_TREE_SERVICE_REBALANCE = 2,
    BS_TREE_SERVICE_METADATA_UPDATE = 3,
    BS_TREE_SERVICE_RECOLOR = 4
} bs_tree_service_op_kind_t;

void bs_tree_stats_init(bs_tree_stats_t *stats, bool enabled);
void bs_tree_stats_reset(bs_tree_stats_t *stats);

void bs_tree_stats_set_enabled(bs_tree_stats_t *stats, bool enabled);
bool bs_tree_stats_is_enabled(const bs_tree_stats_t *stats);

void bs_tree_stats_inc_user(bs_tree_stats_t *stats, bs_tree_user_op_kind_t op_kind);
void bs_tree_stats_inc_service(bs_tree_stats_t *stats, bs_tree_service_op_kind_t op_kind);

void bs_tree_stats_print(FILE *out, const bs_tree_stats_t *stats, const char *tag);

#endif /* TREE_STATS_H */
