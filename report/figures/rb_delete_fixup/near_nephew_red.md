# RB delete fixup: ближний племянник красный

**Когда:** `x` слева, брат `S` чёрный, **ближний** племянник `N` (левый сын `S`) **красный**, дальний `F` чёрный.

**В коде:** `rb_right_rotate(tree, S)` (превратить в линию), затем тот же шаг, что **far_nephew**: `rb_left_rotate(tree, P)`.

---

## До

```text
        [B] P
       /     \
    [B] x   [B] S
           /   \
        [R] N [B] F   ← ближний N красный
```

---

## Промежуточно (rotate_right(S))

```text
        [B] P
       /     \
    [B] x   [B] N
           /
        [R] S
           \
            [B] F
```

`N` стал чёрным, `S` красным — получилась **линия** для поворота у `P`.

---

## После (rotate_left(P))

```text
      [B] S
     /     \
 [B] P   [B] F
 /
[B] x
```

Результат совпадает с финалом случая **far_nephew_red** — после приведения к линии fixup одинаковый.

---

## В коде

```c
if (!rb_is_red(sibling->right)) {
  sibling->left->red = false;
  sibling->red = true;
  rb_right_rotate(tree, sibling);
  sibling = fix_parent->right;
}
/* затем ветка far nephew */
```
