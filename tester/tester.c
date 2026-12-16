#define NOB_IMPLEMENTATION
#include "nob.h"
#include "huid.h"

typedef struct {
    Cmd cmd;
    const char *saved_cwd;
    String_Builder sb;
    const char *build_folder;
} Test_Runner;

// TODO: doesn't work in multi-threaded environment
Log_Handler *saved_log_handler = NULL;

void suppress_errors_log_handler(Log_Level level, const char *fmt, va_list args)
{
    if (level == ERROR) return;
    saved_log_handler(level, fmt, args);
}

#define cmd_run_expecting_failure(cmd, ...) cmd_run_expecting_failure_opt((cmd), __FILE__, __LINE__, NOB_CLIT(Nob_Cmd_Opt){ __VA_ARGS__ })
bool cmd_run_expecting_failure_opt(Cmd *cmd, const char *file_loc, int line_loc, Nob_Cmd_Opt opt)
{
    saved_log_handler = get_log_handler();
    set_log_handler(suppress_errors_log_handler);
    bool success = cmd_run_opt(cmd, opt);
    set_log_handler(saved_log_handler);
    if (success) nob_log(ERROR, "Command succeeded, but should've failed");
    return !success;
}

#define test_runner_begin(r) test_runner_begin_impl(__func__, (r))
bool test_runner_begin_impl(const char *func_name, Test_Runner *r)
{
    assert(r->saved_cwd == NULL && "Nested test runs are not supported");
    r->saved_cwd = get_current_dir_temp();
    r->sb.count = 0;

    nob_log(INFO, "Running %s...", func_name);

    const char *tatr_file = temp_sprintf("%s/tatr", r->build_folder);
    const char *test_folder = temp_sprintf("%s/test/", r->build_folder);
    const char *tatr_file_in_test_folder = temp_sprintf("%s/test/tatr", r->build_folder);

    if (file_exists(test_folder)) {
        if (!delete_directory_recursively(test_folder)) return false;
    }
    if (!mkdir_if_not_exists(test_folder)) return false;
    if (!copy_file(tatr_file, tatr_file_in_test_folder)) return false;

    set_current_dir(test_folder);

    return true;
}

void test_runner_finish(Test_Runner *r)
{
    assert(r->saved_cwd != NULL && "No corresponding test_runner_begin()");
    set_current_dir(r->saved_cwd);
    r->saved_cwd = NULL;
}

#define assert_test_output(output_label, expected_stdout, actual_stdout) \
    assert_test_output_loc(__FILE__, __LINE__, output_label, expected_stdout, actual_stdout)
bool assert_test_output_loc(const char *file_loc, int line_loc, const char *output_label, String_View expected_stdout, String_View actual_stdout)
{
    if (!sv_eq(expected_stdout, actual_stdout)) {
        nob_log(ERROR, "%s:%d: UNEXPECTED %s !!!", file_loc, line_loc, output_label);
        nob_log(ERROR, "EXPECTED:");
        fprintf(stderr, SV_Fmt"\n", SV_Arg(expected_stdout));
        nob_log(ERROR, "ACTUAL:");
        fprintf(stderr, SV_Fmt"\n", SV_Arg(actual_stdout));
        return false;
    }
    return true;
}

