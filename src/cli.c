#include "cli.h"

void param_append_cstr(Cmd *cmd, void *data)
{
    const char **cstr = data;
    cmd_append(cmd, *cstr);
}

void param_append_files(Cmd *cmd, void *data)
{
    File_Paths *files = data;
    da_foreach(const char *, file, files) {
        cmd_append(cmd, *file);
    }
}

Param *find_param_by_name(Param *params, size_t params_count, const char *name)
{
    for (size_t i = 0; i < params_count; ++i) {
        if (strcmp(name, params[i].name) == 0) {
            return &params[i];
        }
    }
    return NULL;
}

bool parse_cli_with_params(Cmd *cmd, Cli_Source cli_source, const char *envar, const char *cli, Param *params, size_t params_count, size_t *sub_count)
{
    bool result = true;
    Shlex s = {0};
    Shlex q = {0};

    shlex_init(&s, cli, cli + strlen(cli));

    while (shlex_next(&s)) {
        shlex_append_quoted(&q, s.string);
        if (*s.string == '%') {
            const char *name = temp_strdup(s.string + 1);
            if (*name == '%') {
                cmd_append(cmd, temp_strdup(name));
                continue;
            }

            Param *param = find_param_by_name(params, params_count, name);
            if (param) {
                param->append(cmd, param->data);
                if (sub_count) *sub_count += 1;
                continue;
            }

            int n = q.string_count - strlen(s.string);

            while (shlex_next(&s)) {
                shlex_append_quoted(&q, s.string);
            }

            if (params_count) {
                fprintf(stderr, "Available parameters:\n");
                fprintf(stderr, "\n");
                for (size_t i = 0; i < params_count; ++i) {
                    fprintf(stderr, "    %%%s - %s\n", params[i].name, params[i].description);
                }
                fprintf(stderr, "\n");
            }
            switch (cli_source) {
            case CLI_ENVAR: {
                const char *prefix = temp_sprintf("%s=\"", envar);
                const char *suffix = "\"";
                fprintf(stderr, "%s%s%s\n", prefix, shlex_join(&q), suffix);
                fprintf(stderr, "%*s^\n", n + (int)strlen(prefix), "");
                fprintf(stderr, "Error parsing command line. `%%%s` is not a valid command line parameter.\n", name);
            } break;
            case CLI_CONFIG: {
                TODO("Config file is not implemented yet");
            } break;
            case CLI_DEFAULT: {
                fprintf(stderr, "%s\n", shlex_join(&q));
                fprintf(stderr, "%*s^\n", n, "");
                fprintf(stderr, "Error parsing command line. `%%%s` is not a valid command line parameter.\n", name);
                UNREACHABLE("Default command line should never fail");
            } break;
            default:
                UNREACHABLE("Cli_Source");
            }
            return_defer(false);
        } else {
            cmd_append(cmd, temp_strdup(s.string));
        }
    }

defer:
    shlex_free(&s);
    shlex_free(&q);
    return result;
}

