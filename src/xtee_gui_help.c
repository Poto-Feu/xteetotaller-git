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

#include "xtee_gui_help.h"
#include "xtee_error.h"
#include "xtee_gui_common.h"

#include <Xm/DialogS.h>
#include <Xm/Form.h>
#include <Xm/PushB.h>
#include <Xm/RowColumn.h>
#include <Xm/Text.h>

#include <stdbool.h>

#define XTEE_GUI_HELP_DIALOG_WIDTH 600
#define XTEE_GUI_HELP_DIALOG_HEIGHT 450

#define XTEE_GUI_HELP_LR_MARGIN 25

enum XteeGuiHelpSection {
        XTEE_GUI_HELP_SECTION_QUICK_START = 0,
        XTEE_GUI_HELP_SECTION_LAST
};

typedef struct XteeGuiHelpDialog {
        Widget shell;
        Widget parent_form;
        Widget dialog_form;
        Widget help_text;
        Widget close_column;
        Widget close_btn;
} XteeGuiHelpDialog;

static XteeGuiHelpDialog help_dialog_data;
static bool is_help_dialog_ready = false;
static bool is_help_dialog_shown = false;

static
XTEE_XT_CALLBACK_FUNC(help_dialog_unmap_cb)
{
        (void)w;
        (void)client_data;
        (void)call_data;
        is_help_dialog_shown = false;
}

static
XTEE_XT_CALLBACK_FUNC(close_btn_cb)
{
        (void)w;
        (void)client_data;
        (void)call_data;
        XtUnmanageChild(help_dialog_data.parent_form);
}

static void
xtee_gui_help_create_dialog(Widget main_win)
{
        Arg shell_args[] = {
                { XmNtitle, (XtArgVal)"Help" },
                { XmNmaxWidth, XTEE_GUI_HELP_DIALOG_WIDTH + 10 },
                { XmNminWidth, XTEE_GUI_HELP_DIALOG_WIDTH + 10 },
                { XmNmaxHeight, XTEE_GUI_HELP_DIALOG_HEIGHT },
                { XmNminHeight, XTEE_GUI_HELP_DIALOG_HEIGHT },
        };
        Arg parent_form_args[] = {
                { XmNwidth, XTEE_GUI_HELP_DIALOG_WIDTH + 5 },
                { XmNheight, XTEE_GUI_HELP_DIALOG_HEIGHT + 5 },
        };
        Arg scrolled_text_args[] = {
                { XmNeditable, False },
                { XmNeditMode, XmMULTI_LINE_EDIT },
                { XmNwordWrap, True },
                { XmNcursorPositionVisible, False },
                { XmNscrollHorizontal, False },
                { XmNleftAttachment, XmATTACH_FORM },
                { XmNrightAttachment, XmATTACH_FORM },
                { XmNtopAttachment, XmATTACH_FORM },
        };

        help_dialog_data.shell = XmCreateDialogShell(main_win, "help_dialog",
                        shell_args, XtNumber(shell_args));
        help_dialog_data.parent_form = XmCreateForm(help_dialog_data.shell,
                        "dialog_parent_form", parent_form_args,
                        XtNumber(parent_form_args));
        XtAddCallback(help_dialog_data.parent_form, XmNunmapCallback,
                        help_dialog_unmap_cb, NULL);
        help_dialog_data.close_column = XtVaCreateWidget("dialog_close_column",
                        xmRowColumnWidgetClass, help_dialog_data.parent_form,
                        XmNorientation, XmHORIZONTAL,
                        XmNmarginWidth, 0,
                        XmNmarginHeight, 0,
                        XmNspacing, 8,
                        XmNbottomAttachment, XmATTACH_FORM,
                        XmNbottomOffset, 12,
                        XmNleftAttachment, XmATTACH_FORM,
                        XmNleftOffset, XTEE_GUI_HELP_LR_MARGIN,
                        XmNrightAttachment, XmATTACH_FORM,
                        XmNrightOffset, XTEE_GUI_HELP_LR_MARGIN,
                        NULL);
        help_dialog_data.close_btn = XtVaCreateManagedWidget(
                        "Close", xmPushButtonWidgetClass,
                        help_dialog_data.close_column,
                        XmNbottomAttachment, XmATTACH_FORM,
                        XmNbottomOffset, 12,
                        XmNleftAttachment, XmATTACH_FORM,
                        XmNleftOffset, XTEE_GUI_HELP_LR_MARGIN,
                        NULL);
        XtAddCallback(help_dialog_data.close_btn, XmNactivateCallback,
                        close_btn_cb, NULL);
        XtManageChild(help_dialog_data.close_column);
        XtVaSetValues(help_dialog_data.parent_form,
                        XmNcancelButton, help_dialog_data.close_btn,
                        NULL);
        help_dialog_data.help_text = XmCreateScrolledText(
                        help_dialog_data.parent_form, "dialog_help_text",
                        scrolled_text_args, XtNumber(scrolled_text_args));
        XtVaSetValues(XtParent(help_dialog_data.help_text),
                        XmNbottomAttachment, XmATTACH_WIDGET,
                        XmNbottomWidget, help_dialog_data.close_column,
                        XmNbottomOffset, 12,
                        NULL);
        XtManageChild(help_dialog_data.help_text);
        is_help_dialog_ready = true;
        print_info("Help dialog created");
}

