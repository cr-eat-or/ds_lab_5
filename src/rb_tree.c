/*
 * Красно-чёрное BST: узел хранит parent, цвет, ключ в хвосте структуры. Вставка - спуск + fixup;
 * удаление - классический transplant + fixup для восстановления чёрной высоты. После realloc
 * при смене ключа у узла с двумя детьми родитель перепривязывается по старому указателю.
 */
#include "rb_tree.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
 * Цвет в узле: true = красный, false = чёрный; NULL считается чёрным.
 */

typedef struct rb_node {
    struct rb_node *left;
    struct rb_node *right;
    struct rb_node *parent;
    bool red;
    char key[];
} rb_node_t;

struct rb_tree {
    bs_tree_stats_t *stats;
    rb_node_t *root;
    size_t size;
};

/* --- Базовые предикаты и создание узла --- */

static bool rb_is_red(const rb_node_t *node) {
    return node != NULL && node->red;
}

static void rb_inc_recolor(rb_tree_t *rb_tree, int steps) {
    if (rb_tree->stats == NULL) {
        return;
    }
    for (int step_idx = 0; step_idx < steps; step_idx++) {
        bs_tree_stats_inc_service(rb_tree->stats, BS_TREE_SERVICE_RECOLOR);
    }
}

static rb_node_t *rb_node_new(rb_tree_t *rb_tree, const char *word, int *err_alloc) {
    size_t len = strlen(word);
    rb_node_t *node = malloc(sizeof(rb_node_t) + len + 1);

    if (node == NULL) {
        *err_alloc = 1;
        return NULL;
    }

    node->left = NULL;
    node->right = NULL;
    node->parent = NULL;
    node->red = true;
    memcpy(node->key, word, len + 1);
    if (rb_tree->stats != NULL) {
        bs_tree_stats_inc_service(rb_tree->stats, BS_TREE_SERVICE_METADATA_UPDATE);
    }
    return node;
}

static void rb_free_subtree(rb_node_t *node) {
    if (node == NULL) {
        return;
    }
    rb_free_subtree(node->left);
    rb_free_subtree(node->right);
    free(node);
}

static int rb_height_node(const rb_node_t *node) {
    if (node == NULL) {
        return 0;
    }
    {
        int left_ht = rb_height_node(node->left);
        int right_ht = rb_height_node(node->right);
        return 1 + (left_ht > right_ht ? left_ht : right_ht);
    }
}

static rb_node_t *rb_min_node(rb_node_t *subroot) {
    while (subroot->left != NULL) {
        subroot = subroot->left;
    }
    return subroot;
}

/* --- Повороты с обновлением parent и учётом в статистике --- */

static void rb_left_rotate(rb_tree_t *tree, rb_node_t *subroot) {
    rb_node_t *pivot = subroot->right;

    subroot->right = pivot->left;
    if (pivot->left != NULL) {
        pivot->left->parent = subroot;
    }
    pivot->parent = subroot->parent;

    if (subroot->parent == NULL) {
        tree->root = pivot;
    } else if (subroot == subroot->parent->left) {
        subroot->parent->left = pivot;
    } else {
        subroot->parent->right = pivot;
    }

    pivot->left = subroot;
    subroot->parent = pivot;
    if (tree->stats != NULL) {
        bs_tree_stats_inc_service(tree->stats, BS_TREE_SERVICE_ROTATE_LEFT);
    }
}

static void rb_right_rotate(rb_tree_t *tree, rb_node_t *subroot) {
    rb_node_t *pivot = subroot->left;

    subroot->left = pivot->right;
    if (pivot->right != NULL) {
        pivot->right->parent = subroot;
    }
    pivot->parent = subroot->parent;

    if (subroot->parent == NULL) {
        tree->root = pivot;
    } else if (subroot == subroot->parent->right) {
        subroot->parent->right = pivot;
    } else {
        subroot->parent->left = pivot;
    }

    pivot->right = subroot;
    subroot->parent = pivot;
    if (tree->stats != NULL) {
        bs_tree_stats_inc_service(tree->stats, BS_TREE_SERVICE_ROTATE_RIGHT);
    }
}

/* Двухцветные конфликты вверх по предкам: перекраска, малые/большие ротации у дедушки. */

