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

#include "xtee_gui.h"
#include "xtee_error.h"
#include "xtee_file.h"
#include "xtee_gui_help.h"
#include "xtee_gui_new_prefix.h"
#include "xtee_gui_new_program.h"
#include "xtee_gui_preferences.h"
#include "xtee_gui_prefix_options.h"
#include "xtee_gui_program_options.h"
#include "xtee_paths.h"
#include "xtee_state.h"
#include "xtee_system.h"
#include "xtee_utils.h"
#include "xteetotaller.h"

#include <Xm/AtomMgr.h>
#include <Xm/FileSB.h>
#include <Xm/Form.h>
#include <Xm/Frame.h>
#include <Xm/Label.h>
#include <Xm/LabelG.h>
#include <Xm/List.h>
#include <Xm/MainW.h>
#include <Xm/MessageB.h>
#include <Xm/Protocols.h>
#include <Xm/PushB.h>
#include <Xm/RowColumn.h>
#include <Xm/SelectioB.h>
#include <Xm/ToggleBG.h>

#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define XTEE_GUI_START_WIDTH 750
#define XTEE_GUI_START_HEIGHT 525

typedef struct XteePushButtonData {
        const char *id;
        char *label;
        Widget *w;
} XteePushButtonData;

typedef struct XteeWorkAreaStruct {
        Widget parent_form;
        Widget programs_form;
        Widget programs_frame;
        Widget programs_frame_title;
        Widget programs_list;
        Widget programs_buttons;
        Widget start_program_btn;
        Widget program_info_btn;
        Widget program_options_btn;
        Widget remove_program_btn;
        Widget prefix_frame;
        Widget prefix_frame_title;
        Widget prefix_form;
        Widget prefix_info_label;
} XteeWorkAreaStruct;

typedef struct XteeGuiMainData {
        XteeWorkAreaStruct work_area_struct;
        XtAppContext app_context;
        Widget toplevel;
        Widget main_win;
        Widget menubar;
        Widget file_menu;
        Widget edit_menu;
        Widget prefix_menu;
        Widget wine_menu;
        Widget help_menu;
        Widget message_area_label;
} XteeGuiMainData;

typedef struct XteeGuiData {
        XteeGuiBasicFormDialog program_options_dialog;
        XteeGuiBasicFormDialog new_prefix_dialog;
        XteeGuiBasicFormDialog prefs_dialog;
        XteeGuiBasicFormDialog prefix_options_dialog;
        XteeGuiBasicFormDialog new_program_dialog;
} XteeGuiData;

XteeGuiData xtee_gui_data_struct = { 0 };

static const char *prefix_button_id = "button_2";
static const char *wine_button_id = "button_3";

static struct XteeGuiMainData main_gui_data = { 0 };

static XteePushButtonData programs_btns_data[] = {
        { "start_program_btn", "Start program",
                &main_gui_data.work_area_struct.start_program_btn },
        { "program_info_btn", "Program info",
                &main_gui_data.work_area_struct.program_info_btn },
        { "program_options_btn", "Program options",
                &main_gui_data.work_area_struct.program_options_btn },
        { "remove_program_btn", "Remove program",
                &main_gui_data.work_area_struct.remove_program_btn },
};

static const int start_program_btn_i = 0;
static const int program_info_btn_i = 1;
static const int program_options_btn_i = 2;
static const int remove_program_btn_i = 3;

static Widget main_working_dialog = NULL;

char *
XmString_to_char_str(XmString xmstr[static 1])
{
        return (char *)XmStringUnparse(*xmstr, XmFONTLIST_DEFAULT_TAG,
                        XmCHARSET_TEXT, XmCHARSET_TEXT,
                        NULL, 0, XmOUTPUT_ALL);
}

static void
set_and_show_main_working_dialog(char title[static 1], char msg[static 1])
{
        if (!main_working_dialog) {
                Arg args[5];
                Cardinal n = 0;

                XtSetArg(args[n], XmNdialogStyle,
                                XmDIALOG_PRIMARY_APPLICATION_MODAL); n++;
                main_working_dialog = XmCreateWorkingDialog(
                                main_gui_data.main_win, "main_working_dialog",
                                args, n);
                XtUnmanageChild(XtNameToWidget(main_working_dialog, "OK"));
                xtee_gui_hide_dialog_cancel_button(main_working_dialog);
                xtee_gui_hide_dialog_help_button(main_working_dialog);
        }
        xtee_gui_set_dialog_title_message(main_working_dialog, title, msg);
        XtManageChild(main_working_dialog);
}

static void
hide_main_working_dialog(void)
{
        XtUnmanageChild(main_working_dialog);
}

void
xtee_gui_set_motif_label_string(Widget w, char s[static 1])
{
        XmString xmstr;

        xmstr = xtee_new_XmString(s);
        XtVaSetValues(w, XmNlabelString, xmstr, NULL);
        XmStringFree(xmstr);
}

static
XTEE_XT_CALLBACK_FUNC(destroy_dialog_cb)
{
        (void)client_data;
        (void)call_data;
        XtDestroyWidget(XtParent(w));
}

/* args array must have a minimum size of 10 just to be safe. */
static void
set_message_dialog_args(Arg args[10], unsigned int n[static 1],
                XmString dialog_title, XmString dialog_text)
{
        *n = 0;
        XtSetArg(args[*n], XmNdialogTitle, dialog_title); (*n)++;
        XtSetArg(args[*n], XmNmessageString, dialog_text); (*n)++;
        XtSetArg(args[*n], XmNdialogStyle,
                        XmDIALOG_PRIMARY_APPLICATION_MODAL); (*n)++;
        XtSetArg(args[*n], XmNnoResize, True); ;
        XtSetArg(args[*n], XmNresizePolicy, XmRESIZE_NONE); (*n)++;
        XtSetArg(args[*n], XmNdefaultButton, XmDIALOG_OK_BUTTON); (*n)++;
}

/* functions name prefixed with "gui_" to distinguish them from xtee_error
 * functions */
static void
gui_print_message_dialog(char msg[static 1], Widget parent, unsigned char type)
{
        Arg args[10];
        Widget dialog;
        XmString dialog_title, dialog_text;
        unsigned int n = 0;

        if (type != XmDIALOG_MESSAGE
                        && type != XmDIALOG_ERROR
                        && type != XmDIALOG_WARNING
                        && type != XmDIALOG_INFORMATION) {
                type = XmDIALOG_MESSAGE;
        }

        switch (type) {
                case XmDIALOG_ERROR:
                        dialog_title = xtee_new_XmString("Error");
                        break;
                case XmDIALOG_WARNING:
                        dialog_title = xtee_new_XmString("Warning");
                        break;
                case XmDIALOG_INFORMATION:
                        dialog_title = xtee_new_XmString("Information");
                        break;
                default:
                        dialog_title = xtee_new_XmString("Message");
                        break;
        }
        dialog_text = xtee_new_XmString(msg);
        set_message_dialog_args(args, &n, dialog_title, dialog_text);
        switch (type) {
                case XmDIALOG_ERROR:
                        dialog = XmCreateErrorDialog(parent,
                                        "error_dialog", args, n);
                        break;
                case XmDIALOG_WARNING:
                        dialog = XmCreateWarningDialog(parent,
                                        "warning_dialog", args, n);
                        break;
                case XmDIALOG_INFORMATION:
                        dialog = XmCreateInformationDialog(parent,
                                        "information_dialog", args, n);
                        break;
                default:
                        dialog = XmCreateMessageDialog(parent,
                                        "message_dialog", args, n);
                        break;
        }
        XmStringFree(dialog_title);
        XmStringFree(dialog_text);
        xtee_gui_hide_dialog_cancel_button(dialog);
        xtee_gui_disable_dialog_help_button(dialog);
        XtAddCallback(dialog, XmNunmapCallback, destroy_dialog_cb, NULL);
        XtManageChild(dialog);
}

void
gui_print_error_dialog(char msg[static 1], Widget parent)
{
        gui_print_message_dialog(msg, parent, XmDIALOG_ERROR);
}

void
gui_print_error_log_and_dialog(char msg[static 1], Widget parent)
{
        print_error(msg);
        gui_print_error_dialog(msg, parent);
}

void
gui_print_warning_dialog(char msg[static 1], Widget parent)
{
        gui_print_message_dialog(msg, parent, XmDIALOG_WARNING);
}

void
gui_print_info_dialog(char msg[static 1], Widget parent)
{
        gui_print_message_dialog(msg, parent, XmDIALOG_INFORMATION);
}

void
xtee_gui_set_message_area_string(char s[static 1])
{
        xtee_gui_set_motif_label_string(main_gui_data.message_area_label, s);
}

static void
disable_programs_btns(void)
{
        for (size_t i = 0; i < XTEE_ARRAY_LEN(programs_btns_data); ++i) {
                XtSetSensitive(*(programs_btns_data[i].w), False);
        }
}

static void
enable_programs_btns(void)
{
        for (size_t i = 0; i < XTEE_ARRAY_LEN(programs_btns_data); ++i) {
                XtSetSensitive(*(programs_btns_data[i].w), True);
        }
}

static void
reset_prefix_info_label(void)
{
        const XteeWorkAreaStruct *wa_struct;
        char *no_prefix_opened_str = "No prefix opened.";

        wa_struct = &main_gui_data.work_area_struct;

        xtee_gui_set_motif_label_string(wa_struct->prefix_info_label,
                        no_prefix_opened_str);
}

