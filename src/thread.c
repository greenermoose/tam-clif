/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-clif: client-side JWZ-style threading.
 *
 * Implements the classic JWZ algorithm (id_table, root set, empty container
 * pruning, optional subject-table grouping, chronological sorting) using
 * SipHash-keyed tam_map_t tables and iterative traversals so untrusted or
 * adversarial headers cannot trigger hash flooding or stack overflow.
 */
#include "thread.h"

#include "header.h"
#include "maildir.h"
#include "raw.h"

#include <ctype.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <tam.h>
#include <tam_map.h>
#include <tam_parse.h>

#define NO_NODE SIZE_MAX

struct container {
	bool has_msg;
	size_t msg_index;
	size_t parent;
	size_t first_child;
	size_t next_sibling;
	bool has_date;
	int64_t date_sec;
	bool subject_is_reply;
	char *base_subject;
	bool alive;
};

struct pool {
	struct container *items;
	size_t count;
	size_t capacity;
};

static void pool_free(struct pool *p)
{
	for (size_t i = 0; i < p->count; i++)
		free(p->items[i].base_subject);
	free(p->items);
	p->items = NULL;
	p->count = 0;
	p->capacity = 0;
}

static size_t pool_alloc(struct pool *p)
{
	if (p->count == p->capacity) {
		size_t cap = p->capacity ? p->capacity * 2 : 64;
		struct container *grown =
			tam_reallocarray(p->items, cap, sizeof *grown);
		if (!grown)
			return NO_NODE;
		p->items = grown;
		p->capacity = cap;
	}
	size_t idx = p->count++;
	p->items[idx] = (struct container){
		.has_msg = false,
		.msg_index = NO_NODE,
		.parent = NO_NODE,
		.first_child = NO_NODE,
		.next_sibling = NO_NODE,
		.has_date = false,
		.date_sec = 0,
		.subject_is_reply = false,
		.base_subject = NULL,
		.alive = true,
	};
	return idx;
}

static void *encode_idx(size_t idx)
{
	return (void *)(uintptr_t)(idx + 1);
}

static size_t decode_idx(void *val)
{
	return (size_t)((uintptr_t)val - 1);
}

static bool would_cycle(const struct pool *p, size_t child, size_t parent)
{
	size_t cur = parent;
	size_t guard = p->count;

	while (cur != NO_NODE) {
		if (cur == child)
			return true;
		if (guard == 0)
			return true;
		guard--;
		cur = p->items[cur].parent;
	}
	return false;
}

static void unlink_from_parent(struct pool *p, size_t child)
{
	size_t parent = p->items[child].parent;
	if (parent == NO_NODE)
		return;
	size_t *link = &p->items[parent].first_child;
	while (*link != NO_NODE) {
		if (*link == child) {
			*link = p->items[child].next_sibling;
			break;
		}
		link = &p->items[*link].next_sibling;
	}
	p->items[child].parent = NO_NODE;
	p->items[child].next_sibling = NO_NODE;
}

static void link_child(struct pool *p, size_t parent, size_t child)
{
	/* Append to preserve arrival/scan order before final sort. */
	p->items[child].parent = parent;
	p->items[child].next_sibling = NO_NODE;
	size_t *tail = &p->items[parent].first_child;
	while (*tail != NO_NODE)
		tail = &p->items[*tail].next_sibling;
	*tail = child;
}

static size_t get_or_create_id(struct pool *p, tam_map_t *id_table,
                               const char *id)
{
	void *val = NULL;
	if (tam_map_get_cstr(id_table, id, &val))
		return decode_idx(val);

	size_t idx = pool_alloc(p);
	if (idx == NO_NODE)
		return NO_NODE;
	if (tam_map_put_cstr(id_table, id, encode_idx(idx), NULL) < 0)
		return NO_NODE;
	return idx;
}

