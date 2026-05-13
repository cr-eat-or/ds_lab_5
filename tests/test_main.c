#include <stdio.h>

/*
 * Агрегатор юнит-тестов: вызывает test_avl_basic_run и test_rb_basic_run, суммирует число
 * провалов (каждая expect_true даёт 1 при нарушении). Код возврата 0 только если оба модуля OK.
 */

int test_avl_basic_run(void);
int test_rb_basic_run(void);

int main(void) {
    int failed_avl = test_avl_basic_run();
    int failed_rb = test_rb_basic_run();
    int failed = failed_avl + failed_rb;

    if (failed == 0) {
        printf("All tests passed.\n");
        return 0;
    }

    printf("Tests failed: %d\n", failed);
    return 1;
}