static void
update_prefix_info_label(void)
{
        const char *arch_str;
        char *source_str;
        const XteePrefix *current_prefix;

        current_prefix = xtee_state_get_loaded_prefix();
        arch_str = xtee_prefix_get_arch_string(current_prefix->arch);
        const char *strs_block[] = { "Id; ", current_prefix->id.s, "\n",
                "Wine prefix directory: ", current_prefix->wineprefix_dir.s,
                "\n",
                "Wine version: ", current_prefix->wine_version.s, "\n",
                "Architecture: ", arch_str, "\n",
                "Date created: ", current_prefix->creation_date.year,
                "-", current_prefix->creation_date.month,
                "-", current_prefix->creation_date.day,
                NULL,
        };
        source_str = xtee_string_merge_char_strings_block(strs_block);
        xtee_gui_set_motif_label_string(
                        main_gui_data.work_area_struct.prefix_info_label,
                        source_str);
        free(source_str);
}

void
refresh_programs_list(void)
{
        XmStringTable str_list;
        XteePrefix *current_prefix;
        Widget programs_list;

        if (!xtee_state_is_prefix_loaded) {
                return;
        }

        programs_list = main_gui_data.work_area_struct.programs_list;
        current_prefix = xtee_state_get_loaded_prefix();
        XmListDeleteAllItems(programs_list);
        if (!current_prefix->programs_n) {
                return;
        }

        str_list = malloc_or_exit(
                        current_prefix->programs_n * sizeof(XmString));
        for (size_t i = 0; i < current_prefix->programs_n; ++i) {
                str_list[i] = xtee_new_XmString(
                                current_prefix->programs_ids[i].s);
        }
        XtVaSetValues(programs_list,
                        XmNitemCount, (int)current_prefix->programs_n,
                        XmNitems, str_list,
                        NULL);
        for (size_t i = 0; i < current_prefix->programs_n; ++i) {
                XmStringFree(str_list[i]);
        }
        free(str_list);
}

static void
reset_main_win_state(void)
{
        Widget tmp_w;

        /* Disable Prefix and Wine menu */
        tmp_w = XtNameToWidget(main_gui_data.menubar, prefix_button_id);
        XtSetSensitive(tmp_w, False);
        tmp_w = XtNameToWidget(main_gui_data.menubar, wine_button_id);
        XtSetSensitive(tmp_w, False);
        disable_programs_btns();
        reset_prefix_info_label();
}

static void
refresh_prefix_gui(void)
{
        Widget tmp_w;

        /* Enable Prefix and Wine menu */
        tmp_w = XtNameToWidget(main_gui_data.menubar, prefix_button_id);
        XtSetSensitive(tmp_w, True);
        tmp_w = XtNameToWidget(main_gui_data.menubar, wine_button_id);
        XtSetSensitive(tmp_w, True);
        disable_programs_btns();
        update_prefix_info_label();
        refresh_programs_list();
}

/* If program is NULL, then environment variables related to programs will not
 * be set.
 * This is mainly for use with wine utilities such as winecfg. */
static XteeEnvDataHandler
xtee_gui_set_env_data_handler(const XteePrefix prefix[static 1],
                XteeProgram *program, bool is_winetricks)
{
        char *winedlloverrides_str;
        XteeEnvDataHandler env_data_handler = { 0 };

        xtee_env_data_add_var_to_handler(&env_data_handler, "WINEPREFIX",
                        prefix->wineprefix_dir.s);
        if (is_winetricks) {
                const XteeWineVersionData *wine_version;

                wine_version =
                        xtee_state_get_loaded_prefix_wine_version_data();
                xtee_env_data_add_var_to_handler(&env_data_handler,
                                "WINE",
                                wine_version->wine_path.s);
                xtee_env_data_add_var_to_handler(&env_data_handler,
                                "WINESERVER",
                                wine_version->wineserver_path.s);
        }

        winedlloverrides_str = xtee_prefix_get_WINEDLLOVERRIDES_env_value(
                        prefix);
        if (winedlloverrides_str && *winedlloverrides_str != '\0') {
                xtee_env_data_add_var_to_handler(&env_data_handler,
                                "WINEDLLOVERRIDES",
                                winedlloverrides_str);
        }
        free(winedlloverrides_str);
        /* Set X11 DISPLAY if requested by user in program options */
        if (program && program->is_x11_display_set) {
                xtee_env_data_add_var_to_handler(&env_data_handler, "DISPLAY",
                                program->x11_display_str.s);
        }
        /* Set WINE_D3D_CONFIG if needed */
        if (program && program->is_damavand_on) {
                xtee_env_data_add_var_to_handler(&env_data_handler,
                                "WINE_D3D_CONFIG",
                                "renderer=vulkan");
        }

        if (program && program->is_force_vsync_on) {
                /* For OpenGL vsync with Mesa */
                xtee_env_data_add_var_to_handler(&env_data_handler,
                                "vblank_mode", "3");
                /* For Vulkan vsync with Mesa */
                xtee_env_data_add_var_to_handler(&env_data_handler,
                                "MESA_VK_WSI_PRESENT_MODE", "fifo");
        }
        if (program) {
                for (size_t i = 0; i < program->env_data.n; ++i) {
                        xtee_env_data_add_var_to_handler(&env_data_handler,
                                        program->env_data.block[i].name,
                                        program->env_data.block[i].value);
                }
        }
        return env_data_handler;
}

static void
run_program_common_func(void)
{
        XteeEnvDataHandler env_data_handler = { 0 };
        XteeString program_str;
        char *args_regular[3];
        char **args_multiple = NULL;
        char **args_ptr;
        const XteePrefix *loaded_prefix;
        XteeProgram *program_data;
        XteeWineVersionData *version_data;
        const char *info_strs[3];
        size_t args_n;
        enum XteeGetProgramDataStatus status;
        int r;

        loaded_prefix = xtee_state_get_loaded_prefix();
        version_data = xtee_wine_get_version_data(
                        loaded_prefix->wine_version.s);

        if (xtee_gui_get_selected_program_string(&program_str) != 0) {
                print_warning("No program selected");
                return;
        }
        program_data = xtee_prefix_get_program_data(loaded_prefix,
                        program_str.s, &status);
        if (!program_data) {
                xtee_gui_print_get_program_data_error(status);
                return;
        }
        set_and_show_main_working_dialog("Running program", "Running program");
        if (program_data->args_list.n != 0) {
                args_n = program_data->args_list.n + 3;
                args_multiple = malloc_or_exit(args_n * sizeof(char *));
                args_ptr = args_multiple;
                for (size_t i = 0; i < args_n - 3; ++i) {
                        args_multiple[i + 3] = xtee_strdup_or_exit(
                                        program_data->args_list.data[i].s);
                }
        } else {
                args_ptr = args_regular;
                args_n = XTEE_ARRAY_LEN(args_regular);
        }
        args_ptr[0] = "start";
        args_ptr[1] = "/unix";
        args_ptr[2] = xtee_strdup_or_exit(program_data->exe_path.s);
        info_strs[0] = "Running ";
        info_strs[1] = args_ptr[2];
        info_strs[2] = NULL;
        print_info_strs(info_strs);
        env_data_handler = xtee_gui_set_env_data_handler(loaded_prefix,
                        program_data, false);
        xtee_free_program(program_data);
        free(program_data);
        r = xtee_gui_fork_exec(version_data->wine_path.s, args_ptr, args_n,
                        env_data_handler.block, env_data_handler.n);
        free(args_ptr[2]);
        xtee_env_data_free_handler(&env_data_handler);

        if (args_multiple) {
                for (size_t i = 0; i < args_n - 3; ++i) {
                        free(args_multiple[i + 3]);
                }
                free(args_multiple);
        }
        if (r != 0) {
                gui_print_error_log_and_dialog( "Error while running "
                                "program in Wine prefix.\n"
                                "This can also happen if you use the Cancel "
                                "button on an installer.",
                                main_gui_data.main_win);
        }
        hide_main_working_dialog();
}

static
XTEE_XT_CALLBACK_FUNC(programs_list_cb)
{
        const XmListCallbackStruct *cbs;

        (void)w;
        (void)client_data;
        cbs = (XmListCallbackStruct *)call_data;
        switch (cbs->reason) {
                case XmCR_SINGLE_SELECT:
                        enable_programs_btns();
                        break;
                case XmCR_DEFAULT_ACTION:
                        if (cbs->selected_item_count != 0) {
                                run_program_common_func();
                        }
                        break;
                default:
                        break;
        }
}

static
XTEE_XT_CALLBACK_FUNC(start_program_btn_cb)
{
        (void)w;
        (void)call_data;
        (void)client_data;
        run_program_common_func();
}

static
XTEE_XT_CALLBACK_FUNC(program_info_dialog_unmap_cb)
{
        (void)call_data;
        (void)client_data;
        XtDestroyWidget(w);
}

static Widget
create_program_info_dialog(const XteeProgram program[static 1])
{
        const char *strs_block[] = {
                "Id: ", program->id.s, "\n",
                "Date created: ", program->creation_date.year,
                "-", program->creation_date.month,
                "-", program->creation_date.day, "\n",
                "Path: ", program->exe_path.s,
                NULL
        };
        Arg args[] = {
                { XmNnoResize, True },
                { XmNresizePolicy, XmRESIZE_NONE },
                { XmNdefaultButton, XmDIALOG_OK_BUTTON },
                { XmNdialogStyle, XmDIALOG_PRIMARY_APPLICATION_MODAL },
        };
        char *source_str;
        Widget dialog;

        source_str = xtee_string_merge_char_strings_block(strs_block);
        dialog = XmCreateInformationDialog(main_gui_data.main_win,
                        "program_info_dialog", args, XtNumber(args));
        xtee_gui_hide_dialog_cancel_button(dialog);
        xtee_gui_disable_dialog_help_button(dialog);
        XtAddCallback(dialog, XmNunmapCallback, program_info_dialog_unmap_cb,
                        NULL);
        xtee_gui_set_dialog_title_message(dialog, "Program information",
                        source_str);
        free(source_str);

        return dialog;
}

