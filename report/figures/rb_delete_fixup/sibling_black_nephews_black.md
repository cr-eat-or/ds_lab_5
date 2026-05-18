# RB delete fixup: брат чёрный, племянники чёрные

**Когда:** брат `S` **чёрный**, оба его ребёнка **чёрные** (или отсутствуют — в проекте `NULL` трактуется как чёрный «лист»).

**В коде:** если `sibling != NULL`, то `sibling->red = true`; `fix_cursor = fix_parent`, подъём к деду (`rb_delete_fixup`).

---

## До

```text
          [B] дед
         /
      [B] P          ← родитель
     /     \
  [B] x   [B] S      ← брат
         /   \
      (NIL)(NIL)     ← оба племянника «чёрные»
```

`x` — левый ребёнок `P` (зеркальный случай — когда `x` справа, брат слева).

---

## После

```text
          [B] дед
         /
      [B] P          ← дефицит чёрной высоты переехал сюда
     /     \
  [B] x   [R] S      ← S перекрашен в красный (если S не NULL)
```

---

## Без NIL-узлов в коде

Если у `P` **нет** правого ребёнка, `sibling == NULL` — в `src/rb_tree.c` это **тот же случай**: дефицит переносится на `P` без перекраски несуществующего брата.

```c
if (sibling == NULL || (!rb_is_red(sibling->left) && !rb_is_red(sibling->right))) {
    if (sibling != NULL) sibling->red = true;
    fix_cursor = fix_parent;
    fix_parent = fix_parent->parent;
}
```