/* Strip leading Re:/Re[N]:/Fwd:/Fw: prefixes, fold ASCII case, collapse spaces. */
static char *normalize_subject(const char *s, bool *is_reply_out)
{
	*is_reply_out = false;
	if (!s)
		return strdup("");

	const char *p = s;
	for (;;) {
		while (*p && isspace((unsigned char)*p))
			p++;
		const char *q = p;
		if ((q[0] == 'r' || q[0] == 'R') &&
		    (q[1] == 'e' || q[1] == 'E')) {
			q += 2;
			if (*q == '[') {
				q++;
				if (!isdigit((unsigned char)*q))
					break;
				while (isdigit((unsigned char)*q))
					q++;
				if (*q != ']')
					break;
				q++;
			}
			while (*q == ' ' || *q == '\t')
				q++;
			if (*q == ':') {
				*is_reply_out = true;
				p = q + 1;
				continue;
			}
		} else if ((q[0] == 'f' || q[0] == 'F') &&
		           (q[1] == 'w' || q[1] == 'W')) {
			q += 2;
			if (q[0] == 'd' || q[0] == 'D')
				q++;
			while (*q == ' ' || *q == '\t')
				q++;
			if (*q == ':') {
				*is_reply_out = true;
				p = q + 1;
				continue;
			}
		}
		break;
	}

	size_t len = strlen(p);
	char *out = malloc(len + 1);
	if (!out)
		return NULL;
	size_t w = 0;
	bool prev_space = true;
	for (size_t i = 0; i < len; i++) {
		unsigned char c = (unsigned char)p[i];
		if (isspace(c)) {
			if (!prev_space) {
				out[w++] = ' ';
				prev_space = true;
			}
		} else {
			out[w++] = (c >= 'A' && c <= 'Z') ? (char)(c + 32) : (char)c;
			prev_space = false;
		}
	}
	if (w > 0 && out[w - 1] == ' ')
		w--;
	out[w] = '\0';
	return out;
}

/* Global pointer for qsort comparator (single-threaded build). */
static const struct pool *g_sort_pool = NULL;

static int cmp_container_idx(const void *pa, const void *pb)
{
	size_t ia = *(const size_t *)pa;
	size_t ib = *(const size_t *)pb;
	const struct container *a = &g_sort_pool->items[ia];
	const struct container *b = &g_sort_pool->items[ib];

	if (a->has_date && b->has_date && a->date_sec != b->date_sec)
		return a->date_sec < b->date_sec ? -1 : 1;
	if (a->msg_index != b->msg_index)
		return a->msg_index < b->msg_index ? -1 : 1;
	return ia < ib ? -1 : (ia > ib ? 1 : 0);
}

static int sort_children(struct pool *p, size_t parent)
{
	size_t count = 0;
	for (size_t c = p->items[parent].first_child; c != NO_NODE;
	     c = p->items[c].next_sibling)
		count++;
	if (count <= 1)
		return 0;

	size_t *arr = tam_reallocarray(NULL, count, sizeof *arr);
	if (!arr)
		return -1;
	size_t k = 0;
	for (size_t c = p->items[parent].first_child; c != NO_NODE;
	     c = p->items[c].next_sibling)
		arr[k++] = c;

	g_sort_pool = p;
	qsort(arr, count, sizeof *arr, cmp_container_idx);
	g_sort_pool = NULL;

	p->items[parent].first_child = arr[0];
	for (size_t i = 0; i < count; i++)
		p->items[arr[i]].next_sibling = (i + 1 < count) ? arr[i + 1] : NO_NODE;
	free(arr);
	return 0;
}

struct prune_frame {
	size_t idx;
	bool expanded;
};