static
XTEE_XT_CALLBACK_FUNC(program_info_btn_cb)
{
        static Widget dialog;
        XteeString program_str;
        XteeProgram *program_data;
        const XteePrefix *loaded_prefix;
        enum XteeGetProgramDataStatus status;

        (void)w;
        (void)call_data;
        (void)client_data;
        if (xtee_gui_get_selected_program_string(&program_str) != 0) {
                return;
        }
        loaded_prefix = xtee_state_get_loaded_prefix();
        program_data = xtee_prefix_get_program_data(loaded_prefix,
                        program_str.s, &status);
        if (!program_data) {
                return;
        }
        dialog = create_program_info_dialog(program_data);
        XtManageChild(dialog);
        xtee_free_program(program_data);
        free(program_data);
}

static
XTEE_XT_CALLBACK_FUNC(program_options_btn_cb)
{
        (void)w;
        (void)call_data;
        (void)client_data;
        xtee_gui_show_program_options_dialog(main_gui_data.main_win,
                        &xtee_gui_data_struct.program_options_dialog);
}

static
XTEE_XT_CALLBACK_FUNC(remove_program_yes_cb)
{
        const char *charstrs_block[6];
        const char *info_strs[3];
        XteeConstString data_path;
        XteeString program_name;
        char *full_program_path;
        XteePrefix *loaded_prefix;

        (void)w;
        (void)call_data;
        (void)client_data;
        if (xtee_gui_get_selected_program_string(&program_name) != 0) {
                gui_print_error_log_and_dialog(
                                "No program selected, cannot remove entry",
                                xtee_gui_get_main_win());
                return;
        }
        loaded_prefix = xtee_state_get_loaded_prefix();
        data_path = get_xteetotaller_dir_path();
        charstrs_block[0] = data_path.s;
        charstrs_block[1] = "prefixes/";
        charstrs_block[2] = loaded_prefix->id.s;
        charstrs_block[3] = "/programs/";
        charstrs_block[4] = program_name.s;
        charstrs_block[5] = NULL;
        full_program_path = xtee_string_merge_char_strings_block(
                        charstrs_block);
        info_strs[0] = "Deleting program: ";
        info_strs[1] = full_program_path;
        info_strs[2] = NULL;
        print_info_strs(info_strs);
        /* We use unlink since we are deleting only files.
         * This means that even if there is a bug, no directory will be
         * removed. */
        if (unlink(full_program_path) != 0) {
                gui_print_error_log_and_dialog("unlink failed, cannot remove "
                                "program entry",
                                xtee_gui_get_main_win());
                xtee_gui_set_message_area_string("Program entry removal "
                                "failed.");
        } else {
                xtee_prefix_reload_programs_list(
                                xtee_state_get_loaded_prefix());
                refresh_programs_list();
                disable_programs_btns();
                gui_print_info_dialog("Program entry sucessfully removed.",
                                xtee_gui_get_main_win());
                xtee_gui_set_message_area_string("Program entry removed.");
        }
        free(full_program_path);
}

static bool
gui_is_program_selected(void)
{
        Widget programs_list;
        int list_positions_n;

        programs_list = main_gui_data.work_area_struct.programs_list;
        XtVaGetValues(programs_list,
                        XmNselectedPositionCount, &list_positions_n,
                        NULL);
        return list_positions_n != 0;
}

static
XTEE_XT_CALLBACK_FUNC(remove_program_btn_cb)
{
        static Widget remove_program_confirm_dialog = NULL;

        (void)w;
        (void)call_data;
        (void)client_data;
        if (!remove_program_confirm_dialog) {
                Arg args[10];
                Cardinal i = 0;
                XmString dialog_title, dialog_text;
                XmString yes_string, no_string;

                dialog_title = xtee_new_XmString("Remove program");
                dialog_text = xtee_new_XmString("Do you want to remove this "
                                "program entry?\n"
                                "Please note that the actual executable "
                                "file will be untouched.");
                set_message_dialog_args(args, &i, dialog_title,
                                dialog_text);
                remove_program_confirm_dialog = XmCreateQuestionDialog(
                                xtee_gui_get_main_win(),
                                "remove_program_confirm_dialog", args, i);
                XmStringFree(dialog_title);
                XmStringFree(dialog_text);
                xtee_gui_hide_dialog_help_button(
                                remove_program_confirm_dialog);
                yes_string = xtee_new_XmString("Yes");
                no_string = xtee_new_XmString("No");
                /* No need for Cancel callback as the dialog is already
                 * unmanaged by default. */
                XtVaSetValues(remove_program_confirm_dialog,
                                XmNokLabelString, yes_string,
                                XmNcancelLabelString, no_string,
                                NULL);
                XmStringFree(yes_string);
                XmStringFree(no_string);
                XtAddCallback(remove_program_confirm_dialog, XmNokCallback,
                                remove_program_yes_cb, NULL);
        }
        if (!gui_is_program_selected()) {
                print_warning("No program selected");
                return;
        }
        XtManageChild(remove_program_confirm_dialog);
}

static void
create_gui_programs_frame(XteeWorkAreaStruct wa_struct[static 1],
                Widget parent)
{
        Arg args[5];
        Cardinal n = 0;
        Widget programs_list_parent;
        XmString tmp_str;

        wa_struct->programs_frame = XmVaCreateFrame(
                        parent, "programs_frame",
                        XmNtopAttachment, XmATTACH_FORM,
                        XmNtopOffset, 15,
                        XmNleftAttachment, XmATTACH_FORM,
                        XmNleftOffset, 20,
                        XmNrightAttachment, XmATTACH_FORM,
                        XmNrightOffset, 20,
                        NULL);
        tmp_str = xtee_new_XmString("Programs");
        wa_struct->programs_frame_title = XtVaCreateManagedWidget(
                        "programs_frame_title",
                        xmLabelGadgetClass,
                        wa_struct->programs_frame,
                        XmNframeChildType, XmFRAME_TITLE_CHILD,
                        XmNlabelString, tmp_str,
                        NULL);
        XmStringFree(tmp_str);
        wa_struct->programs_form = XmVaCreateForm(
                        wa_struct->programs_frame, "programs_form",
                        XmNfractionBase, 6,
                        NULL);

        XtSetArg(args[n], XmNselectionPolicy, XmSINGLE_SELECT); ++n;
        XtSetArg(args[n], XmNlistSizePolicy, XmRESIZE_IF_POSSIBLE); ++n;
        /* XmCreateScrolledList returns the List widget.
         * Use XtParent to access the ScrolledWindow. */
        wa_struct->programs_list = XmCreateScrolledList(
                        wa_struct->programs_form,
                        "programs_list", args, n);
        XtAddCallback(wa_struct->programs_list,
                        XmNsingleSelectionCallback, programs_list_cb,
                        NULL);
        XtAddCallback(wa_struct->programs_list,
                        XmNdefaultActionCallback, programs_list_cb,
                        NULL);
        programs_list_parent = XtParent(wa_struct->programs_list);
        XtVaSetValues(programs_list_parent,
                        XmNheight, 200,
                        XmNleftAttachment, XmATTACH_POSITION,
                        XmNleftPosition, 0,
                        XmNleftOffset, 15,
                        XmNrightAttachment, XmATTACH_POSITION,
                        XmNrightPosition, 4,
                        XmNbottomAttachment, XmATTACH_FORM,
                        XmNbottomWidget, wa_struct->programs_form,
                        XmNbottomOffset, 10,
                        NULL);
        XtManageChild(wa_struct->programs_list);

        wa_struct->programs_buttons = XmVaCreateRowColumn(
                        wa_struct->programs_form, "programs_buttons",
                        XmNorientation, XmVERTICAL,
                        XmNisAligned, False,
                        XmNentryAlignment, XmALIGNMENT_CENTER,
                        XmNleftAttachment, XmATTACH_WIDGET,
                        XmNleftWidget, programs_list_parent,
                        XmNleftOffset, 10,
                        XmNrightAttachment, XmATTACH_FORM,
                        XmNrightOffset, 20,
                        XmNtopAttachment, XmATTACH_OPPOSITE_WIDGET,
                        XmNtopWidget, programs_list_parent,
                        XmNbottomAttachment, XmATTACH_OPPOSITE_WIDGET,
                        XmNbottomWidget, programs_list_parent,
                        NULL);
        for (size_t i = 0; i < XTEE_ARRAY_LEN(programs_btns_data); ++i) {
                /* Reuse tmp_str as its contents has already been freed */
                tmp_str = xtee_new_XmString(programs_btns_data[i].label);
                *(programs_btns_data[i].w) = XtVaCreateManagedWidget(
                                programs_btns_data[i].id,
                                xmPushButtonWidgetClass,
                                wa_struct->programs_buttons,
                                XmNlabelString, tmp_str,
                                NULL);
                XmStringFree(tmp_str);
        }
        XtAddCallback(*programs_btns_data[start_program_btn_i].w,
                        XmNactivateCallback, start_program_btn_cb,
                        NULL);
        XtAddCallback(*programs_btns_data[program_info_btn_i].w,
                        XmNactivateCallback, program_info_btn_cb,
                        NULL);
        XtAddCallback(*programs_btns_data[program_options_btn_i].w,
                        XmNactivateCallback, program_options_btn_cb,
                        NULL);
        XtAddCallback(*programs_btns_data[remove_program_btn_i].w,
                        XmNactivateCallback, remove_program_btn_cb,
                        NULL);
        XtManageChild(wa_struct->programs_buttons);
        XtManageChild(wa_struct->programs_form);
        XtManageChild(wa_struct->programs_frame);
}