static void rb_insert_fixup(rb_tree_t *tree, rb_node_t *node) {
    rb_node_t *insert_cursor = node;

    while (insert_cursor->parent != NULL && rb_is_red(insert_cursor->parent)) {
        rb_node_t *grandparent = insert_cursor->parent->parent;

        if (grandparent == NULL) {
            break;
        }

        if (tree->stats != NULL) {
            bs_tree_stats_inc_service(tree->stats, BS_TREE_SERVICE_REBALANCE);
        }

        if (insert_cursor->parent == grandparent->left) {
            rb_node_t *uncle = grandparent->right;
            if (rb_is_red(uncle)) {
                insert_cursor->parent->red = false;
                uncle->red = false;
                grandparent->red = true;
                rb_inc_recolor(tree, 3);
                insert_cursor = grandparent;
            } else {
                if (insert_cursor == insert_cursor->parent->right) {
                    insert_cursor = insert_cursor->parent;
                    rb_left_rotate(tree, insert_cursor);
                }
                insert_cursor->parent->red = false;
                grandparent->red = true;
                rb_inc_recolor(tree, 2);
                rb_right_rotate(tree, grandparent);
            }
        } else {
            rb_node_t *uncle = grandparent->left;
            if (rb_is_red(uncle)) {
                insert_cursor->parent->red = false;
                uncle->red = false;
                grandparent->red = true;
                rb_inc_recolor(tree, 3);
                insert_cursor = grandparent;
            } else {
                if (insert_cursor == insert_cursor->parent->left) {
                    insert_cursor = insert_cursor->parent;
                    rb_right_rotate(tree, insert_cursor);
                }
                insert_cursor->parent->red = false;
                grandparent->red = true;
                rb_inc_recolor(tree, 2);
                rb_left_rotate(tree, grandparent);
            }
        }
    }
    tree->root->red = false;
}

/* Подмена поддерева в точке old_node без пересчёта ключей (как в CLRS). */

static void rb_transplant(rb_tree_t *tree, rb_node_t *old_node, rb_node_t *new_node) {
    if (old_node->parent == NULL) {
        tree->root = new_node;
    } else if (old_node == old_node->parent->left) {
        old_node->parent->left = new_node;
    } else {
        old_node->parent->right = new_node;
    }
    if (new_node != NULL) {
        new_node->parent = old_node->parent;
    }
}

/*
 * После удаления чёрного узла: «лишняя чёрнота» у fix_cursor; симметричные случаи для левого
 * и правого ребёнка родителя. Учтён sibling == NULL (нет фиктивных NIL-листьев).
 */