/* Step 4: iterative post-order pruning of empty (dummy) containers. */
static int prune_empty(struct pool *p, size_t **roots_io, size_t *root_count_io)
{
	size_t *roots = *roots_io;
	size_t root_count = *root_count_io;

	/* Attach all roots under a temporary synthetic sentinel so splicing
	 * root-level dummies uses the exact same parent/child list code. */
	size_t sentinel = pool_alloc(p);
	if (sentinel == NO_NODE)
		return -1;
	for (size_t i = 0; i < root_count; i++)
		link_child(p, sentinel, roots[i]);

	size_t cap = p->count < 64 ? 64 : p->count;
	struct prune_frame *stack = tam_reallocarray(NULL, cap, sizeof *stack);
	if (!stack)
		return -1;
	size_t sp = 0;

	for (size_t c = p->items[sentinel].first_child; c != NO_NODE;
	     c = p->items[c].next_sibling) {
		if (sp == cap) {
			cap *= 2;
			struct prune_frame *g =
				tam_reallocarray(stack, cap, sizeof *g);
			if (!g) {
				free(stack);
				return -1;
			}
			stack = g;
		}
		stack[sp++] = (struct prune_frame){ c, false };
	}

	while (sp > 0) {
		struct prune_frame f = stack[--sp];
		size_t u = f.idx;

		if (!f.expanded) {
			if (sp == cap) {
				cap *= 2;
				struct prune_frame *g =
					tam_reallocarray(stack, cap, sizeof *g);
				if (!g) {
					free(stack);
					return -1;
				}
				stack = g;
			}
			stack[sp++] = (struct prune_frame){ u, true };
			for (size_t c = p->items[u].first_child; c != NO_NODE;
			     c = p->items[c].next_sibling) {
				if (sp == cap) {
					cap *= 2;
					struct prune_frame *g =
						tam_reallocarray(stack, cap, sizeof *g);
					if (!g) {
						free(stack);
						return -1;
					}
					stack = g;
				}
				stack[sp++] = (struct prune_frame){ c, false };
			}
			continue;
		}

		if (p->items[u].has_msg)
			continue;

		size_t par = p->items[u].parent;
		size_t first = p->items[u].first_child;
		if (first == NO_NODE) {
			/* Empty dummy with no children: remove it. */
			unlink_from_parent(p, u);
			p->items[u].alive = false;
		} else if (par != sentinel ||
		           p->items[first].next_sibling == NO_NODE) {
			/* Non-root dummy, or root dummy with a single child:
			 * splice children into parent in place of u. */
			size_t *link = &p->items[par].first_child;
			while (*link != NO_NODE && *link != u)
				link = &p->items[*link].next_sibling;
			if (*link == u) {
				size_t after = p->items[u].next_sibling;
				*link = first;
				size_t last = first;
				for (size_t c = first; c != NO_NODE;
				     c = p->items[c].next_sibling) {
					p->items[c].parent = par;
					last = c;
				}
				p->items[last].next_sibling = after;
			}
			p->items[u].parent = NO_NODE;
			p->items[u].first_child = NO_NODE;
			p->items[u].next_sibling = NO_NODE;
			p->items[u].alive = false;
		}
		/* Root dummy with >1 children stays until Step 5b. */
	}

	free(stack);

	/* Rebuild root array from sentinel's children. */
	size_t new_count = 0;
	for (size_t c = p->items[sentinel].first_child; c != NO_NODE;
	     c = p->items[c].next_sibling)
		new_count++;

	size_t *new_roots = new_count
		? tam_reallocarray(NULL, new_count, sizeof *new_roots) : NULL;
	if (new_count && !new_roots)
		return -1;
	size_t k = 0;
	for (size_t c = p->items[sentinel].first_child; c != NO_NODE; ) {
		size_t next = p->items[c].next_sibling;
		p->items[c].parent = NO_NODE;
		p->items[c].next_sibling = NO_NODE;
		new_roots[k++] = c;
		c = next;
	}
	p->items[sentinel].first_child = NO_NODE;
	p->items[sentinel].alive = false;

	free(roots);
	*roots_io = new_roots;
	*root_count_io = new_count;
	return 0;
}

static size_t rep_container(const struct pool *p, size_t root)
{
	if (p->items[root].has_msg)
		return root;
	return p->items[root].first_child;
}