static int
fork_exec_run_executable(const XteePrefix prefix[static 1],
                XteeString path_str)
{
        XteeEnvDataHandler env_data_handler;
        char *args[3];
        XteeWineVersionData *version_data;
        const size_t args_n = XTEE_ARRAY_LEN(args);
        int r;

        version_data = xtee_wine_get_version_data(prefix->wine_version.s);
        args[0] = "start";
        args[1] = "/unix";
        args[2] = path_str.s;
        env_data_handler = xtee_gui_set_env_data_handler(prefix,
                        NULL, false);
        print_info("Running executable in Wine prefix.");
        r = xtee_gui_fork_exec(version_data->wine_path.s, args, args_n,
                        env_data_handler.block, env_data_handler.n);
        xtee_env_data_free_handler(&env_data_handler);
        return r;
}

static void
create_gui_prefix_frame(XteeWorkAreaStruct wa_struct[static 1], Widget parent)
{
        unsigned int button_lr_margin = 5;
        XmString tmp_str;

        wa_struct->prefix_frame = XmVaCreateFrame(parent,
                        "prefix_frame",
                        XmNtopAttachment, XmATTACH_WIDGET,
                        XmNtopWidget, wa_struct->programs_frame,
                        XmNtopOffset, 15,
                        XmNleftAttachment, XmATTACH_OPPOSITE_WIDGET,
                        XmNleftWidget, wa_struct->programs_frame,
                        XmNrightAttachment, XmATTACH_OPPOSITE_WIDGET,
                        XmNrightWidget, wa_struct->programs_frame,
                        NULL);
        tmp_str = xtee_new_XmString("Prefix");
        wa_struct->prefix_frame_title = XmVaCreateManagedLabelGadget(
                        wa_struct->prefix_frame,
                        "prefix_frame_title",
                        XmNframeChildType, XmFRAME_TITLE_CHILD,
                        XmNlabelString, tmp_str,
                        NULL);
        XmStringFree(tmp_str);
        wa_struct->prefix_form = XtCreateWidget("prefix_frame_form",
                        xmFormWidgetClass,
                        wa_struct->prefix_frame,
                        NULL, 0);
        wa_struct->prefix_info_label = XtVaCreateManagedWidget(
                        "prefix_info_label", xmLabelGadgetClass,
                        wa_struct->prefix_form,
                        XmNalignment, XmALIGNMENT_BEGINNING,
                        XmNtopAttachment, XmATTACH_FORM,
                        XmNbottomAttachment, XmATTACH_FORM,
                        XmNbottomOffset, 5,
                        XmNleftAttachment, XmATTACH_FORM,
                        XmNleftOffset, button_lr_margin,
                        NULL);
        reset_prefix_info_label();
        XtManageChild(wa_struct->prefix_form);
        XtManageChild(wa_struct->prefix_frame);
}

static void
create_gui_work_area(Widget main_win)
{
        XteeWorkAreaStruct *work_area_struct;

        work_area_struct = &main_gui_data.work_area_struct;
        work_area_struct->parent_form = XmVaCreateForm(main_win,
                        "work_area_form", NULL);
        create_gui_programs_frame(work_area_struct,
                        work_area_struct->parent_form);
        create_gui_prefix_frame(work_area_struct,
                        work_area_struct->parent_form);
        XtManageChild(work_area_struct->parent_form);
}

int
xtee_gui_load_prefix(const char prefix_id[static 1], Widget parent)
{
        XteePrefix tmp_prefix;
        XteePrefix *current_prefix;
        enum XteeLoadPrefixStatus load_prefix_status;

        current_prefix = xtee_state_get_loaded_prefix();
        init_XteePrefix(&tmp_prefix);
        load_prefix_status = xtee_prefix_load(&tmp_prefix, prefix_id);
        switch (load_prefix_status) {
                case XTEE_LOAD_PREFIX_OK:
                        /* Do nothing */
                        break;
                case XTEE_LOAD_PREFIX_NO_CONFIG:
                        gui_print_error_log_and_dialog("No config file "
                                        "found.", parent);
                        return -1;
                case XTEE_LOAD_PREFIX_CONFIG_ACCESS_ERR:
                case XTEE_LOAD_PREFIX_CONFIG_READ_ERR:
                        gui_print_error_log_and_dialog("Cannot read config "
                                        "file.", parent);
                        return -1;
                case XTEE_LOAD_PREFIX_CONFIG_MISSING_PREFIXDIR:
                        gui_print_error_log_and_dialog("Prefix directory "
                                        "variable not set in config file.",
                                        parent);
                        return -1;
                case XTEE_LOAD_PREFIX_DIR_NOT_EXIST:
                        gui_print_error_log_and_dialog("Wineprefix directory "
                                        "does not exist.",
                                        parent);
                        return -1;
                case XTEE_LOAD_PREFIX_PROGRAMS_READ_ERR:
                        gui_print_error_log_and_dialog("Prefix programs "
                                        "cannot be read.",
                                        parent);
                        return -1;
                case XTEE_LOAD_PREFIX_WRONG_ARCH:
                        gui_print_error_log_and_dialog("Incorrect prefix "
                                        "architecture.",
                                        parent);
                        return -1;
                case XTEE_LOAD_PREFIX_WINE_VERSION_NOTEXIST:
                        gui_print_error_log_and_dialog("Prefix Wine version "
                                        "is not installed.",
                                        parent);
                        return -1;
                case XTEE_LOAD_PREFIX_WINE_VERSION_INCOMP_ARCH:
                        gui_print_error_log_and_dialog("Prefix arch is "
                                        "incompatible with selected Wine "
                                        "version.",
                                        parent);
                        return -1;
                case XTEE_LOAD_PREFIX_WINE_ARCH_SYSTEM_NOMATCH:
                        gui_print_error_log_and_dialog("Prefix architecture "
                                        "is not compatible with 32 bit "
                                        "systems.",
                                        parent);
                        return -1;
                default:
                        gui_print_error_log_and_dialog("An error occured "
                                        "while trying to open a prefix.",
                                        parent);
                        return -1;
        }

        xtee_state_set_loaded_prefix(&tmp_prefix);
        refresh_prefix_gui();
        /* Save prefix config file to set the default config values if missing
         * from the original configuration file. */
        if (xtee_prefix_save_config(current_prefix) != 0) {
                gui_print_warning_dialog("Cannot save prefix config "
                                "file.", main_gui_data.main_win);
        } else {
                xtee_gui_set_message_area_string("Prefix loaded and saved.");
                print_info("Prefix config file saved.");
        }

        return 0;

}

static
XTEE_XT_CALLBACK_FUNC(open_prefix_dialog_cb)
{
        const XteePrefix *current_prefix;
        XmSelectionBoxCallbackStruct *cbs;
        char *prefix_id;
        int r;

        (void)w;
        (void)client_data;

        current_prefix = xtee_state_get_loaded_prefix();
        cbs = (XmSelectionBoxCallbackStruct *)call_data;
        switch (cbs->reason) {
                case XmCR_OK:
                        print_info("Prefix selected");
                        break;
                case XmCR_NO_MATCH:
                        gui_print_error_log_and_dialog("Prefix name not valid",
                                        w);
                        return;
                case XmCR_CANCEL:
                        XtUnmanageChild(w);
                        return;
                default:
                        gui_print_error_dialog("Something wrong happened",
                                        w);
                        return;
        }

        prefix_id = XmString_to_char_str(&cbs->value);
        r = xtee_gui_load_prefix(prefix_id, w);
        XtFree(prefix_id);
        if (r != 0) {
                return;
        }

        if (current_prefix->arch == XTEE_PREFIX_ARCH_WRONG) {
                gui_print_warning_dialog("Prefix Wine architecture is "
                                "incorrect.\n"
                                "Programs will not start until the prefix "
                                "configuration has a suitable Wine "
                                "architecture.", main_gui_data.main_win);
        }
        refresh_prefix_gui();
        XtUnmanageChild(w);
}

