#include "tree_stats.h"

#include <string.h>

/* Внутренняя проверка: не NULL и stats->enabled. */
static bool bs_tree_stats_can_count(const bs_tree_stats_t *stats) {
    return stats != NULL && stats->enabled;
}

/* Инициализация статистики */
void bs_tree_stats_init(bs_tree_stats_t *stats, bool enabled) {
    if (stats == NULL) {
        return;
    }
    /* Начальное состояние: все счетчики обнулены. */
    memset(stats, 0, sizeof(*stats));
    stats->enabled = enabled;
}

/* Сброс статистики */
void bs_tree_stats_reset(bs_tree_stats_t *stats) {
    if (stats == NULL) {
        return;
    }
    bool enabled = stats->enabled;
    memset(stats, 0, sizeof(*stats));
    stats->enabled = enabled;
}

/* Установка включения/выключения статистики */
void bs_tree_stats_set_enabled(bs_tree_stats_t *stats, bool enabled) {
    if (stats == NULL) {
        return;
    }
    /* Включаем/выключаем сбор, не меняя накопленные значения. */
    stats->enabled = enabled;
}

/* Проверка включения/выключения статистики */
bool bs_tree_stats_is_enabled(const bs_tree_stats_t *stats) {
    return stats != NULL && stats->enabled;
}

/* Инкремент счетчика пользовательской операции */
void bs_tree_stats_inc_user(bs_tree_stats_t *stats, bs_tree_user_op_kind_t op_kind) {
    if (!bs_tree_stats_can_count(stats)) {
        return;
    }

    switch (op_kind) {
    case BS_TREE_USER_INSERT:
        ++stats->user.insert_calls;
        break;
    case BS_TREE_USER_DELETE:
        ++stats->user.delete_calls;
        break;
    case BS_TREE_USER_FIND:
        ++stats->user.find_calls;
        break;
    case BS_TREE_USER_SIZE:
        ++stats->user.size_calls;
        break;
    case BS_TREE_USER_HEIGHT:
        ++stats->user.height_calls;
        break;
    case BS_TREE_USER_PRINT:
        ++stats->user.print_calls;
        break;
    default:
        break;
    }
}

/* Инкремент счетчика служебной операции */
void bs_tree_stats_inc_service(bs_tree_stats_t *stats, bs_tree_service_op_kind_t op_kind) {
    if (!bs_tree_stats_can_count(stats)) {
        return;
    }

    switch (op_kind) {
    case BS_TREE_SERVICE_ROTATE_LEFT:
        ++stats->service.rotate_left_calls;
        break;
    case BS_TREE_SERVICE_ROTATE_RIGHT:
        ++stats->service.rotate_right_calls;
        break;
    case BS_TREE_SERVICE_REBALANCE:
        ++stats->service.rebalance_calls;
        break;
    case BS_TREE_SERVICE_METADATA_UPDATE:
        ++stats->service.metadata_updates;
        break;
    case BS_TREE_SERVICE_RECOLOR:
        ++stats->service.recolor_calls;
        break;
    default:
        break;
    }
}

/* Вывод статистики в поток */
void bs_tree_stats_print(FILE *out, const bs_tree_stats_t *stats, const char *tag) {
    if (out == NULL || stats == NULL) {
        return;
    }

    /* Метка помогает различать AVL/RB при совместном выводе. */
    const char *label = (tag != NULL) ? tag : "tree";
    fprintf(out, "[%s] verbose=%s\n", label, stats->enabled ? "on" : "off");
    fprintf(out, "\tuser: insert=%zu delete=%zu find=%zu size=%zu height=%zu print=%zu\n",
            stats->user.insert_calls,
            stats->user.delete_calls,
            stats->user.find_calls,
            stats->user.size_calls,
            stats->user.height_calls,
            stats->user.print_calls);
    fprintf(out, "\tservice: rotate_l=%zu rotate_r=%zu rebalance=%zu meta_update=%zu recolor=%zu\n",
            stats->service.rotate_left_calls,
            stats->service.rotate_right_calls,
            stats->service.rebalance_calls,
            stats->service.metadata_updates,
            stats->service.recolor_calls);
}
