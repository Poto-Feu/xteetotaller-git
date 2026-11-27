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

#ifndef XTEE_STRING_H
#define XTEE_STRING_H

#include "xtee_error.h"

#include <ctype.h>
#include <stdbool.h>
#include <stddef.h>
#include <string.h>

/* These struct types are basically wrapper around char strings.
 * They are mostly used to avoid repeated calls to strlen and to more easily
 * compare strings.
 * As both of these structs type are quite small, passing a pointer to a
 * function is only useful if structs of these type are meant to be modified
 * by this function. */

/* XteeString is used for dynamically-allocated strings. */
typedef struct XteeString {
        char *s;
        size_t n;
} XteeString;

/* XteeConstString can be used either as a "reference" to an already existing
 * XteeString or simply be initialized with a string literal.
 * It does not manage any memory allocation and is mostly used as a generic
 * string wrapper. */
typedef struct XteeConstString {
        const char *s;
        size_t n;
} XteeConstString;

typedef struct XteeStringList {
        XteeString *data;
        size_t n;
} XteeStringList;

#define XTEE_CONSTSTRING_STATIC_INIT(x) { x, sizeof(x) - 1 }

/* When using this function, only use memory allocated char strings and DO NOT
 * free it after calling this function.
 * The memory allocation is "moved" to and managed through the returned
 * XteeString. */
XteeString move_string_to_XteeString(char s[static 1]);

XteeString XteeString_create_from_charstring(const char s[static 1]);

XteeString XteeConstString_to_new_XteeString(const XteeConstString);
XteeString XteeString_merge_char_strings(const char s1[static 1],
                const char s2[static 1]);
XteeString XteeString_merge_XteeConstString_charstring(
                const XteeConstString cstr, const char charstr[static 1]);
XteeString XteeString_merge_XteeConstStrings(
                const XteeConstString cstr1, const XteeConstString cstr2);

/* Merge all char strings in block until NULL is encountered. */
char *xtee_string_merge_char_strings_block(const char *strs[static 1]);

void XteeStringList_free(XteeStringList list);
void xtee_add_charstring_to_XteeStringList(XteeStringList list[static 1],
                const char s[static 1]);
void xtee_remove_string_in_XteeStringList(XteeStringList list[static 1],
                size_t i);
XteeStringList XteeStringList_duplicate(XteeStringList list);
bool XteeStringList_is_charstring_present(
                const XteeStringList list[restrict static 1],
                const char s[restrict static 1]);

inline void
XteeString_free(XteeString xteestr)
{
        free(xteestr.s);
}

inline XteeConstString
XteeString_to_XteeConstString(const XteeString xteestr)
{
        XteeConstString const_xteestr;

        const_xteestr.s = xteestr.s;
        const_xteestr.n = xteestr.n;

        return const_xteestr;
}

inline XteeString
XteeString_duplicate(const XteeString str)
{
        return XteeConstString_to_new_XteeString(
                        XteeString_to_XteeConstString(str));
}

inline bool
xtee_strcmp_bool(const char s1[static 1], const char s2[static 1])
{
        return (strcmp(s1, s2) == 0);
}

inline bool
xtee_is_charstring_number(const char s[static 1])
{
        while(*s != '\0') {
                if (!isdigit((int)*s)) {
                        return false;
                }
                ++s;
        }
        return true;
}

inline char *
xtee_strdup_or_exit(const char s[static 1])
{
        char *r;

        if (!(r = strdup(s))) {
                fatal_error("strdup failed");
        }
        return r;
}

inline void
init_XteeStringList(XteeStringList list[static 1])
{
        list->data = NULL;
        list->n = 0;
}

inline bool
charstring_has_equal_sign(const char s[static 1])
{
        while (*s != '\0') {
                if (*s == '=') {
                        return true;
                }
                ++s;
        }
        return false;
}

inline char *
xtee_string_merge_char_strings(const char s1[static 1],
                const char s2[static 1])
{
        const char *strs_block[3] = { s1, s2, NULL };
        return xtee_string_merge_char_strings_block(strs_block);
}

#endif