bool test_ls_query_negation_of_complex_expression_in_parens(const char *file_loc, int line_loc, Test_Runner *r)
{
    bool result = true;

    if (!test_runner_begin(r)) return_defer(false);

    cmd_append(&r->cmd, "./tatr");
    cmd_append(&r->cmd, "ls");
    cmd_append(&r->cmd, "-debug");
    cmd_append(&r->cmd, "not [tagged or :bug and :test and :foo and :bar]");
    if (!cmd_run(&r->cmd, .stdout_path = "stdout.txt", .stderr_path = "stderr.txt")) return_defer(false);

    r->sb.count = 0;
    if (!read_entire_file("stdout.txt", &r->sb)) return_defer(false);
    if (!assert_test_output(
        "STDOUT",
        sv_from_cstr(
            "QUERY TOKENS:\n"
            "    not\n"
            "    [\n"
            "    tagged\n"
            "    or\n"
            "    :bug\n"
            "    and\n"
            "    :test\n"
            "    and\n"
            "    :foo\n"
            "    and\n"
            "    :bar\n"
            "    ]\n"
            "\n"
            "QUERY OPS:\n"
            "    QOP_TAGGED\n"
            "    QOP_TAG bug\n"
            "    QOP_TAG test\n"
            "    QOP_AND\n"
            "    QOP_TAG foo\n"
            "    QOP_AND\n"
            "    QOP_TAG bar\n"
            "    QOP_AND\n"
            "    QOP_OR\n"
            "    QOP_NOT\n"),
        sb_to_sv(r->sb))) return false;

    r->sb.count = 0;
    if (!read_entire_file("stderr.txt", &r->sb)) return_defer(false);
    if (!assert_test_output("STDERR", (String_View){0}, sb_to_sv(r->sb))) return false;

defer:
    test_runner_finish(r);
    if (!result) fprintf(stderr, "%s:%d: TEST FAILED\n", file_loc, line_loc);
    return result;
}

bool test_ls_query_not_stuck_to_open_paren(const char *file_loc, int line_loc, Test_Runner *r)
{
    bool result = true;

    if (!test_runner_begin(r)) return_defer(false);

    cmd_append(&r->cmd, "./tatr");
    cmd_append(&r->cmd, "ls");
    cmd_append(&r->cmd, "-debug");
    cmd_append(&r->cmd, "not[:bug and :test] and :query");
    if (!cmd_run(&r->cmd, .stdout_path = "stdout.txt", .stderr_path = "stderr.txt")) return_defer(false);

    r->sb.count = 0;
    if (!read_entire_file("stdout.txt", &r->sb)) return_defer(false);
    if (!assert_test_output(
        "STDOUT",
        sv_from_cstr(
            "QUERY TOKENS:\n"
            "    not\n"
            "    [\n"
            "    :bug\n"
            "    and\n"
            "    :test\n"
            "    ]\n"
            "    and\n"
            "    :query\n"
            "\n"
            "QUERY OPS:\n"
            "    QOP_TAG bug\n"
            "    QOP_TAG test\n"
            "    QOP_AND\n"
            "    QOP_NOT\n"
            "    QOP_TAG query\n"
            "    QOP_AND\n"),
        sb_to_sv(r->sb))) return_defer(false);

    r->sb.count = 0;
    if (!read_entire_file("stderr.txt", &r->sb)) return_defer(false);
    if (!assert_test_output("STDERR", (String_View){0}, sb_to_sv(r->sb))) return_defer(false);

defer:
    test_runner_finish(r);
    if (!result) fprintf(stderr, "%s:%d: TEST FAILED\n", file_loc, line_loc);
    return result;
}

bool test_ls_query_report_error_utf8(const char *file_loc, int line_loc, Test_Runner *r)
{
    bool result = true;

    if (!test_runner_begin(r)) return_defer(false);

    cmd_append(&r->cmd, "./tatr");
    cmd_append(&r->cmd, "ls");
    cmd_append(&r->cmd, "-debug");
    cmd_append(&r->cmd, ":привет hello");
    if (!cmd_run_expecting_failure(&r->cmd, .stdout_path = "stdout.txt", .stderr_path = "stderr.txt")) {
        return_defer(false);
    }

    r->sb.count = 0;
    if (!read_entire_file("stdout.txt", &r->sb)) return_defer(false);
    if (!assert_test_output("STDOUT", SVNULL, sb_to_sv(r->sb))) return_defer(false);

    r->sb.count = 0;
    if (!read_entire_file("stderr.txt", &r->sb)) return_defer(false);
    if (!assert_test_output(
        "STDERR",
        sv_from_cstr(
            "Supported infix operators:\n"
            "\n"
            "    and  or                  - logical operators\n"
            "    lt  le  gt  ge  eq  ne   - comparison operators\n"
            "\n"
            ":привет hello\n"
            "        ^\n"
            "ERROR: Unexpected infix operator `hello`\n"),
       sb_to_sv(r->sb))) return_defer(false);

defer:
    test_runner_finish(r);
    if (!result) fprintf(stderr, "%s:%d: TEST FAILED\n", file_loc, line_loc);
    return result;
}