static void rb_delete_fixup(rb_tree_t *tree, rb_node_t *node, rb_node_t *parent) {
    rb_node_t *fix_cursor = node;
    rb_node_t *fix_parent = parent;

    while (fix_cursor != tree->root && !rb_is_red(fix_cursor)) {
        if (fix_parent == NULL) {
            break;
        }

        if (tree->stats != NULL) {
            bs_tree_stats_inc_service(tree->stats, BS_TREE_SERVICE_REBALANCE);
        }

        if (fix_cursor == fix_parent->left) {
            rb_node_t *sibling = fix_parent->right;
            if (rb_is_red(sibling)) {
                sibling->red = false;
                fix_parent->red = true;
                rb_inc_recolor(tree, 2);
                rb_left_rotate(tree, fix_parent);
                sibling = fix_parent->right;
            }
            /*
             * Без фиктивных листьев NIL «брат» может быть NULL (второго ребёнка нет).
             * Это тот же случай, что и «брат чёрный, оба ребёнка чёрные»: переносим
             * дефицит чёрной высоты на родителя.
             */
            if (sibling == NULL ||
                (!rb_is_red(sibling->left) && !rb_is_red(sibling->right))) {
                if (sibling != NULL) {
                    sibling->red = true;
                    rb_inc_recolor(tree, 1);
                }
                fix_cursor = fix_parent;
                fix_parent = fix_parent->parent;
            } else {
                if (!rb_is_red(sibling->right)) {
                    if (sibling->left == NULL) {
                        fix_cursor = fix_parent;
                        fix_parent = fix_parent->parent;
                        continue;
                    }
                    sibling->left->red = false;
                    sibling->red = true;
                    rb_inc_recolor(tree, 2);
                    rb_right_rotate(tree, sibling);
                    sibling = fix_parent->right;
                }
                if (sibling == NULL || fix_parent->right == NULL) {
                    fix_cursor = fix_parent;
                    fix_parent = fix_parent->parent;
                    continue;
                }
                sibling->red = fix_parent->red;
                fix_parent->red = false;
                if (sibling->right != NULL) {
                    sibling->right->red = false;
                }
                rb_inc_recolor(tree, 3);
                rb_left_rotate(tree, fix_parent);
                fix_cursor = tree->root;
                fix_parent = NULL;
            }
        } else {
            rb_node_t *sibling = fix_parent->left;
            if (rb_is_red(sibling)) {
                sibling->red = false;
                fix_parent->red = true;
                rb_inc_recolor(tree, 2);
                rb_right_rotate(tree, fix_parent);
                sibling = fix_parent->left;
            }
            if (sibling == NULL ||
                (!rb_is_red(sibling->right) && !rb_is_red(sibling->left))) {
                if (sibling != NULL) {
                    sibling->red = true;
                    rb_inc_recolor(tree, 1);
                }
                fix_cursor = fix_parent;
                fix_parent = fix_parent->parent;
            } else {
                if (!rb_is_red(sibling->left)) {
                    if (sibling->right == NULL) {
                        fix_cursor = fix_parent;
                        fix_parent = fix_parent->parent;
                        continue;
                    }
                    sibling->right->red = false;
                    sibling->red = true;
                    rb_inc_recolor(tree, 2);
                    rb_left_rotate(tree, sibling);
                    sibling = fix_parent->left;
                }
                if (sibling == NULL || fix_parent->left == NULL) {
                    fix_cursor = fix_parent;
                    fix_parent = fix_parent->parent;
                    continue;
                }
                sibling->red = fix_parent->red;
                fix_parent->red = false;
                if (sibling->left != NULL) {
                    sibling->left->red = false;
                }
                rb_inc_recolor(tree, 3);
                rb_right_rotate(tree, fix_parent);
                fix_cursor = tree->root;
                fix_parent = NULL;
            }
        }
    }
    if (fix_cursor != NULL) {
        fix_cursor->red = false;
    }
}

/*
 * Удаляет узел с ключом word: при двух детях ключ заменяется преемником, удаляется преемник.
 * Возвращает 0 или -1 при ошибке realloc буфера ключа.
 */
static int rb_delete_node(rb_tree_t *tree, rb_node_t *match_node) {
    rb_node_t *to_remove;

    if (match_node->left != NULL && match_node->right != NULL) {
        rb_node_t *succ = rb_min_node(match_node->right);
        size_t succ_len = strlen(succ->key);
        size_t old_key_len = strlen(match_node->key);

        if (succ_len > old_key_len) {
            rb_node_t *match_before_realloc = match_node;
            rb_node_t *resized = realloc(match_node, sizeof(rb_node_t) + succ_len + 1);
            if (resized == NULL) {
                return -1;
            }
            match_node = resized;
            if (match_node->parent == NULL) {
                tree->root = match_node;
            } else if (match_before_realloc == match_node->parent->left) {
                match_node->parent->left = match_node;
            } else {
                match_node->parent->right = match_node;
            }
            if (match_node->left != NULL) {
                match_node->left->parent = match_node;
            }
            if (match_node->right != NULL) {
                match_node->right->parent = match_node;
            }
        }
        memcpy(match_node->key, succ->key, succ_len + 1);
        to_remove = succ;
    } else {
        to_remove = match_node;
    }

    {
        bool removed_was_red = to_remove->red;
        rb_node_t *transplant_child = to_remove->left != NULL ? to_remove->left : to_remove->right;
        rb_node_t *removed_parent = to_remove->parent;

        rb_transplant(tree, to_remove, transplant_child);

        if (!removed_was_red) {
            rb_delete_fixup(tree, transplant_child, removed_parent);
        }
    }

    free(to_remove);
    tree->size--;
    if (tree->root != NULL) {
        tree->root->red = false;
    }
    return 0;
}

/* --- Вывод (preorder + отступ) и публичный API --- */

/* Preorder: узел, левое поддерево, правое; отступ по глубине. */
static void rb_print_preorder(const rb_node_t *node, int depth, FILE *out) {
    if (node == NULL) {
        return;
    }

    for (int indent = 0; indent < depth; indent++) {
        fputs("    ", out);
    }
    fputs(node->key, out);
    fputc('\n', out);
    rb_print_preorder(node->left, depth + 1, out);
    rb_print_preorder(node->right, depth + 1, out);
}

