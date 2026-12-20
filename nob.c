// Copyright (C) 2026  Alexey Kutepov <reximkut@gmail.com>
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation; either version 2 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License along
// with this program; if not, see <https://www.gnu.org/licenses/>.
#define _DEFAULT_SOURCE
#define NOB_IMPLEMENTATION
#define NOB_WARN_DEPRECATED
#define NOB_EXPERIMENTAL_TRACE_CMD_RUN_FAIL
#include "./thirdparty/nob.h"
#define FLAG_IMPLEMENTATION
#include "./thirdparty/flag.h"

#define BUILD_FOLDER      "build/"
#define SRC_FOLDER        "src/"
#define THIRDPARTY_FOLDER "thirdparty/"
#define TESTER_FOLDER     "tester/"

typedef enum {
    CC,
    GCC,
    CLANG,
    TCC,
    __compiler_count,
} Compiler;

bool make_build_h(Compiler compiler, bool lock);
const char *get_current_date(void);

static_assert(__compiler_count == 4, "Amount of compilers have changed");
const char *compiler_names[__compiler_count] = {
    [CC]    = "cc",
    [GCC]   = "gcc",
    [CLANG] = "clang",
    [TCC]   = "tcc",
};

bool compiler_by_name(const char *name, Compiler *compiler)
{
    for (int i = 0; i < __compiler_count; ++i) {
        if (strcmp(name, compiler_names[i]) == 0) {
            *compiler = i;
            return true;
        }
    }
    return false;
}

void cc(Cmd *cmd, Compiler compiler)
{
    static_assert(__compiler_count == 4, "Amount of compilers have changed");

    switch (compiler) {
    case CC:    cmd_append(cmd, "cc");    break;
    case GCC:   cmd_append(cmd, "gcc");   break;
    case CLANG: cmd_append(cmd, "clang"); break;
    case TCC:   cmd_append(cmd, "tcc");   break;
    case __compiler_count:
    default:
        UNREACHABLE("Compiler");
    }

    cmd_append(cmd, "-Wall");
    cmd_append(cmd, "-Wextra");
    cmd_append(cmd, "-Wswitch-enum");
    cmd_append(cmd, "-Wno-unused-function");
    cmd_append(cmd, "-I"THIRDPARTY_FOLDER);
    cmd_append(cmd, "-I"BUILD_FOLDER);
    cmd_append(cmd, "-I"SRC_FOLDER);
    if (compiler == CLANG) {
        cmd_append(cmd, "-fsanitize=memory");
        cmd_append(cmd, "-fsanitize=undefined");
    }
    cmd_append(cmd, "-ggdb");
}

int main(int argc, char **argv)
{
    GO_REBUILD_URSELF_PLUS(argc, argv, "./src/huid.h", "./src/huid.c", "./thirdparty/nob.h", "./thirdparty/flag.h");
    Cmd cmd = {0};

    bool test = false;
    bool run = false;
    bool help = false;
    bool debug = false;
    bool lock = false;
    char *compiler_name = NULL;
    flag_bool_var(&test, "test", false, "Run the tests after building");
    flag_bool_var(&run, "run", false, "Run the app after the build");
    flag_bool_var(&debug, "debug", false, "Run the app in the debugger (gf2 specifically)");
    flag_bool_var(&help, "help", false, "Print this help message");
    flag_bool_var(&lock, "lock", false, "Enable locking tasks/ directory feature on each subcommand");
    flag_str_var(&compiler_name, "cc", "cc", "Compiler to use");

    if (!flag_parse(argc, argv)) {
        fprintf(stderr, "Usage: %s [OPTIONS]\n", flag_program_name());
        flag_print_options(stderr);
        flag_print_error(stderr);
        return 1;
    }

    Compiler compiler;
    if (!compiler_by_name(compiler_name, &compiler)) {
        nob_log(ERROR, "Unknown compiler \"%s\"", compiler_name);
        nob_log(ERROR, "Supported compilers:");
        for (int i = 0; i < __compiler_count; ++i) {
            nob_log(ERROR, "  %s", compiler_names[i]);
        }
        return 1;
    }

    argc = flag_rest_argc();
    argv = flag_rest_argv();

    if (help) {
        fprintf(stderr, "Usage: %s [OPTIONS]\n", flag_program_name());
        flag_print_options(stderr);
        return 0;
    }

    if (!mkdir_if_not_exists(BUILD_FOLDER)) return 1;

    if (!make_build_h(compiler, lock)) return 1;

    cc(&cmd, compiler);
    cmd_append(&cmd, "-o", BUILD_FOLDER"tatr");
    cmd_append(&cmd, SRC_FOLDER"tatr.c");
    if (!cmd_run(&cmd)) return 1;

    if (test) {
        cc(&cmd, compiler);
        cmd_append(&cmd, "-DTASKS_TEST");
        cmd_append(&cmd, "-o", BUILD_FOLDER"tatr-test");
        cmd_append(&cmd, SRC_FOLDER"tatr.c");
        if (!cmd_run(&cmd)) return 1;

        cmd_append(&cmd, BUILD_FOLDER"tatr-test");
        if (!cmd_run(&cmd)) return 1;

        cc(&cmd, compiler);
        cmd_append(&cmd, "-o", BUILD_FOLDER"tester");
        cmd_append(&cmd, TESTER_FOLDER"tester.c");
        if (!cmd_run(&cmd)) return 1;

        cmd_append(&cmd, BUILD_FOLDER"tester");
        cmd_append(&cmd, BUILD_FOLDER);
        if (!cmd_run(&cmd)) return 1;
    }

    if (run) {
        if (debug) cmd_append(&cmd, "gf2");
        cmd_append(&cmd, BUILD_FOLDER"tatr");
        if (!debug) da_append_many(&cmd, argv, argc);
        if (!cmd_run(&cmd)) return 1;
    }

    return 0;
}

