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

#ifndef XTEE_GUI_FORMS_H
#define XTEE_GUI_FORMS_H

#include "xtee_gui_common.h"
#include "xtee_string.h"

#include <stdlib.h>

#define XTEE_FORM_LR_MARGIN 25

typedef struct XteeGuiLabelTextForm {
        Widget form;
        Widget label;
        Widget text;
} XteeGuiLabelTextForm;

/* LTPF = LabelTextPathForm. It is too long to not be abbreviated. */
typedef struct XteeGuiLTPF {
        Widget form;
        Widget label;
        Widget text;
        Widget browse_btn;
        Widget browse_dialog;
} XteeGuiLTPF;

typedef struct XteeGuiRadioBoxForm {
        Widget form;
        Widget label;
        Widget row_column;
        Widget *choices_w;
        size_t choices_n;
} XteeGuiRadioBoxForm;

typedef struct XteeGuiDropDownListForm {
        Widget form;
        Widget label;
        Widget list;
} XteeGuiDropDownListForm;

typedef struct XteeGuiListButtonsForm {
        Widget form;
        Widget label;
        Widget child_form;
        Widget list;
        Widget row_column;
        Widget *buttons;
        size_t buttons_n;
} XteeGuiListButtonsForm;

typedef struct XteeGuiStringAndButtonForm {
        Widget form;
        Widget label;
        Widget string_label;
        Widget button;
} XteeGuiStringAndButtonForm;

enum XteeGuiFormFieldType {
        XTEE_GUI_FORM_FIELD_LABELTEXT = 0,
        XTEE_GUI_FORM_FIELD_LTPF,
        XTEE_GUI_FORM_FIELD_TOGGLE,
        XTEE_GUI_FORM_FIELD_RADIOBOX,
        XTEE_GUI_FORM_FIELD_DROPDOWNLIST,
        XTEE_GUI_FORM_FIELD_LIST_BUTTONS,
        XTEE_GUI_FORM_FIELD_STRING_AND_BUTTON,
        /* Not used, only set to compare it with previous */
        XTEE_GUI_FORM_FIELD_LAST,
};

/* Each field type must be either store its data in a single Widget or in a
 * struct which must have the main Widget as its first member.
 * This way, the main Widget of each field can be acquired with type punning
 * through the union. */
typedef struct XteeGuiFormField {
        union {
                Widget field_widget;
                XteeGuiLabelTextForm ltf;
                XteeGuiLTPF ltpf;
                Widget toggle_g;
                XteeGuiRadioBoxForm radiobox_form;
                XteeGuiDropDownListForm dropdownlist_form;
                XteeGuiListButtonsForm listbuttons_form;
                XteeGuiStringAndButtonForm stringandbutton_form;
        } data;
        enum XteeGuiFormFieldType type;
} XteeGuiFormField;

typedef struct XteeGuiBasicFormDialog {
        Widget shell;
        Widget parent_form;
        Widget scroll_window;
        Widget dialog_form;
        Widget ok_btn;
        Widget cancel_btn;
        Widget ok_cancel_column;
        XteeGuiFormField *fields;
        size_t fields_n;
        size_t capacity;
} XteeGuiBasicFormDialog;

void free_XteeGuiFormField(XteeGuiFormField *field);
/* Only use on LabelTextForm, LTPF and ComboBox fields. */
char *get_XteeGuiFormField_string_value(XteeGuiFormField field[static 1]);
void reset_XteeGuiFormField(XteeGuiFormField field[static 1]);

void create_XteeGuiBasicFormDialog(XteeGuiBasicFormDialog dialog[static 1],
                Widget parent, char name[static 1], char title[static 1]);
void create_XteeGuiBasicFormDialog_2(XteeGuiBasicFormDialog dialog[static 1],
                Widget parent, char name[static 1], char title[static 1],
                Dimension width, Dimension height);
