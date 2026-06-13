#include "test_runner.h"
#include <vector>

typedef int (*test_case_run)(int argc, char **argv);

typedef struct test_case {
    const char *name;
    const char *help;
    test_case_run case_run;
    int def_argc;
    char **def_argv;
} test_case_t;

#define TEST_DECLARE(name, help_str, def_argc, def_argv...)                    \
    int test_##name##_run(int argc, char **argv);                              \
    char *test_##name##_argv[def_argc] = {def_argv};                           \
    test_case_t test_entry_##name = {#name, help_str, test_##name##_run,       \
                                     def_argc, test_##name##_argv}

#define ENTRY(name) &test_entry_##name

/* ================== 测试用例声明 ================== */

TEST_DECLARE(example, "示例测试用例", 0);

/* ================== 测试用例列表 ================== */

static test_case_t *TEST_CASES[] = {
    ENTRY(example),
};

static int cases_size = sizeof(TEST_CASES) / sizeof(test_case_t *);

int main(int argc, char **argv) {
    const char *case_name = nullptr;
    if (argc < 2) {
        case_name = "example";
    } else {
        case_name = argv[1];
    }

    if (!case_name || strlen(case_name) == 0) {
        printf("\x1B[91mERROR: must specify test case name\x1B[0m\n");
        return 0;
    }

    if (!strcmp("help", case_name) || !strcmp("h", case_name)) {
        printf("Usage: %s <case_name> [args...]\n\n", argv[0]);
        printf("Available test cases:\n");
        for (int i = 0; i < cases_size; ++i) {
            test_case_t *tc = TEST_CASES[i];
            printf("  %-20s %s\n", tc->name, tc->help);
        }
        return 0;
    }

    test_case_t *test_case = nullptr;
    for (int i = 0; i < cases_size; ++i) {
        test_case_t *tc = TEST_CASES[i];
        if (!strcmp(tc->name, case_name)) {
            test_case = tc;
            break;
        }
    }

    if (!test_case) {
        printf("\x1B[91mERROR: test case '%s' not found\x1B[0m\n", case_name);
        return 0;
    }

    int run_argc;
    char **run_argv;
    if (argc <= 2) {
        run_argc = test_case->def_argc;
        run_argv = test_case->def_argv;
    } else {
        run_argc = argc - 2;
        run_argv = argv + 2;
    }

    return test_case->case_run(run_argc, run_argv);
}