bool test_ls_query_priority_above_20(const char *file_loc, int line_loc, Test_Runner *r)
{
    bool result = true;

    if (!test_runner_begin(r)) return_defer(false);

    cmd_append(&r->cmd, "./tatr");
    cmd_append(&r->cmd, "ls");
    cmd_append(&r->cmd, "-debug");
    cmd_append(&r->cmd, "priority gt 20");
    if (!cmd_run(&r->cmd, .stdout_path = "stdout.txt", .stderr_path = "stderr.txt")) return_defer(false);

    r->sb.count = 0;
    if (!read_entire_file("stdout.txt", &r->sb)) return_defer(false);
    if (!assert_test_output(
        "STDOUT",
        SVLIT(
            "QUERY TOKENS:\n"
            "    priority\n"
            "    gt\n"
            "    20\n"
            "\n"
            "QUERY OPS:\n"
            "    QOP_PRIORITY\n"
            "    QOP_INTEGER 20\n"
            "    QOP_GT\n"),
       sb_to_sv(r->sb))) return_defer(false);

    r->sb.count = 0;
    if (!read_entire_file("stderr.txt", &r->sb)) return_defer(false);
    if (!assert_test_output("STDERR", SVNULL, sb_to_sv(r->sb))) return_defer(false);

defer:
    test_runner_finish(r);
    if (!result) fprintf(stderr, "%s:%d: TEST FAILED\n", file_loc, line_loc);
    return result;
}

void sv_quote(String_View sv, String_Builder *quoted_sb)
{
    da_foreach (const char, x, &sv) {
        switch (*x) {
        case '\n': sb_appendf(quoted_sb, "\\n");  break;
        case '"':  sb_appendf(quoted_sb, "\\\""); break;
        case '\\': sb_appendf(quoted_sb, "\\\\"); break;
        default:   sb_append (quoted_sb, *x);     break;
        }
    }
}

size_t count_needles(String_View haystack, String_View needle)
{
    int index = sv_find(haystack, needle);
    size_t count = 0;
    while (index >= 0) {
        count += 1;
        haystack.data  += index + needle.count;
        haystack.count -= index + needle.count;
        index = sv_find(haystack, needle);
    }
    return count;
}

bool count_needles_in_file(const char *file_path, String_View needle, size_t *needle_count)
{
    bool result = true;
    String_Builder sb = {0};
    if (!read_entire_file(file_path, &sb)) return_defer(false);
    *needle_count = count_needles(sb_to_sv(sb), needle);
defer:
    free(sb.items);
    return result;
}

bool expect_needle_count_in_file(const char *file_loc, int line_loc, const char *file_path, String_View needle, size_t expected_needle_count)
{
    String_Builder sb = {0};
    bool result = true;
    size_t needle_count = 0;
    if (!count_needles_in_file(file_path, needle, &needle_count)) return_defer(false);
    if (needle_count != expected_needle_count) {
        sv_quote(needle, &sb);
        String_View quoted_needle = sb_to_sv(sb);
        fprintf(stderr, "%s:%d: Expected %zu \""SV_Fmt"\" in %s but got %zu\n", file_loc, line_loc, expected_needle_count, SV_Arg(quoted_needle), file_path, needle_count);
        return_defer(false);
    }
defer:
    free(sb.items);
    return result;
}

bool count_newlines_in_file(const char *file_path, size_t *newline_count)
{
    return count_needles_in_file(file_path, SVLIT("\n"), newline_count);
}

bool expect_newline_count_in_file(const char *file_loc, int line_loc, const char *file_path, size_t expected_newline_count)
{
    return expect_needle_count_in_file(file_loc, line_loc, file_path, SVLIT("\n"),  expected_newline_count);
}

