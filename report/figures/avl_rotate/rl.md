# AVL: поворот RL

**Условие:** у `z` баланс `-2`, у правого ребёнка `y` баланс `> 0` (тяжесть на **левой** ветке у `y`).

**Операция в коде:** `avl_rotate_right` на `y`, затем `avl_rotate_left` на `z`.

---

## До

```text
    z
     \
      y
     /
    w
```

---

## Промежуточно (после rotate_right(y))

```text
    z
     \
      w
       \
        y
```

---

## После (rotate_left(z))

```text
      w
     / \
    y   z
```

---

## Соответствие `avl_balance`

```c
if (avl_balance_factor(node->right) > 0) {
    node->right = avl_rotate_right(tree, node->right);  /* RL */
}
return avl_rotate_left(tree, node);
```
