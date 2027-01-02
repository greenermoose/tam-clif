/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-clif: shared libtam-tui action and keybinding registration.
 */
#ifndef TAM_CLIF_BINDS_H
#define TAM_CLIF_BINDS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

#include <tam_tui.h>

/* Build the libtam-tui action set from intent_specs[] and builtin_bindings[],
 * optionally layering user key and action files on top. Returns NULL with
 * a file:line diagnostic in err if user files are invalid or OOM occurs. */
tam_tui_actions_t *clif_binds_new(bool user, char *err, size_t errlen);

/* Print effective bindings as "view\tkey\taction\ttitle\n" for --binds. */
int clif_binds_print(const tam_tui_actions_t *actions, FILE *out);

#endif
