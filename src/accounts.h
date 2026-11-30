/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef TAM_CLIF_ACCOUNTS_H
#define TAM_CLIF_ACCOUNTS_H

#include "state.h"

/* Load a complete owned snapshot. A missing or empty file gives an empty
 * snapshot. On failure, leave the output untouched. */
int clif_accounts_load(const char *path, struct clif_snapshot *out,
                       char *err, size_t errlen);
int clif_accounts_load_default(struct clif_snapshot *out, char *err,
                               size_t errlen);

/* Only for snapshots owned by the account loader. */
void clif_accounts_free(struct clif_snapshot *snapshot);

/* Rescan mailbox messages under the account's maildir. INBOX uses
 * CLIF_SCAN_DESCRIBE; other folders get names only until 0.2.5. On failure,
 * leave the snapshot untouched. */
int clif_accounts_refresh_mailbox(struct clif_snapshot *snapshot,
                                  const char *account_id,
                                  const char *mailbox_id);

#endif
