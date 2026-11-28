/*
 * Copyright (C) 2026 Adrien Saad
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Affero General Public License as
 * published by the Free Software Foundation, either version 3 of the
 * License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU Affero General Public License for more details.
 *
 * You should have received a copy of the GNU Affero General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 *
 */

#ifndef XTEE_PROGRAM_H
#define XTEE_PROGRAM_H

#include "xtee_config.h"
#include "xtee_date.h"
#include "xtee_dll.h"
#include "xtee_string.h"
#include "xtee_utils.h"

#define XTEE_PROGRAM_ID_MAX_LEN XTEE_MAX_ID_LEN

#define XTEE_PROGRAM_EXE_PATH_MAX_LEN (XTEE_VAR_VALUE_MAX_LEN - 1)

typedef struct XteeProgram {
        XteeEnvDataHandler env_data;
        XteeString id;
        XteeString exe_path;
        XteeString x11_display_str;
        XteeDate creation_date;
        XteeDllOverride *overrides;
        size_t overrides_n;
        XteeStringList args_list;
        bool is_x11_display_set;
        bool is_damavand_on;
        bool is_force_vsync_on;
} XteeProgram;

void xtee_init_program(XteeProgram program[static 1],
                const char id[static 1], const char exe_path[static 1]);
void xtee_free_program(XteeProgram program[static 1]);
void xtee_program_add_argument(XteeProgram program[restrict static 1],
                const char arg_str[restrict static 1]);
void xtee_program_remove_argument(XteeProgram program[static 1], size_t i);
void xtee_program_add_env_var(XteeProgram program[restrict static 1],
                const char env_name[restrict static 1],
                const char env_value[restrict static 1]);

/* On success, 0 is returned and error_str is left untouched.
 * Else, error_str will be set to point to a string with the error message. */
int xtee_program_set_executable_path(XteeProgram program[static 1],
                const char *exe_path, char **error_str);

#endif