bool make_build_h(Compiler compiler, bool lock)
{
    bool result = true;

    Cmd cmd = {0};
    String_Builder sb_build_h = {0};
    String_Builder sb_compiler_version_txt = {0};
    String_Builder sb_tasks_readme_md = {0};
    String_Builder sb_git_hash = {0};

    sb_appendf(&sb_build_h, "#ifndef BUILD_H_\n");
    sb_appendf(&sb_build_h, "#define BUILD_H_\n");

    switch (sb_append_git_hash(&sb_git_hash, BUILD_FOLDER)) {
    case GIT_HASH_OK:
        sb_appendf(&sb_build_h, "#define GIT_HASH \"%"SB_Fmt2"\"\n", SB_Arg(sb_git_hash));
        break;
    case GIT_HASH_NO_GIT:
        nob_log(WARNING, "git hash will not be included in `tatr-version`");
        break;
    case GIT_HASH_ERROR:
        return_defer(false);
    default:
        UNREACHABLE("Git_Hash_Result");
    }

    static_assert(__compiler_count == 4, "Amount of compilers have changed");
    switch (compiler) {
    case CC:    cmd_append(&cmd, "cc",    "--version"); break;
    case GCC:   cmd_append(&cmd, "gcc",   "--version"); break;
    case CLANG: cmd_append(&cmd, "clang", "--version"); break;
    case TCC:   cmd_append(&cmd, "tcc",   "--version"); break;
    case __compiler_count:
    default:
        UNREACHABLE("Compiler");
    }
    if (cmd_run(&cmd, .stdout_path = BUILD_FOLDER"compiler-version.txt")) {
        if (!read_entire_file(BUILD_FOLDER"compiler-version.txt", &sb_compiler_version_txt)) return_defer(false);
        String_View compiler_version_txt = sb_to_sv(sb_compiler_version_txt);
        String_View compiler_version = sv_chop_by_delim(&compiler_version_txt, '\n');
        sb_appendf(&sb_build_h, "#define COMPILER_VERSION \""SV_Fmt"\"\n", SV_Arg(compiler_version));
    } else {
        nob_log(WARNING, "compiler version will not be included in `tatr-version`");
    }

    sb_appendf(&sb_build_h, "#define BUILD_TIME \"%s\"\n", get_current_date());

    const char *tasks_readme_md_file = "tasks/README.md";
    if (file_exists(tasks_readme_md_file)) {
        if (!read_entire_file(tasks_readme_md_file, &sb_tasks_readme_md)) return_defer(false);
        sb_appendf(&sb_build_h, "unsigned char tasks_readme_md[] = {\n");
        for (size_t i = 0; i < sb_tasks_readme_md.count;) {
            sb_appendf(&sb_build_h, "    ");
            for (size_t j = 0; i < sb_tasks_readme_md.count && j < 20; ++i, ++j) {
                sb_appendf(&sb_build_h, "0x%02X,", sb_tasks_readme_md.items[i]);
            }
            sb_appendf(&sb_build_h, "\n");
        }
        sb_appendf(&sb_build_h, "};\n");
        sb_appendf(&sb_build_h, "#define TASKS_README_MD tasks_readme_md\n");
    } else {
        nob_log(WARNING, "%s file doesn't exist. `tatr-init` will not create it along with the tasks/ folder", tasks_readme_md_file);
    }

    if (lock) {
        sb_appendf(&sb_build_h, "#define TASKS_LOCK\n");
    }
    sb_appendf(&sb_build_h, "#endif // BUILD_H_\n");

    if (!write_entire_file(BUILD_FOLDER"build.h", sb_build_h.items, sb_build_h.count)) return_defer(false);
    nob_log(INFO, "Generated "BUILD_FOLDER"build.h");

defer:
    free(cmd.items);
    free(sb_build_h.items);
    free(sb_compiler_version_txt.items);
    free(sb_tasks_readme_md.items);
    free(sb_git_hash.items);
    return result;
}

const char *get_current_date(void)
{
    static const char *WEEKDAYS[] = {
        "Sun", "Mon", "Tue",
        "Wed", "Thu", "Fri",
        "Sat",
    };

    static const char *MONTHS[] = {
        "Jan", "Feb", "Mar",
        "Apr", "May", "Jun",
        "Jul", "Aug", "Sep",
        "Oct", "Nov", "Dec",
    };

    time_t rawtime;
    time(&rawtime);
    struct tm *timeinfo = localtime(&rawtime);

    String_Builder sb = {0};
    sb_appendf(&sb, "%s, ",  ARRAY_GET(WEEKDAYS, timeinfo->tm_wday));
    sb_appendf(&sb, "%02d ", timeinfo->tm_mday);
    sb_appendf(&sb, "%s ",   ARRAY_GET(MONTHS, timeinfo->tm_mon));
    sb_appendf(&sb, "%04d ", timeinfo->tm_year+1900);
    sb_appendf(&sb, "%02d:", timeinfo->tm_hour);
    sb_appendf(&sb, "%02d:", timeinfo->tm_min);
    sb_appendf(&sb, "%02d ", timeinfo->tm_sec);
    sb_appendf(&sb, "%s",    timeinfo->tm_zone);
    sb_append_null(&sb);
    return sb.items;
}
