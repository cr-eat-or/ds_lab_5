/*
 * Те же сценарии, что test_avl_basic, для красно-чёрного дерева (границы высоты чуть шире).
 */
#include "bs_tree_common.h"
#include "rb_tree.h"
#include "tree_stats.h"

#include <stdio.h>

/* Возвращает 1, если условие ложно. */
static int expect_true(int condition, const char *name) {
    if (!condition) {
        printf("FAILED: %s\n", name);
        return 1;
    }
    return 0;
}

int test_rb_basic_run(void) {
    rb_tree_t *tree;
    bs_tree_stats_t stats;
    int failed = 0;

    bs_tree_stats_init(&stats, false);

    tree = rb_create(&stats);
    failed += expect_true(tree != NULL, "rb_create ok");

    failed += expect_true(rb_insert(NULL, "a") == BS_TREE_ERR_ARGS, "insert NULL tree");
    failed += expect_true(rb_insert(tree, NULL) == BS_TREE_ERR_ARGS, "insert NULL word");

    failed += expect_true(rb_insert(tree, "dog") == BS_TREE_OK, "insert dog");
    failed += expect_true(rb_insert(tree, "cat") == BS_TREE_OK, "insert cat");
    failed += expect_true(rb_insert(tree, "bird") == BS_TREE_OK, "insert bird");
    failed += expect_true(rb_size(tree) == 3U, "size after 3 inserts");
    failed += expect_true(rb_find(tree, "cat"), "find cat");
    failed += expect_true(!rb_find(tree, "zebra"), "no zebra");

    failed += expect_true(rb_insert(tree, "Cat") == BS_TREE_OK, "insert duplicate Cat ci");
    failed += expect_true(rb_size(tree) == 3U, "size still 3 after duplicate");

    failed += expect_true(rb_height(tree) >= 1U && rb_height(tree) <= 4U, "height sane for 3 keys");

    failed += expect_true(rb_delete(tree, "missing") == BS_TREE_ERR_NOT_FOUND, "delete missing");
    failed += expect_true(rb_delete(tree, "cat") == BS_TREE_OK, "delete cat");
    failed += expect_true(!rb_find(tree, "cat"), "cat gone");
    failed += expect_true(rb_size(tree) == 2U, "size 2");

    rb_destroy(tree);

    bs_tree_stats_init(&stats, true);
    tree = rb_create(&stats);
    failed += expect_true(tree != NULL, "rb_create with stats");
    failed += expect_true(rb_insert(tree, "one") == BS_TREE_OK, "insert one for stats");
    failed += expect_true(stats.user.insert_calls == 1U, "stats insert_calls == 1");
    rb_destroy(tree);

    if (failed == 0) {
        printf("test_rb_basic: OK\n");
    }
    return failed;
}
