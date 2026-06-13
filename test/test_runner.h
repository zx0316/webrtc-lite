#ifndef TEST_RUNNER_H
#define TEST_RUNNER_H

#include <cstdio>
#include <cstdlib>
#include <cstring>

#define TEST_IMPL(name) int test_##name##_run(int argc, char **argv)

#define TEST_CHECK(c)                                                          \
    do {                                                                       \
        if (!(c)) {                                                            \
            printf("\x1B[91mCHECK FAILED: %s\x1B[0m\n", #c);                   \
            return EXIT_FAILURE;                                               \
        }                                                                      \
    } while (0)

inline char *get_str_argv(int i, int argc, char **argv) {
    if (i < argc) {
        return argv[i];
    }
    return nullptr;
}

inline int get_int_argv(int i, int argc, char **argv) {
    char *str = get_str_argv(i, argc, argv);
    if (str) {
        return atoi(str);
    }
    return 0;
}

#endif // TEST_RUNNER_H
