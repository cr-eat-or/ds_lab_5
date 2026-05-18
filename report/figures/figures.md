# Схемы работы деревьев

Пошаговые «до / промежуточно / после» для балансировки AVL и fixup RB. 

## Каталоги

| Папка | Содержание |
|-------|------------|
| [`avl_rotate/`](avl_rotate/) | Повороты LL, LR, RR, RL; примеры rebalance при вставке и удалении |
| [`rb_insert_fixup/`](rb_insert_fixup/) | Все случаи `rb_insert_fixup` |
| [`rb_delete_fixup/`](rb_delete_fixup/) | Основные случаи `rb_delete_fixup` (ветка «x слева»; зеркало — вторая ветка в коде) |

## AVL (`avl_rotate/`)

| Файл | Тема |
|------|------|
| [ll.md](avl_rotate/ll.md) | LL |
| [lr.md](avl_rotate/lr.md) | LR |
| [rr.md](avl_rotate/rr.md) | RR |
| [rl.md](avl_rotate/rl.md) | RL |
| [insert_rebalance.md](avl_rotate/insert_rebalance.md) | Вставка 30, 20, 10 |
| [delete_rebalance.md](avl_rotate/delete_rebalance.md) | Удаление листа 10 |

## RB insert (`rb_insert_fixup/`)

| Файл | Тема |
|------|------|
| [uncle_red.md](rb_insert_fixup/uncle_red.md) | Дядя красный |
| [line_ll.md](rb_insert_fixup/line_ll.md) | Линия LL |
| [zigzag_lr.md](rb_insert_fixup/zigzag_lr.md) | Ломаная LR |
| [line_rr.md](rb_insert_fixup/line_rr.md) | Линия RR |
| [zigzag_rl.md](rb_insert_fixup/zigzag_rl.md) | Ломаная RL |

## RB delete (`rb_delete_fixup/`)

| Файл | Тема |
|------|------|
| [sibling_red.md](rb_delete_fixup/sibling_red.md) | Брат красный |
| [sibling_black_nephews_black.md](rb_delete_fixup/sibling_black_nephews_black.md) | Брат чёрный, племянники чёрные / NULL |
| [far_nephew_red.md](rb_delete_fixup/far_nephew_red.md) | Дальний племянник красный |
| [near_nephew_red.md](rb_delete_fixup/near_nephew_red.md) | Ближний племянник красный |

## Обозначения RB

- `[R]` — красный узел (`node->red == true`)
- `[B]` — чёрный узел
- `NIL` — отсутствующий ребёнок (`NULL` в реализации, считается чёрным через `rb_is_red`)

## Связь с кодом

| Папка | Исходники |
|-------|-----------|
| `avl_rotate/` | `src/avl_tree.c` — `avl_balance`, `avl_rotate_*` |
| `rb_insert_fixup/` | `src/rb_tree.c` — `rb_insert_fixup` |
| `rb_delete_fixup/` | `src/rb_tree.c` — `rb_delete_fixup` после `rb_transplant` |
