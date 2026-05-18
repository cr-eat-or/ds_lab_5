# AVL: поворот LR

**Условие:** у `z` баланс `+2`, у левого ребёнка `y` баланс `< 0` (тяжесть на **правой** ветке у `y`).

**Операция в коде:** `avl_rotate_left` на `y`, затем `avl_rotate_right` на `z`.

---

## До

```text
        z
       /
      y
       \
        w
```

(цепочка `z → y → w` — «ломаная» влево-вправо)

---

## Промежуточно (после rotate_left(y))

```text
        z
       /
      w
     /
    y
```

---

## После (rotate_right(z))

```text
      w
     / \
    y   z
```

---

## Соответствие `avl_balance`

```c
if (avl_balance_factor(node->left) < 0) {
    node->left = avl_rotate_left(tree, node->left);  /* LR: сначала левый */
}
return avl_rotate_right(tree, node);                 /* затем корень */
```
