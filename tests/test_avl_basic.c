/*
 * Минимальные проверки AVL: аргументы, вставка/поиск/удаление, дубликат без учёта регистра,
 * разумная высота для трёх ключей, счётчик stats при включённой статистике.
 */
#include "avl_tree.h"
#include "bs_tree_common.h"
#include "tree_stats.h"

#include <stdio.h>
#include <string.h>

/* Возвращает 1, если условие ложно (удобно суммировать failed += ...). */
static int expect_true(int condition, const char *name) {
    if (!condition) {
        printf("FAILED: %s\n", name);
        return 1;
    }
    return 0;
}

int test_avl_basic_run(void) {
    avl_tree_t *tree;
    bs_tree_stats_t stats;
    int failed = 0;

    bs_tree_stats_init(&stats, false);

    tree = avl_create(&stats);
    failed += expect_true(tree != NULL, "avl_create ok");

    failed += expect_true(avl_insert(NULL, "a") == BS_TREE_ERR_ARGS, "insert NULL tree");
    failed += expect_true(avl_insert(tree, NULL) == BS_TREE_ERR_ARGS, "insert NULL word");

    failed += expect_true(avl_insert(tree, "dog") == BS_TREE_OK, "insert dog");
    failed += expect_true(avl_insert(tree, "cat") == BS_TREE_OK, "insert cat");
    failed += expect_true(avl_insert(tree, "bird") == BS_TREE_OK, "insert bird");
    failed += expect_true(avl_size(tree) == 3U, "size after 3 inserts");
    failed += expect_true(avl_find(tree, "cat"), "find cat");
    failed += expect_true(!avl_find(tree, "zebra"), "no zebra");

    /* Дубликат: размер не растёт. */
    failed += expect_true(avl_insert(tree, "Cat") == BS_TREE_OK, "insert duplicate Cat ci");
    failed += expect_true(avl_size(tree) == 3U, "size still 3 after duplicate");

    failed += expect_true(avl_height(tree) >= 1U && avl_height(tree) <= 3U, "height sane for 3 keys");

    failed += expect_true(avl_delete(tree, "missing") == BS_TREE_ERR_NOT_FOUND, "delete missing");
    failed += expect_true(avl_delete(tree, "cat") == BS_TREE_OK, "delete cat");
    failed += expect_true(!avl_find(tree, "cat"), "cat gone");
    failed += expect_true(avl_size(tree) == 2U, "size 2");

    avl_destroy(tree);

    /* Второй прогон: stats.enabled == true, проверяем инкремент insert_calls. */
    bs_tree_stats_init(&stats, true);
    tree = avl_create(&stats);
    failed += expect_true(tree != NULL, "avl_create with stats");
    failed += expect_true(avl_insert(tree, "one") == BS_TREE_OK, "insert one for stats");
    failed += expect_true(stats.user.insert_calls == 1U, "stats insert_calls == 1");
    avl_destroy(tree);

    if (failed == 0) {
        printf("test_avl_basic: OK\n");
    }
    return failed;
}