static void
xtee_gui_help_set_dialog_text(enum XteeGuiHelpSection section)
{
        char *quick_start_content = {
                "Welcome to XTeetotaller!\n"
                        "This guide will help you getting started with this "
                        "program.\n\n"
                        "XTeetotaller data directory\n"
                        "---------------------------\n"
                        "Since you may need to explore the XTeetotaller data "
                        "directory, you should know where it is located.\n"
                        "It is present in the directory pointed by the "
                        "XTEE_DATA_DIR environment variable or in "
                        "$HOME/.xteetotaller if the former is not set.\n"
                        "Please note that XTeetotaller will not create a "
                        "subdirectory within $XTEE_DATA_DIR but will place "
                        "its files in the root directory pointed by the "
                        "environment variable.\n\n"
                        "Prefix creation requirements\n"
                        "----------------------------\n"
                        "The first thing you should do is create a prefix. "
                        "However, before that there are two matters you "
                        "should take care of:\n"
                        "1. Check if a supported Wine version is installed\n"
                        "2. Create a directory where the Wine prefix files "
                        "will be stored\n"
                        "The first point will be detailed in the next "
                        "section.\n"
                        "You should be able to fulfill the second condition "
                        "by yourself.\n\n"
                        "Wine versions\n"
                        "-------------\n"
                        "There are two ways of using Wine with XTeetotaller:\n"
                        "1. Using the system-wide Wine version\n"
                        "2. Installing a Wine build in the XTeetotaller data "
                        "directory\n"
                        "In the first case, you need to select the \"System\" "
                        "Wine version while creating the prefix.\n"
                        "In the second case, Wine builds must be placed in \n"
                        "the components/wine subdirectory inside XTeetotaller "
                        "data directory.\n"
                        "GNU/Linux users can find pre-built Wine versions \n"
                        "at the time of this writing (2026-12-12) in the "
                        "Wine-Builds GitHub repository maitained by Kron4ek: "
                        "https://github.com/Kron4ek/Wine-Builds\n\n"
                        "Creating the prefix\n"
                        "-------------------\n"
                        "After doing the steps from the previous sections, "
                        "click on File->New Prefix.\n"
                        "Once the dialog is opened, you can set the prefix "
                        "name and where the prefix directory is located. "
                        "For the latter, simply set it to the directory you "
                        "just created. "
                        "You also need to select the Wine prefix architecture "
                        "and a matching Wine version. "
                        "Please note that if the selected Wine version does "
                        "not support the selected architecture, XTeetotaller "
                        "will prevent you from creating this prefix so you do "
                        "not have to worry about making a mistake.\n"
                        "If you do not want Wine to create symlinks to your "
                        "home directory, check the \"Isolate home\" option. "
                        "If you forgot to check this option, you can disable "
                        "these symlinks later through Winetricks with the "
                        "\"isolate_home\" option.\n"
                        "Prefix creation can take a few minutes, especially "
                        "on a hard drive.\n\n"
                        "What to do after prefix creation\n"
                        "--------------------------------\n"
                        "XTeetotaller will automatically load the prefix "
                        "after creation if no error occured. "
                        "From now, you can do several things:\n"
                        "- Run any program within the prefix by clicking on "
                        "Prefix->Run executable in prefix. "
                        "This is mainly useful for one-time use of a program "
                        "or installers.\n"
                        "- Create a program entry to launch it easily from "
                        "the prefix programs list with Prefix->New program. "
                        "This is meant for programs that are frequently used "
                        "with the prefix.\n"
                        "- Run a Wine utility such as winecfg or winetricks "
                        "with the Wine menu. For instance, you can emulate a "
                        "virtual desktop with winecfg.\n\n"
                        "Program creation will not be detailled here as its "
                        "creation dialog is simple enough to be "
                        "self-explanatory.\n\n"
                        "You now know the basics to use XTeetotaller. "
                        "Feel free to explore the prefix and program settings "
                        "on your own."
        };
        char *section_text;

        switch (section) {
                case XTEE_GUI_HELP_SECTION_QUICK_START:
                        print_info("Setting help dialog text to "
                                        "\"Quick start\" section");
                        section_text = quick_start_content;
                        break;
                default:
                        return;
        }
        XmTextSetString(help_dialog_data.help_text, section_text);
}

static void
xtee_gui_help_show_dialog(Widget main_win, enum XteeGuiHelpSection section)
{
        if (is_help_dialog_shown) {
                print_info("Help dialog already mapped");
        } else if (!is_help_dialog_ready) {
                xtee_gui_help_create_dialog(main_win);
        } else {
                print_info("Help dialog already exists");
        }

        xtee_gui_help_set_dialog_text(section);
        if (!is_help_dialog_shown) {
                XtManageChild(help_dialog_data.parent_form);
                is_help_dialog_shown = true;
                print_info("Showing help dialog");
        }
}

void
xtee_gui_help_show_quick_start(Widget main_win)
{
        xtee_gui_help_show_dialog(main_win,
                        XTEE_GUI_HELP_SECTION_QUICK_START);
}
