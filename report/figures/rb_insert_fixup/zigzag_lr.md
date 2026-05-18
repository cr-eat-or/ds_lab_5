# RB insert fixup: ломаная LR (zig-zag)

**Когда:** дядя `U` **чёрный**, `N` — **правый** ребёнок `P`, `P` — **левый** ребёнок `G` (форма «<»).

**В коде:** сначала `rb_left_rotate(tree, P)`, затем `rb_right_rotate(tree, G)`.

---

## До

```text
         [B] G
        /     \
    [R] P     [B] U
      \
       [R] N
```

---

## Промежуточно (rotate_left(P))

```text
         [B] G
        /     \
    [R] N     [B] U
    /
 [R] P
```

`insert_cursor` смещается на `P` (как в коде: `insert_cursor = insert_cursor->parent`).

---

## После (rotate_right(G))

```text
      [B] P
     /     \
 [R] N   [R] G
            \
            [B] U
```

**Перекраска:** `P→[B]`, `G→[R]`; дядя `U` остаётся чёрным.

---

## Два шага в `rb_insert_fixup`

1. «Развернуть» треугольник в линию: поворот у **родителя** `P`.
2. Тот же случай, что **line_ll**: поворот у **деда** `G`.