/* Step 5: group root set by normalized base subject. */
static int group_by_subject(struct pool *p, size_t *roots, size_t *root_count_io)
{
	size_t root_count = *root_count_io;
	if (root_count <= 1)
		return 0;

	tam_map_t *subj_table = tam_map_new(root_count);
	if (!subj_table)
		return -1;

	bool *removed = calloc(root_count, sizeof *removed);
	size_t *slot_of_root = tam_reallocarray(NULL, p->count, sizeof *slot_of_root);
	if (!removed || !slot_of_root) {
		free(removed);
		free(slot_of_root);
		tam_map_free(subj_table);
		return -1;
	}
	for (size_t i = 0; i < p->count; i++)
		slot_of_root[i] = NO_NODE;
	for (size_t i = 0; i < root_count; i++)
		slot_of_root[roots[i]] = i;

	int rc = 0;
	for (size_t i = 0; i < root_count; i++) {
		size_t r = roots[i];
		size_t rep = rep_container(p, r);
		if (rep == NO_NODE || !p->items[rep].base_subject ||
		    p->items[rep].base_subject[0] == '\0')
			continue;

		const char *subj = p->items[rep].base_subject;
		void *val = NULL;
		if (!tam_map_get_cstr(subj_table, subj, &val)) {
			if (tam_map_put_cstr(subj_table, subj, encode_idx(r), NULL) < 0) {
				rc = -1;
				break;
			}
			continue;
		}

		size_t old = decode_idx(val);
		if (old == r)
			continue;

		size_t old_rep = rep_container(p, old);
		bool old_dummy = !p->items[old].has_msg;
		bool r_dummy = !p->items[r].has_msg;
		bool old_reply = old_rep != NO_NODE && p->items[old_rep].subject_is_reply;
		bool r_reply = p->items[rep].subject_is_reply;

		bool r_wins = (old_dummy && !r_dummy) ||
		              (!old_dummy && !r_dummy && old_reply && !r_reply);

		if (r_wins) {
			/* Attach old (or old's children if dummy) under r. */
			if (old_dummy) {
				for (size_t c = p->items[old].first_child; c != NO_NODE; ) {
					size_t next = p->items[c].next_sibling;
					p->items[c].parent = NO_NODE;
					p->items[c].next_sibling = NO_NODE;
					link_child(p, r, c);
					c = next;
				}
				p->items[old].first_child = NO_NODE;
				p->items[old].alive = false;
			} else {
				link_child(p, r, old);
			}
			if (slot_of_root[old] != NO_NODE)
				removed[slot_of_root[old]] = true;
			if (tam_map_put_cstr(subj_table, subj, encode_idx(r), NULL) < 0) {
				rc = -1;
				break;
			}
		} else {
			/* Attach r (or r's children if dummy) under old. */
			if (r_dummy) {
				for (size_t c = p->items[r].first_child; c != NO_NODE; ) {
					size_t next = p->items[c].next_sibling;
					p->items[c].parent = NO_NODE;
					p->items[c].next_sibling = NO_NODE;
					link_child(p, old, c);
					c = next;
				}
				p->items[r].first_child = NO_NODE;
				p->items[r].alive = false;
			} else {
				link_child(p, old, r);
			}
			removed[i] = true;
		}
	}

	if (rc == 0) {
		size_t kept = 0;
		for (size_t i = 0; i < root_count; i++) {
			if (!removed[i])
				roots[kept++] = roots[i];
		}
		*root_count_io = kept;
	}

	free(removed);
	free(slot_of_root);
	tam_map_free(subj_table);
	return rc;
}

/* Step 5b: promote any remaining dummy root to its oldest child so every
 * displayed node is a real message with a stable Maildir key. */
static int promote_dummy_roots(struct pool *p, size_t *roots, size_t root_count)
{
	for (size_t i = 0; i < root_count; i++) {
		size_t r = roots[i];
		if (p->items[r].has_msg)
			continue;
		if (sort_children(p, r) < 0)
			return -1;
		size_t first = p->items[r].first_child;
		if (first == NO_NODE)
			continue;
		size_t rest = p->items[first].next_sibling;
		p->items[first].parent = NO_NODE;
		p->items[first].next_sibling = NO_NODE;
		for (size_t sib = rest; sib != NO_NODE; ) {
			size_t next = p->items[sib].next_sibling;
			p->items[sib].parent = NO_NODE;
			p->items[sib].next_sibling = NO_NODE;
			link_child(p, first, sib);
			sib = next;
		}
		p->items[r].first_child = NO_NODE;
		p->items[r].alive = false;
		roots[i] = first;
	}
	return 0;
}

struct dfs_frame {
	size_t container;
	size_t node_idx;
	size_t root_node;
	size_t depth;
	bool is_last;
	uint32_t branch_mask;
	bool closing;
};