void free_XteeGuiBasicFormDialog(XteeGuiBasicFormDialog dialog[static 1]);

/* The pointers returned by these functions may be invalid after another
 * field is added to the dialog. */
XteeGuiFormField *get_last_XteeGuiFormField_data(
                XteeGuiBasicFormDialog dialog[static 1]);
XteeGuiFormField *XteeGuiBasicFormDialog_get_field(
                const XteeGuiBasicFormDialog dialog[static 1], size_t i);

/* Can only add Toggle fields */
void add_label_text_form_field_to_XteeGuiBasicFormDialog(
                XteeGuiBasicFormDialog dialog[static 1],
                char w_name[static 1], char label_str[static 1],
                Arg *text_args, unsigned int text_args_n);
void add_ltpf_field_to_XteeGuiBasicFormDialog(
                XteeGuiBasicFormDialog dialog[static 1],
                char w_name[static 1], char label_str[static 1],
                Arg *text_args, unsigned int text_args_n,
                Arg *filesel_args, unsigned int filesel_args_n,
                unsigned char file_type_mask);
void add_toggle_form_field_to_XteeGuiBasicFormDialog(
                XteeGuiBasicFormDialog dialog[static 1],
                char w_name[static 1], char label_str[static 1]);

void add_radiobox_field_to_XteeGuiBasicFormDialog(
                XteeGuiBasicFormDialog dialog[static 1],
                const char w_name[static 1], char label_str[static 1],
                char **choices_str, unsigned int choices_n);
void add_dropdownlist_field_to_XteeGuiBasicFormDialog(
                XteeGuiBasicFormDialog dialog[static 1],
                const char w_name[static 1], char label_str[static 1],
                XteeStringList choices_strs);
void add_list_buttons_field_to_XteeGuiBasicFormDialog(
                XteeGuiBasicFormDialog dialog[static 1],
                const char w_name[static 1], char label_str[static 1],
                XteeStringList buttons_names, char **buttons_strs,
                bool are_btns_enabled);
void add_string_and_button_field_to_XteeGuiBasicFormDialog(
                XteeGuiBasicFormDialog dialog[static 1],
                const char w_name[static 1], char label_str[static 1],
                const char string_name[static 1], char string_str[static 1],
                const char button_name[static 1], char button_str[static 1],
                XTEE_XT_CALLBACK_FUNC_PTR(button_cb), void *client_data);

void XteeGuiLabelTextForm_set_text_string(XteeGuiLabelTextForm form[static 1],
                char *s);

/* Add a XmNvalueChangedCallback to each RadioBox children.
 * The client_data will contain the id number of the toggle that triggered it
 * casted to an XtPointer.
 * Id number of each button starts from 1, and not 0 - the latter can be used
 * as a value for a global state variable as no RadioBox toggles are set in
 * their initial state. */
void XteeGuiRadioBoxForm_add_callback(
                XteeGuiRadioBoxForm radiobox_form[static 1],
                void (*cb_func)(Widget, XtPointer, XtPointer));

void XteeGuiListButtonsForm_button_set_sensitive(
                XteeGuiListButtonsForm form[static 1],
                size_t button_i, Boolean sensitive);

inline void
reset_XteeGuiBasicFormDialog_fields(XteeGuiBasicFormDialog dialog[static 1])
{
        for (size_t i = 0; i < dialog->fields_n; ++i) {
                reset_XteeGuiFormField(&dialog->fields[i]);
        }
}

inline void
manage_XteeGuiBasicFormDialog(XteeGuiBasicFormDialog dialog[static 1])
{
        XtManageChild(dialog->dialog_form);
        XtManageChild(dialog->scroll_window);
        XtManageChild(dialog->parent_form);
}

inline void
unmanage_XteeGuiBasicFormDialog(XteeGuiBasicFormDialog dialog[static 1])
{
        XtUnmanageChild(dialog->parent_form);
}

#endif