static void
show_open_prefix_dialog(void)
{
        static Widget dialog = NULL;
        XteePrefixIdBlock id_block;
        XmString *prefixes_strs;

        if (!dialog) {
                Arg args[10];
                unsigned int n = 0;
                XmString dialog_title;
                XmString selection_label;

                dialog_title = xtee_new_XmString("Open Prefix");
                selection_label = xtee_new_XmString("Prefixes");
                XtSetArg(args[n], XmNdialogTitle, dialog_title); n++;
                XtSetArg(args[n], XmNlistLabelString, selection_label); n++;
                XtSetArg(args[n], XmNdialogStyle,
                                XmDIALOG_PRIMARY_APPLICATION_MODAL); n++;
                XtSetArg(args[n], XmNautoUnmanage, False); n++;
                XtSetArg(args[n], XmNmustMatch, True); n++;
                dialog = XmCreateSelectionDialog(
                                main_gui_data.main_win, "open_prefix_dialog",
                                args, n);
                XmStringFree(dialog_title);
                XmStringFree(selection_label);
                XtAddCallback(dialog, XmNokCallback, open_prefix_dialog_cb,
                                NULL);
                XtAddCallback(dialog, XmNcancelCallback, open_prefix_dialog_cb,
                                NULL);
                XtAddCallback(dialog, XmNnoMatchCallback,
                                open_prefix_dialog_cb, NULL);
                xtee_gui_disable_dialog_help_button(dialog);
                /* Hide Apply button */
                XtUnmanageChild(XtNameToWidget(dialog, "Apply"));
        }

        if (get_prefixes_ids(&id_block) != 0) {
                gui_print_error_dialog("Cannot read prefixes ids and names.",
                                dialog);
                return;
        }

        prefixes_strs = malloc_or_exit(id_block.n * sizeof(XmString));
        for (size_t i = 0; i < id_block.n; ++i) {
                prefixes_strs[i] = xtee_new_XmString(id_block.data[i].s);
        }
        XtVaSetValues(dialog,
                        XmNlistItems, prefixes_strs,
                        XmNlistItemCount, id_block.n,
                        NULL);

        for (size_t i = 0; i < id_block.n; ++i) {
                XmStringFree(prefixes_strs[i]);
        }
        free(prefixes_strs);
        free_XteePrefixIdBlock(&id_block);
        XtManageChild(dialog);
}


/* Callbacks may contain pointers to int conversion.
 * This is documented in the Motif manual.
 * Warnings can thus be safely ignored. */
static
XTEE_XT_CALLBACK_FUNC(file_menu_cb)
{
        const int new_prefix_i = 0;
        const int open_prefix_i = 1;
        const int exit_i = 2;
        int item_i;

        (void)w;
        (void)call_data;

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wpointer-to-int-cast"
        item_i = (int)client_data;
#pragma GCC diagnostic pop
        if (item_i == new_prefix_i) {
                xtee_gui_show_new_prefix_dialog(
                                &xtee_gui_data_struct.new_prefix_dialog);
        } else if (item_i == open_prefix_i) {
                show_open_prefix_dialog();
        } else if (item_i == exit_i) {
                exit(0);
        }
}

static
XTEE_XT_CALLBACK_FUNC(edit_menu_cb)
{
        const int preferences_item_i = 0;
        int item_i;

        (void)w;
        (void)call_data;

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wpointer-to-int-cast"
        item_i = (int)client_data;
#pragma GCC diagnostic pop
        if (item_i == preferences_item_i) {
                xtee_gui_preferences_show_dialog(
                                &xtee_gui_data_struct.prefs_dialog);
        }
}

#define ABOUT_DIALOG_TEXT_CONTENT \
"XTeetotaller 0.3.\n\
A Wine prefix and program manager for UNIX-like systems.\n\
\n\
Copyright 2026 Adrien Saad. All Rights Reserved.\n\n"

static Widget
create_about_dialog(void)
{
        Widget about_dialog;
        /* Don't make this dialog modal as it doesn't interact with the rest of
         * the program. */
        Arg args[] = {
                { XmNnoResize, True },
                { XmNresizePolicy, XmRESIZE_NONE },
                { XmNdefaultButton, XmDIALOG_OK_BUTTON },
        };

        about_dialog = XmCreateInformationDialog(main_gui_data.main_win,
                        "about_dialog", args, XtNumber(args));
        xtee_gui_set_dialog_title_message(about_dialog, "About XTeetotaller",
                        ABOUT_DIALOG_TEXT_CONTENT);

        xtee_gui_hide_dialog_cancel_button(about_dialog);
        xtee_gui_disable_dialog_help_button(about_dialog);

        return about_dialog;
}

static
XTEE_XT_CALLBACK_FUNC(run_exec_browse_dialog_btns_cb)
{
        XmFileSelectionBoxCallbackStruct *cbs;
        XteeString val_xteestr;
        char *val_str;
        const XteePrefix *loaded_prefix;
        const XteeWineVersionData *version_data;
        enum XteeExecutableType exe_type;
        int r;
        bool is_file_msi = false;

        (void)client_data;
        cbs = (XmFileSelectionBoxCallbackStruct *)call_data;
        if (cbs->reason == XmCR_CANCEL) {
                XtUnmanageChild(w);
                return;
        } else if (cbs->reason != XmCR_OK) {
                return;
        }
        loaded_prefix = xtee_state_get_loaded_prefix();
        version_data = xtee_wine_get_version_data(
                        loaded_prefix->wine_version.s);
        if (!version_data) {
                gui_print_error_log_and_dialog(
                                "Prefix wine version does not exist.",
                                main_gui_data.main_win);
                return;
        }
        val_str = XmString_to_char_str(&cbs->value);
        if (!val_str) {
                XtUnmanageChild(w);
                return;
        }
        XtUnmanageChild(w);
        val_xteestr.s = val_str;
        val_xteestr.n = strlen(val_str);
        is_file_msi = xtee_is_file_msi(
                        XteeString_to_XteeConstString(val_xteestr));
        if (xtee_get_executable_type(&exe_type,
                                XteeString_to_XteeConstString(val_xteestr))
                        != 0
                        && !is_file_msi) {
                gui_print_error_log_and_dialog("Executable type is incorrect.",
                                main_gui_data.main_win);
                free(val_str);
                return;
        }
        if (exe_type == XTEE_EXECUTABLE_PE32PLUS
                        && loaded_prefix->arch == XTEE_PREFIX_ARCH_WIN32) {
                gui_print_error_log_and_dialog(
                                "PE32+ programs cannot be run in Win32 prefix",
                                main_gui_data.main_win);
                free(val_str);
                return;
        } else if(exe_type != XTEE_EXECUTABLE_PE32
                        && exe_type != XTEE_EXECUTABLE_PE32PLUS
                        && !is_file_msi) {
                gui_print_error_log_and_dialog(
                                "Executable is not compatible with Wine "
                                "prefix.",
                                main_gui_data.main_win);
                free(val_str);
                return;
        }

        set_and_show_main_working_dialog("Running program",
                        "Program is running...");
        r = fork_exec_run_executable(loaded_prefix, val_xteestr);
        free(val_str);
        hide_main_working_dialog();
        if (r != 0) {
                gui_print_error_log_and_dialog(
                                "Error while running executable in Wine "
                                "prefix.\n"
                                "This can also happen if you use the Cancel "
                                "button on an installer.",
                                main_gui_data.main_win);
        } else {
                xtee_gui_set_message_area_string("Program run successfully.");
        }
}

static void
xtee_gui_run_executable_in_prefix(void)
{
        static Widget run_exec_browse_dialog = NULL;

        if (!run_exec_browse_dialog) {
                run_exec_browse_dialog = xtee_create_FileSelectionDialog(
                                main_gui_data.main_win,
                                "run_exec_browse_dialog", "Run executable...",
                                XmFILE_REGULAR);
                XtAddCallback(run_exec_browse_dialog, XmNokCallback,
                                run_exec_browse_dialog_btns_cb,
                                NULL);
                XtAddCallback(run_exec_browse_dialog, XmNcancelCallback,
                                run_exec_browse_dialog_btns_cb,
                                NULL);
        }
        XtManageChild(run_exec_browse_dialog);
}

static
XTEE_XT_CALLBACK_FUNC(prefix_menu_cb)
{
        const int reload_prefix_i = 0;
        const int prefix_options_i = 1;
        const int new_program_i = 2;
        const int run_executable_i = 3;
        int item_i;

        (void)w;
        (void)call_data;
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wpointer-to-int-cast"
        item_i = (int)client_data;
#pragma GCC diagnostic pop
        if (item_i == reload_prefix_i) {
                const XteePrefix *current_prefix;
                (void)w;
                (void)client_data;
                (void)call_data;

                current_prefix = xtee_state_get_loaded_prefix();
                reset_main_win_state();

                if (xtee_gui_load_prefix(current_prefix->id.s,
                                        main_gui_data.main_win) != 0) {
                        return;
                }
                xtee_gui_set_message_area_string("Prefix reloaded.");
        } else if (item_i == prefix_options_i) {
                xtee_gui_show_prefix_options_dialog(main_gui_data.main_win,
                                &xtee_gui_data_struct.prefix_options_dialog);
        } else if (item_i == new_program_i) {
                xtee_gui_new_program_show_dialog(
                                &xtee_gui_data_struct.new_program_dialog);
        } else if (item_i == run_executable_i) {
                xtee_gui_run_executable_in_prefix();
        }
}

static void
xtee_gui_run_wine_utility(char tool_exe_name[static 1],
                char working_dialog_title[static 1],
                char working_dialog_text[static 1])
{
        char *exec_args[2];
        XteeEnvDataHandler env_data_handler;
        XteeWineVersionData *wine_version;
        const XteePrefix *loaded_prefix;
        int r;
        size_t args_n = XTEE_ARRAY_LEN(exec_args);

        loaded_prefix = xtee_state_get_loaded_prefix();
        wine_version = xtee_wine_get_version_data(
                        loaded_prefix->wine_version.s);
        set_and_show_main_working_dialog(working_dialog_title,
                        working_dialog_text);
        exec_args[0] = "start";
        exec_args[1] = tool_exe_name;
        env_data_handler = xtee_gui_set_env_data_handler(loaded_prefix,
                        NULL, false);
        r = xtee_gui_fork_exec(wine_version->wine_path.s, exec_args, args_n,
                        env_data_handler.block, env_data_handler.n);
        xtee_env_data_free_handler(&env_data_handler);
        hide_main_working_dialog();
        if (r != 0) {
                gui_print_error_log_and_dialog("Cannot run wine utility.",
                                main_gui_data.main_win);
        }
}