static int linearize(struct pool *p, size_t *roots, size_t root_count,
                     size_t msg_count, struct clif_thread_node **nodes_out,
                     size_t *node_count_out)
{
	if (msg_count == 0) {
		*nodes_out = NULL;
		*node_count_out = 0;
		return 0;
	}

	/* Sort every container's children chronologically. */
	for (size_t i = 0; i < p->count; i++) {
		if (p->items[i].alive && p->items[i].first_child != NO_NODE) {
			if (sort_children(p, i) < 0)
				return -1;
		}
	}
	if (root_count > 1) {
		g_sort_pool = p;
		qsort(roots, root_count, sizeof *roots, cmp_container_idx);
		g_sort_pool = NULL;
	}

	struct clif_thread_node *nodes =
		tam_reallocarray(NULL, msg_count, sizeof *nodes);
	if (!nodes)
		return -1;

	size_t cap = msg_count < 64 ? 64 : msg_count * 2;
	struct dfs_frame *stack = tam_reallocarray(NULL, cap, sizeof *stack);
	if (!stack) {
		free(nodes);
		return -1;
	}
	size_t sp = 0;
	size_t emitted = 0;

	/* Push roots in reverse so root 0 is popped first. */
	for (size_t i = root_count; i > 0; i--) {
		if (sp == cap) {
			cap *= 2;
			struct dfs_frame *g = tam_reallocarray(stack, cap, sizeof *g);
			if (!g) {
				free(stack);
				free(nodes);
				return -1;
			}
			stack = g;
		}
		stack[sp++] = (struct dfs_frame){
			.container = roots[i - 1],
			.node_idx = NO_NODE,
			.root_node = NO_NODE,
			.depth = 0,
			.is_last = true,
			.branch_mask = 0,
			.closing = false,
		};
	}

	while (sp > 0) {
		struct dfs_frame f = stack[--sp];
		if (f.closing) {
			nodes[f.node_idx].descendant_count = emitted - 1 - f.node_idx;
			continue;
		}

		size_t c = f.container;
		if (!p->items[c].has_msg || emitted >= msg_count)
			continue;

		size_t idx = emitted++;
		size_t root_node = f.depth == 0 ? idx : f.root_node;
		nodes[idx] = (struct clif_thread_node){
			.msg_index = p->items[c].msg_index,
			.root_node = root_node,
			.depth = f.depth,
			.descendant_count = 0,
			.is_last_sibling = f.is_last,
			.branch_mask = f.branch_mask,
		};

		/* Push closing frame to backfill descendant_count. */
		if (sp == cap) {
			cap *= 2;
			struct dfs_frame *g = tam_reallocarray(stack, cap, sizeof *g);
			if (!g) {
				free(stack);
				free(nodes);
				return -1;
			}
			stack = g;
		}
		stack[sp++] = (struct dfs_frame){
			.node_idx = idx,
			.closing = true,
		};

		/* Collect children to push in reverse order. */
		size_t child_count = 0;
		for (size_t ch = p->items[c].first_child; ch != NO_NODE;
		     ch = p->items[ch].next_sibling)
			child_count++;
		if (child_count == 0)
			continue;

		size_t *children = tam_reallocarray(NULL, child_count, sizeof *children);
		if (!children) {
			free(stack);
			free(nodes);
			return -1;
		}
		size_t k = 0;
		for (size_t ch = p->items[c].first_child; ch != NO_NODE;
		     ch = p->items[ch].next_sibling)
			children[k++] = ch;

		uint32_t child_mask = f.branch_mask;
		if (f.depth >= 1 && f.depth <= 32 && !f.is_last)
			child_mask |= (1u << (unsigned)(f.depth - 1));

		for (size_t i = child_count; i > 0; i--) {
			if (sp == cap) {
				cap *= 2;
				struct dfs_frame *g =
					tam_reallocarray(stack, cap, sizeof *g);
				if (!g) {
					free(children);
					free(stack);
					free(nodes);
					return -1;
				}
				stack = g;
			}
			stack[sp++] = (struct dfs_frame){
				.container = children[i - 1],
				.node_idx = NO_NODE,
				.root_node = root_node,
				.depth = f.depth + 1,
				.is_last = (i == child_count),
				.branch_mask = child_mask,
				.closing = false,
			};
		}
		free(children);
	}

	free(stack);
	*nodes_out = nodes;
	*node_count_out = emitted;
	return 0;
}

void clif_thread_free(struct clif_thread_tree *tree)
{
	if (!tree)
		return;
	free(tree->nodes);
	free(tree->visible);
	*tree = (struct clif_thread_tree){ 0 };
}

