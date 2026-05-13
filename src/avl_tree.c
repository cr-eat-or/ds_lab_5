/*
 * Реализация AVL-дерева: рекурсивные вставка/удаление с балансировкой (LL/LR/RR/RL),
 * дубликаты ключей игнорируются (сравнение без учёта регистра). Удаление с двумя детьми -
 * замена ключа на месте у преемника с возможным realloc буфера ключа.
 */
#include "avl_tree.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Узел AVL: один блок malloc - поля + ключ с нулём в конце (гибкий массив). */
typedef struct avl_node {
    struct avl_node *left;
    struct avl_node *right;
    int height;
    char key[];
} avl_node_t;

struct avl_tree {
    bs_tree_stats_t *stats;
    avl_node_t *root;
    size_t size;
};

/* Высота узла */
static int avl_node_height(const avl_node_t *node) {
    return node == NULL ? 0 : node->height;
}

/* Фактор баланса узла */
static int avl_balance_factor(const avl_node_t *node) {
    if (node == NULL) {
        return 0;
    }
    return avl_node_height(node->left) - avl_node_height(node->right);
}

/* Пересчёт высоты узла и учёт обновления метаданных. */
static void avl_update_height(avl_tree_t *tree, avl_node_t *node) {
    int left_ht = avl_node_height(node->left);
    int right_ht = avl_node_height(node->right);

    node->height = 1 + (left_ht > right_ht ? left_ht : right_ht);
    if (tree->stats != NULL) {
        bs_tree_stats_inc_service(tree->stats, BS_TREE_SERVICE_METADATA_UPDATE);
    }
}

/* Правый поворот вокруг subroot (случай LL): pivot = левый ребёнок, middle - его правое поддерево. */
static avl_node_t *avl_rotate_right(avl_tree_t *tree, avl_node_t *subroot) {
    avl_node_t *pivot = subroot->left;
    avl_node_t *middle = pivot->right;

    pivot->right = subroot;
    subroot->left = middle;
    if (tree->stats != NULL) {
        bs_tree_stats_inc_service(tree->stats, BS_TREE_SERVICE_ROTATE_RIGHT);
    }
    avl_update_height(tree, subroot);
    avl_update_height(tree, pivot);
    return pivot;
}

/* Левый поворот вокруг subroot (случай RR). */
static avl_node_t *avl_rotate_left(avl_tree_t *tree, avl_node_t *subroot) {
    avl_node_t *pivot = subroot->right;
    avl_node_t *middle = pivot->left;

    pivot->left = subroot;
    subroot->right = middle;
    if (tree->stats != NULL) {
        bs_tree_stats_inc_service(tree->stats, BS_TREE_SERVICE_ROTATE_LEFT);
    }
    avl_update_height(tree, subroot);
    avl_update_height(tree, pivot);
    return pivot;
}

/* Балансировка поддерева с корнем node после вставки/удаления. */
static avl_node_t *avl_balance(avl_tree_t *tree, avl_node_t *node) {
    if (node == NULL) {
        return NULL;
    }

    avl_update_height(tree, node);
    {
        int balance = avl_balance_factor(node);

        if (balance > 1) {
            if (tree->stats != NULL) {
                bs_tree_stats_inc_service(tree->stats, BS_TREE_SERVICE_REBALANCE);
            }
            /* Левое поддерево выше: LL или LR. */
            if (avl_balance_factor(node->left) < 0) {
                node->left = avl_rotate_left(tree, node->left);
            }
            return avl_rotate_right(tree, node);
        }

        if (balance < -1) {
            if (tree->stats != NULL) {
                bs_tree_stats_inc_service(tree->stats, BS_TREE_SERVICE_REBALANCE);
            }
            /* Правое поддерево выше: RR или RL. */
            if (avl_balance_factor(node->right) > 0) {
                node->right = avl_rotate_right(tree, node->right);
            }
            return avl_rotate_left(tree, node);
        }

        return node;
    }
}

/* Выделение узла */
static avl_node_t *avl_node_new(avl_tree_t *tree, const char *word, int *err_alloc) {
    size_t len = strlen(word);
    avl_node_t *node = malloc(sizeof(avl_node_t) + len + 1);

    if (node == NULL) {
        *err_alloc = 1;
        return NULL;
    }

    node->left = NULL;
    node->right = NULL;
    node->height = 1;
    memcpy(node->key, word, len + 1);
    if (tree->stats != NULL) {
        bs_tree_stats_inc_service(tree->stats, BS_TREE_SERVICE_METADATA_UPDATE);
    }
    return node;
}

/* Обход и освобождение поддерева */
static void avl_free_subtree(avl_node_t *node) {
    if (node == NULL) {
        return;
    }
    avl_free_subtree(node->left);
    avl_free_subtree(node->right);
    free(node);
}

/* Минимальный узел в поддереве (для удаления с двумя детьми). */
static avl_node_t *avl_min_node(avl_node_t *node) {
    while (node->left != NULL) {
        node = node->left;
    }
    return node;
}

/* Рекурсивная вставка: вниз по дереву, на обратном пути - avl_balance. */
static avl_node_t *avl_insert_node(avl_tree_t *tree, avl_node_t *node, const char *word, int *err_alloc) {
    if (node == NULL) {
        avl_node_t *new_node = avl_node_new(tree, word, err_alloc);
        if (*err_alloc) {
            return NULL;
        }
        tree->size++;
        return new_node;
    }

    int cmp_result = bs_tree_word_cmp_ci(word, node->key);
    if (cmp_result == 0) {
        /* Дубликат ключа: дерево не меняем. */
        return node;
    }
    
    if (cmp_result < 0) {
        avl_node_t *new_left = avl_insert_node(tree, node->left, word, err_alloc);
        if (*err_alloc) {
            return node;
        }
        node->left = new_left;
    } else {
        avl_node_t *new_right = avl_insert_node(tree, node->right, word, err_alloc);
        if (*err_alloc) {
            return node;
        }
        node->right = new_right;
    }

    return avl_balance(tree, node);
}

