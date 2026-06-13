#include "test_runner.h"

TEST_IMPL(example) {
    printf("Running example test...\n");

    int a = 10;
    int b = 20;
    TEST_CHECK(a + b == 30);
    TEST_CHECK(a * b == 200);

    printf("\x1B[92mExample test passed!\x1B[0m\n");
    return EXIT_SUCCESS;
}