int clif_thread_build(const struct clif_thread_input *inputs, size_t count,
                      bool subject_fallback, struct clif_thread_tree *out)
{
	if (!out || (!inputs && count != 0)) {
		errno = EINVAL;
		return -1;
	}
	if (count == 0) {
		clif_thread_free(out);
		out->active = true;
		return 0;
	}

	struct pool p = { 0 };
	tam_map_t *id_table = tam_map_new(count * 2);
	size_t *roots = NULL;
	size_t root_count = 0;
	size_t cycles_broken = 0;
	size_t broken_refs = 0;
	int rc = -1;

	if (!id_table)
		goto done;

	/* Step 1: populate id_table and wire parent/child links with cycle checks. */
	for (size_t i = 0; i < count; i++) {
		const struct clif_thread_input *in = &inputs[i];
		size_t c = NO_NODE;

		if (in->message_id && in->message_id[0] != '\0') {
			void *val = NULL;
			if (tam_map_get_cstr(id_table, in->message_id, &val)) {
				size_t existing = decode_idx(val);
				if (!p.items[existing].has_msg) {
					c = existing;
				} else {
					/* Duplicate Message-ID: keep both messages. */
					c = pool_alloc(&p);
				}
			} else {
				c = pool_alloc(&p);
				if (c != NO_NODE &&
				    tam_map_put_cstr(id_table, in->message_id,
				                     encode_idx(c), NULL) < 0) {
					c = NO_NODE;
				}
			}
		} else {
			c = pool_alloc(&p);
		}
		if (c == NO_NODE)
			goto done;

		p.items[c].has_msg = true;
		p.items[c].msg_index = in->msg_index;
		p.items[c].has_date = in->has_date;
		p.items[c].date_sec = in->has_date ? in->date.sec : 0;
		if (subject_fallback) {
			p.items[c].base_subject =
				normalize_subject(in->subject,
				                  &p.items[c].subject_is_reply);
			if (!p.items[c].base_subject)
				goto done;
		}

		/* Walk References chain, then In-Reply-To if not already the tail. */
		size_t prev_rc = NO_NODE;
		const char *last_ref_str = NULL;
		const char *ref_p = in->references;
		for (size_t r = 0; r < in->ref_count && ref_p; r++) {
			size_t rlen = strlen(ref_p);
			if (rlen > 0) {
				size_t rc_idx = get_or_create_id(&p, id_table, ref_p);
				if (rc_idx == NO_NODE)
					goto done;
				last_ref_str = ref_p;
				if (rc_idx == c) {
					cycles_broken++;
				} else {
					if (prev_rc != NO_NODE &&
					    p.items[rc_idx].parent == NO_NODE) {
						if (would_cycle(&p, rc_idx, prev_rc))
							cycles_broken++;
						else
							link_child(&p, prev_rc, rc_idx);
					}
					prev_rc = rc_idx;
				}
			}
			ref_p += rlen + 1;
		}

		if (in->in_reply_to && in->in_reply_to[0] != '\0' &&
		    (!last_ref_str || strcmp(last_ref_str, in->in_reply_to) != 0)) {
			size_t rc_idx = get_or_create_id(&p, id_table, in->in_reply_to);
			if (rc_idx == NO_NODE)
				goto done;
			if (rc_idx == c) {
				cycles_broken++;
			} else {
				if (prev_rc != NO_NODE &&
				    p.items[rc_idx].parent == NO_NODE) {
					if (would_cycle(&p, rc_idx, prev_rc))
						cycles_broken++;
					else
						link_child(&p, prev_rc, rc_idx);
				}
				prev_rc = rc_idx;
			}
		}

		if (prev_rc != NO_NODE && p.items[c].parent != prev_rc) {
			if (would_cycle(&p, c, prev_rc)) {
				cycles_broken++;
			} else {
				if (p.items[c].parent != NO_NODE)
					unlink_from_parent(&p, c);
				link_child(&p, prev_rc, c);
			}
		}
	}

	/* Count dummy containers that never received a real message. */
	for (size_t i = 0; i < p.count; i++) {
		if (!p.items[i].has_msg)
			broken_refs++;
	}

	/* Step 2 & 3: find root set and discard id_table. */
	tam_map_free(id_table);
	id_table = NULL;

	roots = tam_reallocarray(NULL, p.count, sizeof *roots);
	if (!roots)
		goto done;
	for (size_t i = 0; i < p.count; i++) {
		if (p.items[i].parent == NO_NODE)
			roots[root_count++] = i;
	}

	/* Step 4: prune empty containers iteratively. */
	if (prune_empty(&p, &roots, &root_count) < 0)
		goto done;

	/* Step 5: optional subject-table grouping. */
	if (subject_fallback && group_by_subject(&p, roots, &root_count) < 0)
		goto done;

	/* Step 5b: promote any remaining dummy roots so all rows are real. */
	if (promote_dummy_roots(&p, roots, root_count) < 0)
		goto done;

	/* Step 6: sort and linearize into DFS node array. */
	struct clif_thread_node *nodes = NULL;
	size_t node_count = 0;
	if (linearize(&p, roots, root_count, count, &nodes, &node_count) < 0)
		goto done;

	size_t *visible = node_count
		? tam_reallocarray(NULL, node_count, sizeof *visible) : NULL;
	if (node_count && !visible) {
		free(nodes);
		goto done;
	}
	for (size_t i = 0; i < node_count; i++)
		visible[i] = i;

	clif_thread_free(out);
	out->nodes = nodes;
	out->node_count = node_count;
	out->visible = visible;
	out->visible_count = node_count;
	out->cycles_broken = cycles_broken;
	out->broken_refs = broken_refs;
	out->default_collapsed = false;
	out->active = true;
	rc = 0;

done:
	free(roots);
	tam_map_free(id_table);
	pool_free(&p);
	return rc;
}