static void
xtee_gui_run_winetricks(void)
{
        XteeEnvDataHandler env_data_handler;
        const XteePrefix *loaded_prefix;
        int r;

        loaded_prefix = xtee_state_get_loaded_prefix();
        set_and_show_main_working_dialog("Running winetricks",
                        "Running winetricks");
        env_data_handler = xtee_gui_set_env_data_handler(loaded_prefix,
                        NULL, true);

        r = xtee_gui_fork_exec(xtee_system_winetricks_path.s, NULL, 0,
                                env_data_handler.block,
                                env_data_handler.n);
        xtee_env_data_free_handler(&env_data_handler);
        hide_main_working_dialog();
        if (r != 0) {
                gui_print_error_log_and_dialog("Cannot run winetricks.",
                                main_gui_data.main_win);
        }
}

static
XTEE_XT_CALLBACK_FUNC(kill_wine_confirm_dialog_ok_cb)
{
        XteeEnvDataHandler env_data_handler;
        const XteePrefix *loaded_prefix;
        XteeWineVersionData *wine_version;
        char *args[] = { "-k" };
        int r;

        (void)w;
        (void)call_data;
        (void)client_data;
        loaded_prefix = xtee_state_get_loaded_prefix();
        wine_version = xtee_state_get_loaded_prefix_wine_version_data();
        env_data_handler = xtee_gui_set_env_data_handler(loaded_prefix,
                        NULL, false);

        print_info("Running wineserver -k");
        set_and_show_main_working_dialog("Killing wine processes",
                        "Killing wine processes.");
        r = xtee_gui_fork_exec((char *)wine_version->wineserver_path.s,
                        args, XTEE_ARRAY_LEN(args),
                        env_data_handler.block, env_data_handler.n);
        xtee_env_data_free_handler(&env_data_handler);
        hide_main_working_dialog();
        if (r != 0) {
                gui_print_error_log_and_dialog("Cannot kill wine processes.\n"
                                "Check if any wine process is running.",
                                main_gui_data.main_win);
                xtee_gui_set_message_area_string("wineserver -k failed");
        } else {
                xtee_gui_set_message_area_string("Wine processes killed");
        }
}

static void
show_kill_wine_confirm_dialog(void)
{
        static Widget confirm_dialog = NULL;

        if (!confirm_dialog) {
                Arg args[10];
                Cardinal i = 0;
                XmString dialog_title, dialog_text;
                XmString yes_string, no_string;

                dialog_title = xtee_new_XmString("Kill wine processes");
                dialog_text = xtee_new_XmString("Do you want to kill prefix "
                                "wine processes?");
                set_message_dialog_args(args, &i, dialog_title,
                                dialog_text);
                confirm_dialog = XmCreateQuestionDialog(
                                xtee_gui_get_main_win(),
                                "kill_wine_confirm_dialog", args, i);
                XmStringFree(dialog_title);
                XmStringFree(dialog_text);
                xtee_gui_hide_dialog_help_button(confirm_dialog);
                yes_string = xtee_new_XmString("Yes");
                no_string = xtee_new_XmString("No");
                XtVaSetValues(confirm_dialog,
                                XmNokLabelString, yes_string,
                                XmNcancelLabelString, no_string,
                                NULL);
                XmStringFree(yes_string);
                XmStringFree(no_string);
                XtAddCallback(confirm_dialog, XmNokCallback,
                                kill_wine_confirm_dialog_ok_cb, NULL);
        }
        XtManageChild(confirm_dialog);
}

static
XTEE_XT_CALLBACK_FUNC(wine_menu_cb)
{
        char *wine_menu_entries[][3] = {
                { "winecfg", "Running winecfg", "Running winecfg" },
                { "uninstaller", "Running uninstaller",
                        "Running uninstaller" },
                { "explorer", "Running explorer", "Running explorer" },
                { "control", "Running Control Panel",
                        "Running Control Panel" },
                { "regedit", "Running regedit", "Running regedit" },
                { "winefile", "Running winefile", "Running winefile" },
        };
        const int winetricks_i = (int)XTEE_ARRAY_LEN(wine_menu_entries);
        const int kill_wine_i = (int)XTEE_ARRAY_LEN(wine_menu_entries) + 1;
        int item_i;

        (void)w;
        (void)call_data;
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wpointer-to-int-cast"
        item_i = (int)client_data;
#pragma GCC diagnostic pop

        if (item_i < (int)XTEE_ARRAY_LEN(wine_menu_entries)) {
                xtee_gui_run_wine_utility(wine_menu_entries[item_i][0],
                                wine_menu_entries[item_i][1],
                                wine_menu_entries[item_i][2]);
        } else if (item_i == winetricks_i) {
                xtee_gui_run_winetricks();
        } else if (item_i == kill_wine_i) {
                show_kill_wine_confirm_dialog();
        }
}

static
XTEE_XT_CALLBACK_FUNC(help_menu_cb)
{
        const int getting_started_i = 0;
        const int about_item_i = 1;
        int item_i;

        (void)w;
        (void)call_data;

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wpointer-to-int-cast"
        item_i = (int)client_data;
#pragma GCC diagnostic pop
        if (item_i == about_item_i) {
                static Widget about_dialog = NULL;
                if (!about_dialog) {
                        about_dialog = create_about_dialog();
                }
                XtManageChild(about_dialog);
        } else if (item_i == getting_started_i) {
                xtee_gui_help_show_getting_started(main_gui_data.main_win);
        }
}