rb_tree_t *rb_create(bs_tree_stats_t *stats) {
    rb_tree_t *new_tree = malloc(sizeof *new_tree);
    if (new_tree == NULL) {
        return NULL;
    }

    new_tree->stats = stats;
    new_tree->root = NULL;
    new_tree->size = 0;
    return new_tree;
}

void rb_destroy(rb_tree_t *tree) {
    if (tree == NULL) {
        return;
    }
    rb_free_subtree(tree->root);
    free(tree);
}

bs_tree_status_t rb_insert(rb_tree_t *tree, const char *word) {
    if (tree == NULL || word == NULL) {
        return BS_TREE_ERR_ARGS;
    }

    if (tree->stats != NULL) {
        bs_tree_stats_inc_user(tree->stats, BS_TREE_USER_INSERT);
    }

    rb_node_t *parent = NULL;
    rb_node_t *cur = tree->root;
    int cmp_result = 0;

    while (cur != NULL) {
        parent = cur;
        cmp_result = bs_tree_word_cmp_ci(word, cur->key);
        if (cmp_result == 0) {
            return BS_TREE_OK;
        }
        if (cmp_result < 0) {
            cur = cur->left;
        } else {
            cur = cur->right;
        }
    }

    {
        int err_alloc = 0;
        rb_node_t *new_node = rb_node_new(tree, word, &err_alloc);
        if (err_alloc) {
            return BS_TREE_ERR_ALLOC;
        }
        new_node->parent = parent;
        if (parent == NULL) {
            tree->root = new_node;
        } else if (cmp_result < 0) {
            parent->left = new_node;
        } else {
            parent->right = new_node;
        }
        tree->size++;
        rb_insert_fixup(tree, new_node);
    }
    
    if (tree->root != NULL) {
        tree->root->red = false;
    }
    return BS_TREE_OK;
}

bs_tree_status_t rb_delete(rb_tree_t *tree, const char *word) {
    if (tree == NULL || word == NULL) {
        return BS_TREE_ERR_ARGS;
    }

    if (tree->stats != NULL) {
        bs_tree_stats_inc_user(tree->stats, BS_TREE_USER_DELETE);
    }

    rb_node_t *cur = tree->root;
    while (cur != NULL) {
        int cmp_result = bs_tree_word_cmp_ci(word, cur->key);
        if (cmp_result == 0) {
            if (rb_delete_node(tree, cur) != 0) {
                return BS_TREE_ERR_ALLOC;
            }
            return BS_TREE_OK;
        }
        if (cmp_result < 0) {
            cur = cur->left;
        } else {
            cur = cur->right;
        }
    }
    return BS_TREE_ERR_NOT_FOUND;
}

bool rb_find(const rb_tree_t *tree, const char *word) {
    if (tree == NULL || word == NULL) {
        return false;
    }

    if (tree->stats != NULL) {
        bs_tree_stats_inc_user(tree->stats, BS_TREE_USER_FIND);
    }

    const rb_node_t *cur = tree->root;
    while (cur != NULL) {
        int cmp_result = bs_tree_word_cmp_ci(word, cur->key);
        if (cmp_result == 0) {
            return true;
        }
        if (cmp_result < 0) {
            cur = cur->left;
        } else {
            cur = cur->right;
        }
    }
    return false;
}

size_t rb_size(const rb_tree_t *tree) {
    if (tree == NULL) {
        return 0U;
    }
    if (tree->stats != NULL) {
        bs_tree_stats_inc_user(tree->stats, BS_TREE_USER_SIZE);
    }
    return tree->size;
}

size_t rb_height(const rb_tree_t *tree) {
    if (tree == NULL) {
        return 0U;
    }
    if (tree->stats != NULL) {
        bs_tree_stats_inc_user(tree->stats, BS_TREE_USER_HEIGHT);
    }
    return (size_t)rb_height_node(tree->root);
}

void rb_print(const rb_tree_t *tree) {
    if (tree == NULL) {
        return;
    }
    if (tree->stats != NULL) {
        bs_tree_stats_inc_user(tree->stats, BS_TREE_USER_PRINT);
    }
    rb_print_preorder(tree->root, 0, stdout);
}