static bool delivery_time(const char *name, tam_instant_t *out)
{
	size_t n = strspn(name, "0123456789");
	uint64_t sec;

	if (n == 0 || name[n] != '.' ||
	    tam_parse_u64(name, n, 10, TAM_PARSE_NONE, &sec) < 0 ||
	    sec > 253402300799u)
		return false;
	*out = (tam_instant_t){ (int64_t)sec, 0 };
	return true;
}

struct owned_input {
	char *message_id;
	char *in_reply_to;
	char *references;
	char *subject;
};

int clif_thread_build_maildir(int mailboxfd, const struct clif_mailbox *box,
                              bool subject_fallback,
                              struct clif_thread_tree *out)
{
	if (!box || !out) {
		errno = EINVAL;
		return -1;
	}
	if (box->message_count == 0)
		return clif_thread_build(NULL, 0, subject_fallback, out);

	struct clif_header *hdr = malloc(sizeof *hdr);
	struct clif_thread_input *inputs =
		calloc(box->message_count, sizeof *inputs);
	struct owned_input *owned = calloc(box->message_count, sizeof *owned);
	int rc = -1;

	if (!hdr || !inputs || !owned)
		goto done;

	for (size_t i = 0; i < box->message_count; i++) {
		const struct clif_message *msg = &box->messages[i];
		struct clif_raw raw;

		inputs[i].msg_index = i;
		if (msg->filename &&
		    clif_maildir_raw(mailboxfd, msg->filename, 0, &raw) == 0) {
			clif_header_parse(&raw, hdr);
			clif_raw_free(&raw);

			if (hdr->message_id[0]) {
				owned[i].message_id = strdup(hdr->message_id);
				if (!owned[i].message_id)
					goto done;
				inputs[i].message_id = owned[i].message_id;
			}
			if (hdr->in_reply_to[0]) {
				owned[i].in_reply_to = strdup(hdr->in_reply_to);
				if (!owned[i].in_reply_to)
					goto done;
				inputs[i].in_reply_to = owned[i].in_reply_to;
			}
			if (hdr->ref_count > 0) {
				size_t ref_bytes = 0;
				for (size_t r = 0; r < hdr->ref_count; r++)
					ref_bytes += strlen(hdr->references + ref_bytes) + 1;
				owned[i].references = malloc(ref_bytes);
				if (!owned[i].references)
					goto done;
				memcpy(owned[i].references, hdr->references, ref_bytes);
				inputs[i].references = owned[i].references;
				inputs[i].ref_count = hdr->ref_count;
			}
			if (hdr->subject[0]) {
				owned[i].subject = strdup(hdr->subject);
				if (!owned[i].subject)
					goto done;
				inputs[i].subject = owned[i].subject;
			}
			if (hdr->has_date) {
				inputs[i].has_date = true;
				inputs[i].date = hdr->date;
			} else if (delivery_time(msg->filename, &inputs[i].date)) {
				inputs[i].has_date = true;
			}
		} else if (msg->filename &&
		           delivery_time(msg->filename, &inputs[i].date)) {
			inputs[i].has_date = true;
		}
	}