static void
gui_create_menubar(void)
{
        Widget tmp_w;
        XmString file_str, edit_str, prefix_str, wine_str, help_str;
        XmString new_prefix_str, open_prefix_str, exit_str;
        XmString new_prefix_acc, open_prefix_acc, exit_acc;
        XmString preferences_str;
        XmString reload_prefix_str, prefix_options_str, new_program_str,
                 run_executable_str;
        XmString reload_prefix_acc, new_program_acc;
        XmString winecfg_str, uninstaller_str, explorer_str, control_panel_str,
                 regedit_str, winefile_str, winetricks_str, kill_wine_str;
        XmString kill_wine_acc;
        XmString getting_started_str, about_str;
        const char *help_button_id = "button_4";
        const int file_button_i = 0;
        const int edit_button_i = 1;
        const int prefix_button_i = 2;
        const int wine_button_i = 3;
        const int help_button_i = 4;

        file_str = xtee_new_XmString("File");
        edit_str = xtee_new_XmString("Edit");
        prefix_str = xtee_new_XmString("Prefix");
        wine_str = xtee_new_XmString("Wine");
        help_str = xtee_new_XmString("Help");
        main_gui_data.menubar = XmVaCreateSimpleMenuBar(main_gui_data.main_win,
                        "menubar",
                        XmVaCASCADEBUTTON, file_str, 'F',
                        XmVaCASCADEBUTTON, edit_str, 'E',
                        XmVaCASCADEBUTTON, prefix_str, 'P',
                        XmVaCASCADEBUTTON, wine_str, 'W',
                        XmVaCASCADEBUTTON, help_str, 'H',
                        NULL);
        XmStringFree(file_str);
        XmStringFree(edit_str);
        XmStringFree(prefix_str);
        XmStringFree(wine_str);
        XmStringFree(help_str);

        /* Set Help menu */
        tmp_w = XtNameToWidget(main_gui_data.menubar, help_button_id);
        XtVaSetValues(main_gui_data.menubar, XmNmenuHelpWidget, tmp_w, NULL);
        /* Disable Prefix menu at launch as no prefix is loaded. */
        tmp_w = XtNameToWidget(main_gui_data.menubar, prefix_button_id);
        XtSetSensitive(tmp_w, False);
        tmp_w = XtNameToWidget(main_gui_data.menubar, wine_button_id);
        XtSetSensitive(tmp_w, False);

        new_prefix_str = xtee_new_XmString("New Prefix");
        open_prefix_str = xtee_new_XmString("Open Prefix");
        exit_str = xtee_new_XmString("Exit");
        new_prefix_acc = xtee_new_XmString("Ctrl+N");
        open_prefix_acc = xtee_new_XmString("Ctrl+O");
        exit_acc = xtee_new_XmString("Ctrl+Q");
        main_gui_data.file_menu = XmVaCreateSimplePulldownMenu(
                        main_gui_data.menubar, "file_menu", file_button_i,
                        file_menu_cb,
                        XmVaPUSHBUTTON, new_prefix_str, 'N', "Ctrl<Key>n",
                        new_prefix_acc,
                        XmVaPUSHBUTTON, open_prefix_str, 'O', "Ctrl<Key>o",
                        open_prefix_acc,
                        XmVaSEPARATOR,
                        XmVaPUSHBUTTON, exit_str, 'x', "Ctrl<Key>q", exit_acc,
                        NULL);
        XmStringFree(new_prefix_str);
        XmStringFree(open_prefix_str);
        XmStringFree(exit_str);
        XmStringFree(new_prefix_acc);
        XmStringFree(open_prefix_acc);
        XmStringFree(exit_acc);
        preferences_str = xtee_new_XmString("Preferences");
        main_gui_data.edit_menu = XmVaCreateSimplePulldownMenu(
                        main_gui_data.menubar, "edit_menu", edit_button_i,
                        edit_menu_cb,
                        XmVaPUSHBUTTON, preferences_str, 'e', NULL, NULL,
                        NULL);
        XmStringFree(preferences_str);
        reload_prefix_str = xtee_new_XmString("Reload prefix");
        prefix_options_str = xtee_new_XmString("Options");
        new_program_str = xtee_new_XmString("New program");
        run_executable_str = xtee_new_XmString("Run executable in prefix");
        reload_prefix_acc = xtee_new_XmString("F5");
        new_program_acc = xtee_new_XmString("Ctrl+Shift+N");
        main_gui_data.prefix_menu = XmVaCreateSimplePulldownMenu(
                        main_gui_data.menubar, "prefix_menu", prefix_button_i,
                        prefix_menu_cb,
                        XmVaPUSHBUTTON, reload_prefix_str, 'R',
                        "<Key>F5", reload_prefix_acc,
                        XmVaPUSHBUTTON, prefix_options_str, 'O', NULL, NULL,
                        XmVaSEPARATOR,
                        XmVaPUSHBUTTON, new_program_str, 'N',
                        "Ctrl Shift <Key>N", new_program_acc,
                        XmVaSEPARATOR,
                        XmVaPUSHBUTTON, run_executable_str, 'e', NULL, NULL,
                        NULL);
        XmStringFree(reload_prefix_str);
        XmStringFree(prefix_options_str);
        XmStringFree(new_program_str);
        XmStringFree(run_executable_str);
        XmStringFree(reload_prefix_acc);
        XmStringFree(new_program_acc);
        winecfg_str = xtee_new_XmString("winecfg");
        uninstaller_str = xtee_new_XmString("uninstaller");
        explorer_str = xtee_new_XmString("explorer");
        control_panel_str = xtee_new_XmString("Control Panel");
        regedit_str = xtee_new_XmString("regedit");
        winefile_str = xtee_new_XmString("winefile");
        winetricks_str = xtee_new_XmString("winetricks");
        kill_wine_str = xtee_new_XmString("Kill wine processes");
        kill_wine_acc = xtee_new_XmString("Ctrl+Shift+K");
        main_gui_data.wine_menu = XmVaCreateSimplePulldownMenu(
                        main_gui_data.menubar, "wine_menu", wine_button_i,
                        wine_menu_cb,
                        XmVaPUSHBUTTON, winecfg_str, 'c', NULL, NULL,
                        XmVaPUSHBUTTON, uninstaller_str, 'u', NULL, NULL,
                        XmVaPUSHBUTTON, explorer_str, 'x', NULL, NULL,
                        XmVaPUSHBUTTON, control_panel_str, 'P', NULL, NULL,
                        XmVaPUSHBUTTON, regedit_str, 'r', NULL, NULL,
                        XmVaPUSHBUTTON, winefile_str, 'f', NULL, NULL,
                        XmVaSEPARATOR,
                        XmVaPUSHBUTTON, winetricks_str, 't', NULL, NULL,
                        XmVaSEPARATOR,
                        XmVaPUSHBUTTON, kill_wine_str, 'K',
                        "Ctrl Shift <Key>K", kill_wine_acc,
                        NULL);
        XmStringFree(winecfg_str);
        XmStringFree(uninstaller_str);
        XmStringFree(explorer_str);
        XmStringFree(control_panel_str);
        XmStringFree(regedit_str);
        XmStringFree(winefile_str);
        XmStringFree(winetricks_str);
        XmStringFree(kill_wine_acc);
        getting_started_str = xtee_new_XmString("Getting started");
        about_str = xtee_new_XmString("About XTeetotaller");
        main_gui_data.help_menu = XmVaCreateSimplePulldownMenu(
                        main_gui_data.menubar, "help_menu", help_button_i,
                        help_menu_cb,
                        XmVaPUSHBUTTON, getting_started_str, 'G', NULL, NULL,
                        XmVaSEPARATOR,
                        XmVaPUSHBUTTON, about_str, 'A', NULL, NULL,
                        NULL);
        XmStringFree(getting_started_str);
        XmStringFree(about_str);

        XtManageChild(main_gui_data.menubar);
}

static void
create_gui_message_area(Widget main_win)
{
        main_gui_data.message_area_label = XmVaCreateLabel(main_win,
                        "message_area_label",
                        XmNalignment, XmALIGNMENT_BEGINNING,
                        XmNmarginLeft, XTEE_FORM_LR_MARGIN,
                        XmNmarginBottom, 15,
                        NULL);
        xtee_gui_set_motif_label_string(main_gui_data.message_area_label,
                        "Ready.");
        XtManageChild(main_gui_data.message_area_label);
}

static void
gui_create_main_application(void)
{
        XteeWorkAreaStruct *wa_struct;

        wa_struct = &main_gui_data.work_area_struct;
        main_gui_data.main_win = XmCreateMainWindow(main_gui_data.toplevel,
                        "main_win", NULL, 0);
        XtVaSetValues(main_gui_data.main_win,
                        XmNwidth, XTEE_GUI_START_WIDTH,
                        XmNheight, XTEE_GUI_START_HEIGHT,
                        NULL);
        gui_create_menubar();
        create_gui_work_area(main_gui_data.main_win);
        create_gui_message_area(main_gui_data.main_win);
        XtVaSetValues(main_gui_data.main_win,
                        XmNmenuBar, main_gui_data.menubar,
                        XmNworkWindow, wa_struct->parent_form,
                        XmNmessageWindow, main_gui_data.message_area_label,
                        NULL);
        XtManageChild(main_gui_data.main_win);
        disable_programs_btns();
}

static void
xtee_gui_free(void)
{
        free_XteeGuiBasicFormDialog(
                        &xtee_gui_data_struct.program_options_dialog);
        free_XteeGuiBasicFormDialog(&xtee_gui_data_struct.new_prefix_dialog);
        free_XteeGuiBasicFormDialog(&xtee_gui_data_struct.prefs_dialog);
        free_XteeGuiBasicFormDialog(
                        &xtee_gui_data_struct.prefix_options_dialog);
        free_XteeGuiBasicFormDialog(&xtee_gui_data_struct.new_program_dialog);
        XtDestroyWidget(main_gui_data.toplevel);
}

static
XTEE_XT_CALLBACK_FUNC(shell_close_callback)
{
        (void)w;
        (void)call_data;
        (void)client_data;
        print_info("Closing window shell");
        xtee_gui_free();
        xtee_clean();
        exit(0);
}

static void
set_window_close_callback(Widget shell)
{
        Display *dpy;
        Atom prop, prot;

        if (!shell) {
                fatal_error("Motif shell is NULL");
        }

        if (!(dpy = XtDisplay(shell))) {
                print_error("Cannot get X11 Display from window shell.");
                return;
        }
        if (!(prop = XmInternAtom(dpy, "WM_PROTOCOLS", False))) {
                print_error("Cannot get WM_PROTOCOLS atom");
                return;
        }
        if (!(prot = XmInternAtom(dpy, "WM_DELETE_WINDOW", True))) {
                print_error("Cannot get WM_DELETE_WINDOW atom");
                return;
        }
        XmAddProtocols(shell, prop, &prot, 1);
        XmAddProtocolCallback(shell, prop, prot, shell_close_callback, NULL);
}

static String fallback_resources[] = {
        "*XmLabelGadget.fontList: "
                "-adobe-helvetica-medium-r-normal-*-12-*-*-*-*-*-iso10646-1",
        "*XmLabel.fontList: "
                "-adobe-helvetica-medium-r-normal-*-12-*-*-*-*-*-iso10646-1",
        "*XmPushButton.fontList: "
                "-adobe-helvetica-medium-r-normal-*-12-*-*-*-*-*-iso10646-1",
        "*XmPushButtonGadget.fontList: "
                "-adobe-helvetica-medium-r-normal-*-12-*-*-*-*-*-iso10646-1",
        "*XmCascadeButton.fontList: "
                "-adobe-helvetica-medium-r-normal-*-12-*-*-*-*-*-iso10646-1",
        "*XmCascadeButtonGadget.fontList: "
                "-adobe-helvetica-medium-r-normal-*-12-*-*-*-*-*-iso10646-1",
        "*XmList.fontList: "
                "-adobe-helvetica-medium-r-normal-*-12-*-*-*-*-*-iso10646-1",
        "*XmToggleButtonGadget.fontList: "
                "-adobe-helvetica-medium-r-normal-*-12-*-*-*-*-*-iso10646-1",
        "*XmComboBox*fontList: "
                "-adobe-helvetica-medium-r-normal-*-12-*-*-*-*-*-iso10646-1",
        "*XmFileSelectionBox*fontList: "
                "-adobe-helvetica-medium-r-normal-*-12-*-*-*-*-*-iso10646-1",
        "*XmText.fontList: "
                "-misc-fixed-medium-r-*-*-13-*-*-*-*-80-iso10646-1",
        "*XmTextField.fontList: "
                "-misc-fixed-medium-r-*-*-13-*-*-*-*-80-iso10646-1",
        "*browse_btn.fontList: "
                "-adobe-helvetica-medium-r-normal-*-14-*-*-*-*-*-iso10646-1",
        "XTeetotaller*help_dialog*dialog_help_text.fontList: "
                "-adobe-helvetica-medium-r-normal-*-14-100-*-*-*-*-iso10646-1",
        NULL,
};