bool test_tatr_todo_empty_input(const char *file_loc, int line_loc, Test_Runner *r)
{
    bool result = true;

    if (!test_runner_begin(r)) return_defer(false);

    cmd_append(&r->cmd, "./tatr", "init");
    if (!cmd_run(&r->cmd, .stdout_path = "stdout.txt")) return_defer(false);

    if (!write_entire_file("empty.txt", NULL, 0)) return_defer(false);

    sb_appendf(&r->sb, "// TO""DO: test\n");

    if (!write_entire_file("test.c", r->sb.items, r->sb.count)) return_defer(false);

    cmd_append(&r->cmd, "./tatr");
    cmd_append(&r->cmd, "todo");
    cmd_append(&r->cmd, "test.c");
    if (!cmd_run(&r->cmd, .stdin_path = "empty.txt")) return_defer(false);

defer:
    test_runner_finish(r);
    if (!result) fprintf(stderr, "%s:%d: TEST FAILED\n", file_loc, line_loc);
    return result;
}

bool test_tatr_tag_task_without_tags_property(const char *file_loc, int line_loc, Test_Runner *r)
{
    bool result = true;

    if (!test_runner_begin(r)) return_defer(false);

    cmd_append(&r->cmd, "./tatr", "init");
    if (!cmd_run(&r->cmd, .stdout_path = "stdout.txt")) return_defer(false);

    const char *task_id = temp_new_huid(NULL);
    if (!mkdir_if_not_exists(temp_sprintf("tasks/%s", task_id))) return_defer(false);
    const char *task_md_path = temp_sprintf("tasks/%s/TASK.md", task_id);

    sb_appendf(&r->sb, "# Test\n");
    sb_appendf(&r->sb, "\n");
    sb_appendf(&r->sb, "- PRIORITY: 69\n");
    sb_appendf(&r->sb, "- STATUS: OPEN\n");
    sb_appendf(&r->sb, "\n");
    sb_appendf(&r->sb, "A task without TAGS property\n");
    if (!write_entire_file(task_md_path, r->sb.items, r->sb.count)) return_defer(false);

    cmd_append(&r->cmd, "./tatr", "ls", "-update", "+aboba", "any");
    if (!cmd_run(&r->cmd, .stdout_path = "stdout.txt")) return_defer(false);

    if (!expect_needle_count_in_file(__FILE__, __LINE__, task_md_path, SVLIT("aboba"), 1)) return_defer(false);

defer:
    test_runner_finish(r);
    if (!result) fprintf(stderr, "%s:%d: TEST FAILED\n", file_loc, line_loc);
    return result;
}

bool test_tatr_todo_sanity(const char *file_loc, int line_loc, Test_Runner *r)
{
    bool result = true;

    test_runner_begin(r);

    cmd_append(&r->cmd, "./tatr", "init");
    if (!cmd_run(&r->cmd, .stdout_path = "stdout.txt")) return_defer(false);

    cmd_append(&r->cmd, "./tatr", "ls", "-id");
    if (!cmd_run(&r->cmd, .stdout_path = "stdout.txt")) return_defer(false);
    if (!expect_newline_count_in_file(__FILE__, __LINE__, "stdout.txt", 1)) return_defer(false);

    r->sb.count = 0;
    sb_appendf(&r->sb, "y\n");
    sb_appendf(&r->sb, "n\n");
    sb_appendf(&r->sb, "y\n");
    if (!write_entire_file("stdin.txt", r->sb.items, r->sb.count)) return_defer(false);

    r->sb.count = 0;
    sb_appendf(&r->sb, "// TO""DO: task 1\n");
    sb_appendf(&r->sb, "/* TO""DO: task 2\n");
    sb_appendf(&r->sb, "*/\n");
    sb_appendf(&r->sb, "# TO""DO: task 3\n");
    if (!write_entire_file("todos", r->sb.items, r->sb.count)) return_defer(false);

    cmd_append(&r->cmd, "./tatr", "todo", "./todos");
    if (!cmd_run(&r->cmd, .stdin_path = "stdin.txt", .stdout_path = "stdout.txt")) return_defer(false);
    if (!expect_needle_count_in_file(__FILE__, __LINE__, "./todos", SVLIT("\n"),   4)) return_defer(false);
    if (!expect_needle_count_in_file(__FILE__, __LINE__, "./todos", SVLIT("TO""DO"), 1)) return_defer(false);
    if (!expect_needle_count_in_file(__FILE__, __LINE__, "./todos", SVLIT("TASK"), 2)) return_defer(false);

    cmd_append(&r->cmd, "./tatr", "ls", "-id");
    if (!cmd_run(&r->cmd, .stdout_path = "stdout.txt")) return_defer(false);
    if (!expect_newline_count_in_file(__FILE__, __LINE__, "stdout.txt", 2)) return_defer(false);

defer:
    test_runner_finish(r);
    if (!result) fprintf(stderr, "%s:%d: TEST FAILED\n", file_loc, line_loc);
    return result;
}