/*
 * Рекурсивное удаление: 0/1 ребёнок - снять и вернуть оставшееся поддерево;
 * 2 ребёнка - скопировать ключ минимального в правом поддереве, удалить тот узел.
 */
static avl_node_t *avl_delete_node(avl_tree_t *tree, avl_node_t *node, const char *word, int *found,
                                     int *err_alloc) {
    if (node == NULL) {
        return NULL;
    }

    int cmp_result = bs_tree_word_cmp_ci(word, node->key);
    if (cmp_result < 0) {
        node->left = avl_delete_node(tree, node->left, word, found, err_alloc);
        if (*err_alloc) {
            return node;
        }
    } else if (cmp_result > 0) {
        node->right = avl_delete_node(tree, node->right, word, found, err_alloc);
        if (*err_alloc) {
            return node;
        }
    } else {
        *found = 1;

        if (node->left == NULL) {
            avl_node_t *right_only = node->right;
            free(node);
            tree->size--;
            return right_only;
        }

        if (node->right == NULL) {
            avl_node_t *left_only = node->left;
            free(node);
            tree->size--;
            return left_only;
        }

        {
            /* Два ребёнка: ключ заменяется на минимальный в правом поддереве (преемник). */
            avl_node_t *succ = avl_min_node(node->right);
            size_t succ_len = strlen(succ->key);
            size_t old_key_len = strlen(node->key);

            if (succ_len > old_key_len) {
                avl_node_t *resized = realloc(node, sizeof(avl_node_t) + succ_len + 1);
                if (resized == NULL) {
                    *found = 0;
                    *err_alloc = 1;
                    return node;
                }
                node = resized;
            }
            memcpy(node->key, succ->key, succ_len + 1);
            node->right = avl_delete_node(tree, node->right, succ->key, found, err_alloc);
            if (*err_alloc) {
                return node;
            }
        }
    }

    return avl_balance(tree, node);
}

/* Вывод дерева в preorder: узел, левое поддерево, правое; отступ по глубине. */
static void avl_print_preorder(const avl_node_t *node, int depth, FILE *out) {
    if (node == NULL) {
        return;
    }

    for (int indent = 0; indent < depth; indent++) {
        fputs("    ", out);
    }
    fputs(node->key, out);
    fputc('\n', out);
    avl_print_preorder(node->left, depth + 1, out);
    avl_print_preorder(node->right, depth + 1, out);
}

/* Создание дерева */
avl_tree_t *avl_create(bs_tree_stats_t *stats) {
    avl_tree_t *new_tree = malloc(sizeof *new_tree);
    if (new_tree == NULL) {
        return NULL;
    }

    new_tree->stats = stats;
    new_tree->root = NULL;
    new_tree->size = 0;
    return new_tree;
}

/* Удаление дерева */
void avl_destroy(avl_tree_t *tree) {
    if (tree == NULL) {
        return;
    }
    avl_free_subtree(tree->root);
    free(tree);
}

/* Вставка ключа в дерево */
bs_tree_status_t avl_insert(avl_tree_t *tree, const char *word) {
    if (tree == NULL || word == NULL) {
        return BS_TREE_ERR_ARGS;
    }

    if (tree->stats != NULL) {
        bs_tree_stats_inc_user(tree->stats, BS_TREE_USER_INSERT);
    }

    int err_alloc = 0;
    tree->root = avl_insert_node(tree, tree->root, word, &err_alloc);
    if (err_alloc) {
        return BS_TREE_ERR_ALLOC;
    }
    return BS_TREE_OK;
}

/* Удаление ключа из дерева */
bs_tree_status_t avl_delete(avl_tree_t *tree, const char *word) {
    if (tree == NULL || word == NULL) {
        return BS_TREE_ERR_ARGS;
    }

    if (tree->stats != NULL) {
        bs_tree_stats_inc_user(tree->stats, BS_TREE_USER_DELETE);
    }

    int found = 0;
    int err_alloc = 0;
    tree->root = avl_delete_node(tree, tree->root, word, &found, &err_alloc);
    if (err_alloc) {
        return BS_TREE_ERR_ALLOC;
    }
    return found ? BS_TREE_OK : BS_TREE_ERR_NOT_FOUND;
}

/* Поиск ключа в дереве */
bool avl_find(const avl_tree_t *tree, const char *word) {
    if (tree == NULL || word == NULL) {
        return false;
    }

    if (tree->stats != NULL) {
        bs_tree_stats_inc_user(tree->stats, BS_TREE_USER_FIND);
    }

    const avl_node_t *cur = tree->root;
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

/* Размер дерева */
size_t avl_size(const avl_tree_t *tree) {
    if (tree == NULL) {
        return 0U;
    }
    if (tree->stats != NULL) {
        bs_tree_stats_inc_user(tree->stats, BS_TREE_USER_SIZE);
    }
    return tree->size;
}

/* Высота дерева */
size_t avl_height(const avl_tree_t *tree) {
    if (tree == NULL) {
        return 0U;
    }
    if (tree->stats != NULL) {
        bs_tree_stats_inc_user(tree->stats, BS_TREE_USER_HEIGHT);
    }
    return (size_t)avl_node_height(tree->root);
}

/* Вывод дерева */
void avl_print(const avl_tree_t *tree) {
    if (tree == NULL) {
        return;
    }
    if (tree->stats != NULL) {
        bs_tree_stats_inc_user(tree->stats, BS_TREE_USER_PRINT);
    }
    avl_print_preorder(tree->root, 0, stdout);
}