void
xtee_gui_init(int argc[static 1], char *argv[])
{
        const Screen *screen;
        int screen_width, screen_height;
        Dimension x_pos, y_pos;

        XtSetLanguageProc(NULL, NULL, NULL);
        main_gui_data.toplevel = XtVaOpenApplication(
                        &main_gui_data.app_context, "XTeetotaller", NULL, 0,
                        argc, argv, fallback_resources,
                        sessionShellWidgetClass, NULL);
        set_window_close_callback(main_gui_data.toplevel);

        screen = XtScreen(main_gui_data.toplevel);
        screen_width = WidthOfScreen(screen);
        screen_height = HeightOfScreen(screen);
        x_pos = (Dimension)((screen_width - XTEE_GUI_START_WIDTH) / 2);
        y_pos = (Dimension)((screen_height - XTEE_GUI_START_HEIGHT) / 2);
        XtVaSetValues(main_gui_data.toplevel,
                        XmNwidth, XTEE_GUI_START_WIDTH,
                        XmNheight, XTEE_GUI_START_HEIGHT,
                        XmNminWidth, XTEE_GUI_START_WIDTH - 50,
                        XmNminHeight, XTEE_GUI_START_HEIGHT - 80,
                        XmNx, x_pos,
                        XmNy, y_pos,
                        NULL);

        gui_create_main_application();
}

static
XTEE_XT_CALLBACK_FUNC(system_wine_not_installed_dialog_ok_cb)
{
        const char *true_str = "true";
        const char *false_str = "false";
        const char *config_val_str;
        Widget toggle_w = (Widget)client_data;
        bool toggle_w_state;

        (void)w;
        (void)call_data;
        toggle_w_state = !!XmToggleButtonGadgetGetState(toggle_w);
        if (toggle_w_state) {
                config_val_str = false_str;
        } else {
                config_val_str = true_str;
        }
        xtee_config_set_entry_value_and_write(
                        "gui.show_missing_system_wine_message",
                        config_val_str);
}

static void
show_system_wine_not_installed_dialog(void)
{
        static Widget dialog = NULL;
        static Widget dont_show_again_toggle = NULL;
        char *dialog_char_str = "System-wide Wine is not installed.\n"
                        "This means that prefixes with Wine version "
                        "set to System will not work.";
        char *toggle_char_str = "Don't show this again";
        XmString dialog_str = xtee_new_XmString(dialog_char_str);
        XmString dialog_title = xtee_new_XmString(
                        "System-wide Wine not found");
        XmString toggle_str = xtee_new_XmString(toggle_char_str);
        Arg dialog_args[] = {
                { XmNdialogTitle, (XtArgVal)dialog_title },
                { XmNmessageString, (XtArgVal)dialog_str },
                { XmNdialogStyle, XmDIALOG_PRIMARY_APPLICATION_MODAL },
        };
        Widget main_win = xtee_gui_get_main_win();

        dialog = XmCreateWarningDialog(main_win, "missing_system_wine_dialog",
                        dialog_args, XtNumber(dialog_args));
        xtee_gui_hide_dialog_cancel_button(dialog);
        xtee_gui_disable_dialog_help_button(dialog);
        XmStringFree(dialog_title);
        XmStringFree(dialog_str);
        dont_show_again_toggle = XtVaCreateManagedWidget(
                        "dont_show_again_toggle", xmToggleButtonGadgetClass,
                        dialog,
                        XmNlabelString, toggle_str,
                        XmNalignment, XmALIGNMENT_BEGINNING,
                        NULL);
        XmStringFree(toggle_str);
        XtAddCallback(dialog, XmNokCallback,
                        system_wine_not_installed_dialog_ok_cb,
                        dont_show_again_toggle);
        XtManageChild(dialog);
}

static
XTEE_XT_CALLBACK_FUNC(winetricks_error_dialog_unmap_cb)
{
        (void)w;
        (void)client_data;
        (void)call_data;
        exit(0);
}

void
xtee_gui_run(void)
{
        const char *show_no_system_wine_dialog;

        XtRealizeWidget(main_gui_data.toplevel);

        show_no_system_wine_dialog = xtee_config_get_entry_value(
                        "gui.show_missing_system_wine_message");
        if (!xtee_system_is_wine_installed
                        && xtee_string_to_bool(show_no_system_wine_dialog)) {
                show_system_wine_not_installed_dialog();
        }

        if(!xtee_system_is_winetricks_installed) {
                static Widget winetricks_error_dialog;
                XmString dialog_title = xtee_new_XmString(
                                "Winetricks not installed");
                XmString dialog_msg = xtee_new_XmString(
                                "Winetricks must be installed to use "
                                "XTeetotaller.");
                Arg dialog_args[] = {
                        { XmNdialogTitle, (XtArgVal)dialog_title },
                        { XmNmessageString, (XtArgVal)dialog_msg },
                        { XmNdialogStyle, XmDIALOG_PRIMARY_APPLICATION_MODAL },
                };
                winetricks_error_dialog = XmCreateErrorDialog(
                                main_gui_data.main_win,
                                "winetricks_error_dialog",
                                dialog_args, XtNumber(dialog_args));
                xtee_gui_hide_dialog_cancel_button(winetricks_error_dialog);
                xtee_gui_disable_dialog_help_button(winetricks_error_dialog);
                XtAddCallback(winetricks_error_dialog, XmNunmapCallback,
                                winetricks_error_dialog_unmap_cb, NULL);
                XtManageChild(winetricks_error_dialog);
        }

        XtAppMainLoop(main_gui_data.app_context);
}

Widget
xtee_gui_get_main_win(void)
{
        return main_gui_data.main_win;
}

static int
xtee_gui_exec(char pathname[static 1], char **args, size_t args_n,
                const XteeEnvData *env_data, size_t env_data_n)
{
        char **exec_args;
        int r;

        exec_args = malloc_or_exit((args_n + 2) * sizeof(const char *));;
        exec_args[0] = pathname;
        exec_args[args_n +  1] = NULL;
        if (args_n != 0) {
                memcpy(exec_args + 1, args, args_n * sizeof(const char *));
        }

        for (size_t i = 0; i < env_data_n; ++i) {
                const char *env_info_strs[5];

                env_info_strs[0] = "Setting ";
                env_info_strs[1] = env_data[i].name;
                env_info_strs[2] = " environment variable to ";
                env_info_strs[3] = env_data[i].value;
                env_info_strs[4] = NULL;
                print_info_strs(env_info_strs);
                setenv(env_data[i].name, env_data[i].value, 1);
        }
        r = execv(pathname, exec_args);
        free(exec_args);
        return r;
}

static void
xtee_gui_handle_busy_events(void)
{
        Display *dpy;
        long event_mask;
        XEvent event;

        event_mask = ButtonPressMask | ButtonReleaseMask | ButtonMotionMask
                | PointerMotionMask | KeyPressMask;
        dpy = xtee_gui_get_display();
        XFlush(dpy);
        xtee_gui_update_display();
        while (XCheckMaskEvent(dpy, event_mask, &event)) {
                /* Ignore events. */
        }
}

int
xtee_gui_fork_exec(char pathname[static 1], char **args, size_t args_n,
                const XteeEnvData *env_data, size_t env_data_n)
{
        pid_t pid;
        int rv;

        switch (pid = fork()) {
                case -1:
                        return -1;
                case 0:
                        exit(xtee_gui_exec(pathname, args, args_n, env_data,
                                                env_data_n));
                default:
                        print_info("Waiting for child process to end");
                        while (true) {
                                struct timespec req = { 0,
                                        XTEE_BUSY_NANOSLEEP };
                                int wait_rtrn;

                                xtee_gui_handle_busy_events();
                                wait_rtrn = waitpid(-1, &rv, WNOHANG);
                                if(wait_rtrn == -1) {
                                        return -1;
                                } else if(wait_rtrn != 0) {
                                        break;
                                }
                                nanosleep(&req, NULL);

                        }
                        if ((WEXITSTATUS(rv)) != 0) {
                                return -1;
                        }
                        break;
        }
        return 0;
}

int
xtee_gui_get_selected_program_string(XteeString str[static 1])
{
        XteePrefix *loaded_prefix;
        unsigned int *list_positions;
        int list_positions_n;
        Widget programs_list;

        loaded_prefix = xtee_state_get_loaded_prefix();
        programs_list = main_gui_data.work_area_struct.programs_list;
        XtVaGetValues(programs_list,
                        XmNselectedPositionCount, &list_positions_n,
                        XmNselectedPositions, &list_positions,
                        NULL);
        if (list_positions_n > 1) {
                fatal_error("Multiple selections in programs list.");
        } else if (list_positions_n == 0) {
                return -1;
        }
        *str = loaded_prefix->programs_ids[*list_positions - 1];
        return 0;
}

void
xtee_gui_print_get_program_data_error(enum XteeGetProgramDataStatus status)
{
        switch (status) {
                case XTEE_GET_PROGRAM_DATA_NOT_EXIST:
                        gui_print_error_log_and_dialog(
                                        "Executable does not exist.",
                                        main_gui_data.main_win);
                        break;
                case XTEE_GET_PROGRAM_DATA_NO_EXE_PATH:
                        gui_print_error_log_and_dialog(
                                        "Missing executable path in "
                                        "program configuration file.",
                                        main_gui_data.main_win);
                        break;
                case XTEE_GET_PROGRAM_DATA_READ_ERROR:
                        gui_print_error_log_and_dialog(
                                        "Program configuration file "
                                        "reading error.",
                                        main_gui_data.main_win);
                        break;
                default:
                        gui_print_error_log_and_dialog(
                                        "Cannot start program",
                                        main_gui_data.main_win);
                        break;
        }
}