	rc = clif_thread_build(inputs, box->message_count, subject_fallback, out);

done:
	if (owned) {
		for (size_t i = 0; i < box->message_count; i++) {
			free(owned[i].message_id);
			free(owned[i].in_reply_to);
			free(owned[i].references);
			free(owned[i].subject);
		}
		free(owned);
	}
	free(inputs);
	free(hdr);
	return rc;
}

int clif_thread_project(struct clif_thread_tree *tree,
                        const struct clif_mailbox *box,
                        const struct clif_state *state,
                        bool default_collapsed)
{
	if (!tree || !box) {
		errno = EINVAL;
		return -1;
	}
	tree->default_collapsed = default_collapsed;
	if (!tree->active || tree->node_count == 0) {
		tree->visible_count = 0;
		return 0;
	}

	size_t vis = 0;
	for (size_t i = 0; i < tree->node_count; ) {
		const struct clif_thread_node *n = &tree->nodes[i];
		tree->visible[vis++] = i;
		if (n->depth == 0 && n->descendant_count > 0 &&
		    n->msg_index < box->message_count &&
		    clif_state_is_collapsed(state,
		                            box->messages[n->msg_index].filename,
		                            default_collapsed)) {
			i += 1 + n->descendant_count;
		} else {
			i += 1;
		}
	}
	tree->visible_count = vis;
	return 0;
}

size_t clif_thread_find_msg(const struct clif_thread_tree *tree,
                            size_t msg_index)
{
	if (!tree || !tree->active)
		return 0;
	for (size_t i = 0; i < tree->node_count; i++) {
		if (tree->nodes[i].msg_index == msg_index)
			return i;
	}
	return tree->node_count;
}

size_t clif_thread_visible_index(const struct clif_thread_tree *tree,
                                 const struct clif_mailbox *box,
                                 const struct clif_state *state)
{
	if (!tree || !tree->active || !box || !state)
		return 0;
	for (size_t i = 0; i < tree->visible_count; i++) {
		size_t ni = tree->visible[i];
		size_t mi = tree->nodes[ni].msg_index;
		if (mi < box->message_count &&
		    clif_state_at_cursor(state, box->messages[mi].filename))
			return i;
	}
	return tree->visible_count;
}

static void append_str(char *buf, size_t buflen, size_t *pos, const char *s)
{
	size_t n = strlen(s);
	if (*pos + n >= buflen)
		return;
	memcpy(buf + *pos, s, n);
	*pos += n;
	buf[*pos] = '\0';
}

size_t clif_thread_prefix(const struct clif_thread_tree *tree,
                          size_t visible_row, bool collapsed, bool ascii,
                          char *buf, size_t buflen)
{
	if (!tree || !tree->active || visible_row >= tree->visible_count) {
		if (buf && buflen > 0)
			buf[0] = '\0';
		return 0;
	}
	return clif_thread_prefix_node(tree, tree->visible[visible_row],
	                               collapsed, ascii, buf, buflen);
}

size_t clif_thread_prefix_node(const struct clif_thread_tree *tree,
                               size_t node_index, bool collapsed, bool ascii,
                               char *buf, size_t buflen)
{
	if (!buf || buflen == 0)
		return 0;
	buf[0] = '\0';
	if (!tree || !tree->active || node_index >= tree->node_count)
		return 0;

	const struct clif_thread_node *n = &tree->nodes[node_index];
	if (n->depth == 0) {
		if (n->descendant_count > 0 && collapsed) {
			int w = snprintf(buf, buflen, "[+%zu] ", n->descendant_count);
			return w > 0 && (size_t)w < buflen ? (size_t)w : strlen(buf);
		}
		return 0;
	}

	size_t pos = 0;
	size_t d = n->depth > CLIF_THREAD_DEPTH_MAX ? CLIF_THREAD_DEPTH_MAX : n->depth;
	for (size_t lvl = 1; lvl < d; lvl++) {
		bool cont = lvl <= 32 && (n->branch_mask & (1u << (unsigned)(lvl - 1))) != 0;
		append_str(buf, buflen, &pos, cont ? (ascii ? "| " : "│ ") : "  ");
	}
	if (n->is_last_sibling)
		append_str(buf, buflen, &pos, ascii ? "`- " : "└─ ");
	else
		append_str(buf, buflen, &pos, ascii ? "|- " : "├─ ");
	return pos;
}
