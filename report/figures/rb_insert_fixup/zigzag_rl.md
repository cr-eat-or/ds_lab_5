# RB insert fixup: ломаная RL (zig-zag)

**Когда:** дядя `U` **чёрный**, `N` — **левый** ребёнок `P`, `P` — **правый** ребёнок `G`.

**В коде:** `rb_right_rotate(tree, P)`, затем `rb_left_rotate(tree, G)`.

---

## До

```text
         [B] G
        /     \
    [B] U     [R] P
              /
           [R] N
```

---

## Промежуточно (rotate_right(P))

```text
         [B] G
        /     \
    [B] U     [R] N
              \
               [R] P
```

---

## После (rotate_left(G))

```text
      [B] P
     /     \
 [R] G   [R] N
 /
[B] U
```

Зеркало `zigzag_lr.md` для правой ветки дедушки.
