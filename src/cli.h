// Module for parsing command lines from envars and configs
#ifndef CLI_H_
#define CLI_H_

typedef enum {
    CLI_DEFAULT,
    CLI_ENVAR,
    CLI_CONFIG,
} Cli_Source;

typedef void (Param_Append)(Cmd *cmd, void *data);

typedef struct {
    const char *name;
    Param_Append *append;
    void *data;
    const char *description;
} Param;

Param_Append param_append_cstr;
Param_Append param_append_files;

Param *find_param_by_name(Param *params, size_t params_count, const char *name);

bool parse_cli_with_params(Cmd *cmd, Cli_Source cli_source, const char *envar, const char *cli, Param *params, size_t params_count, size_t *sub_count);

#endif // CLI_H_