bool test_tatr_new_sanity(const char *file_loc, int line_loc, Test_Runner *r)
{
    bool result = true;

    if (!test_runner_begin(r)) return_defer(false);

    cmd_append(&r->cmd, "./tatr", "init");
    if (!cmd_run(&r->cmd, .stdout_path = "stdout.txt")) return_defer(false);

    cmd_append(&r->cmd, "./tatr", "new");
    cmd_append(&r->cmd, "-p", "69");
    cmd_append(&r->cmd, "-t", "foo,bar,baz");
    cmd_append(&r->cmd, "Sanity check task");
    if (!cmd_run(&r->cmd, .stdout_path = "stdout.txt")) return_defer(false);

defer:
    test_runner_finish(r);
    if (!result) fprintf(stderr, "%s:%d: TEST FAILED\n", file_loc, line_loc);
    return result;
}

bool test_tatr_ls_incomplete_query(const char *file_loc, int line_loc, Test_Runner *r)
{
    bool result = true;
    if (!test_runner_begin(r)) return_defer(false);

    cmd_append(&r->cmd, "./tatr");
    cmd_append(&r->cmd, "ls");
    if (!cmd_run_expecting_failure(&r->cmd, .stderr_path = "stderr.txt")) {
        return_defer(false);
    }

    r->sb.count = 0;
    if (!read_entire_file("stderr.txt", &r->sb)) return_defer(false);
    if (!assert_test_output(
        "STDERR",
        SVLIT(
            "What are primary expressions:\n"
            "\n"
            "    :<tag>         - checks if task has a tag\n"
            "    [ <expr> ]     - same as previous but for Bash users\n"
            "    not <primary>  - negation of a primary expression\n"
            "    any            - expression that always returns true\n"
            "    tagged         - checks if a task is tagged\n"
            "    priority       - priority of a task as an integer\n"
            "    <number>       - signed integer\n"
            "    <huid>         - valid id of a task\n"
            "\n"
            ":bug and\n"
            "        ^\n"
            "ERROR: Primary expression is expected here.\n"),
        sb_to_sv(r->sb))) return_defer(false);

defer:
    test_runner_finish(r);
    if (!result) fprintf(stderr, "%s:%d: TEST FAILED\n", file_loc, line_loc);
    return result;
}

void usage(const char *program_name)
{
    fprintf(stderr, "Usage: %s <build-folder>\n", program_name);
}

int main(int argc, char **argv)
{
    const char *program_name = shift(argv, argc);

    if (argc <= 0) {
        usage(program_name);
        fprintf(stderr, "ERROR: no build folder is provided\n");
        return 1;
    }

    Test_Runner r = {0};
    r.build_folder = shift(argv, argc);
    if (!test_ls_query_negation_of_complex_expression_in_parens(__FILE__, __LINE__, &r)) return 1;
    if (!test_ls_query_not_stuck_to_open_paren(__FILE__, __LINE__, &r)) return 1;
    if (!test_ls_query_report_error_utf8(__FILE__, __LINE__, &r)) return 1;
    if (!test_ls_query_priority_above_20(__FILE__, __LINE__, &r)) return 1;
    if (!test_tatr_new_sanity(__FILE__, __LINE__, &r)) return 1;
    if (!test_tatr_todo_sanity(__FILE__, __LINE__, &r)) return 1;
    if (!test_tatr_tag_task_without_tags_property(__FILE__, __LINE__, &r)) return 1;
    if (!test_tatr_todo_empty_input(__FILE__, __LINE__, &r)) return 1;
    if (!test_tatr_ls_incomplete_query(__FILE__, __LINE__, &r)) return 1;
    return 0;
}

#include "huid.c"
