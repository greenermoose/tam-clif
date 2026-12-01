/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Unit and synthetic Maildir tests for JWZ-style threading (0.4.1).
 */
#include "thread.h"

#include "accounts.h"
#include "maildir.h"
#include "state.h"

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static int failures;

#define CHECK(cond) do { \
	if (!(cond)) { \
		fprintf(stderr, "%s:%d: CHECK failed: %s\n", \
		        __FILE__, __LINE__, #cond); \
		failures++; \
	} \
} while (0)

static struct clif_thread_input mk_in(size_t idx, const char *mid,
                                      const char *irt, const char *refs,
                                      size_t ref_count, const char *subj,
                                      int64_t sec)
{
	return (struct clif_thread_input){
		.msg_index = idx,
		.message_id = mid,
		.in_reply_to = irt,
		.references = refs,
		.ref_count = ref_count,
		.subject = subj,
		.has_date = sec > 0,
		.date = { sec, 0 },
	};
}

static void test_references_and_siblings(void)
{
	static const char refs_c[] = "a@ex\0b@ex\0";
	struct clif_thread_input in[] = {
		mk_in(0, "a@ex", "", NULL, 0, "Root topic", 1000),
		mk_in(1, "d@ex", "a@ex", "a@ex\0", 1, "Re: Root topic", 3000),
		mk_in(2, "b@ex", "a@ex", "a@ex\0", 1, "Re: Root topic", 2000),
		mk_in(3, "c@ex", "b@ex", refs_c, 2, "Re: Root topic", 2500),
		mk_in(4, "other@ex", "", NULL, 0, "Unrelated", 1500),
	};
	struct clif_thread_tree t = { 0 };

	CHECK(clif_thread_build(in, 5, true, &t) == 0);
	CHECK(t.active);
	CHECK(t.node_count == 5);
	CHECK(t.visible_count == 5);
	CHECK(t.cycles_broken == 0);
	CHECK(t.broken_refs == 0);

	/* Expected order:
	 * 0: a@ex (idx 0, depth 0, desc 3)
	 * 1:   b@ex (idx 2, depth 1, desc 1, !last)
	 * 2:     c@ex (idx 3, depth 2, desc 0, last, branch_mask bit 0 set)
	 * 3:   d@ex (idx 1, depth 1, desc 0, last)
	 * 4: other@ex (idx 4, depth 0, desc 0)
	 */
	CHECK(t.nodes[0].msg_index == 0 && t.nodes[0].depth == 0 && t.nodes[0].descendant_count == 3);
	CHECK(t.nodes[1].msg_index == 2 && t.nodes[1].depth == 1 && !t.nodes[1].is_last_sibling);
	CHECK(t.nodes[2].msg_index == 3 && t.nodes[2].depth == 2 && t.nodes[2].is_last_sibling);
	CHECK((t.nodes[2].branch_mask & 1u) != 0);
	CHECK(t.nodes[3].msg_index == 1 && t.nodes[3].depth == 1 && t.nodes[3].is_last_sibling);
	CHECK(t.nodes[4].msg_index == 4 && t.nodes[4].depth == 0 && t.nodes[4].descendant_count == 0);

	char buf[64];
	CHECK(clif_thread_prefix(&t, 0, false, false, buf, sizeof buf) == 0);
	CHECK(clif_thread_prefix(&t, 0, true, false, buf, sizeof buf) > 0);
	CHECK(strcmp(buf, "[+3] ") == 0);
	CHECK(clif_thread_prefix(&t, 1, false, false, buf, sizeof buf) > 0);
	CHECK(strcmp(buf, "├─ ") == 0);
	CHECK(clif_thread_prefix(&t, 2, false, false, buf, sizeof buf) > 0);
	CHECK(strcmp(buf, "│ └─ ") == 0);
	CHECK(clif_thread_prefix(&t, 2, false, true, buf, sizeof buf) > 0);
	CHECK(strcmp(buf, "| `- ") == 0);
	CHECK(clif_thread_prefix(&t, 3, false, true, buf, sizeof buf) > 0);
	CHECK(strcmp(buf, "`- ") == 0);

	clif_thread_free(&t);
}

static void test_in_reply_to_and_subject_fallback(void)
{
	struct clif_thread_input in[] = {
		mk_in(0, "r1@ex", "", NULL, 0, "Re:   Release   Notes", 2000),
		mk_in(1, "orig@ex", "", NULL, 0, "Release Notes", 1000),
		mk_in(2, "r2@ex", "orig@ex", NULL, 0, "Different subject", 1500),
		mk_in(3, "fwd@ex", "", NULL, 0, "Fwd: Re[2]: release notes ", 3000),
	};
	struct clif_thread_tree t = { 0 };

	CHECK(clif_thread_build(in, 4, true, &t) == 0);
	CHECK(t.node_count == 4);
	/* orig@ex is preferred over Re: root; all 4 merge into one thread. */
	CHECK(t.nodes[0].msg_index == 1 && t.nodes[0].depth == 0 && t.nodes[0].descendant_count == 3);
	CHECK(t.nodes[1].msg_index == 2 && t.nodes[1].depth == 1);
	CHECK(t.nodes[2].msg_index == 0 && t.nodes[2].depth == 1);
	CHECK(t.nodes[3].msg_index == 3 && t.nodes[3].depth == 1);
	clif_thread_free(&t);

	/* With subject fallback disabled, only In-Reply-To links r2 -> orig. */
	CHECK(clif_thread_build(in, 4, false, &t) == 0);
	CHECK(t.node_count == 4);
	CHECK(t.nodes[0].msg_index == 1 && t.nodes[0].descendant_count == 1);
	CHECK(t.nodes[1].msg_index == 2 && t.nodes[1].depth == 1);
	CHECK(t.nodes[2].msg_index == 0 && t.nodes[2].depth == 0);
	CHECK(t.nodes[3].msg_index == 3 && t.nodes[3].depth == 0);
	clif_thread_free(&t);
}

static void test_cycles_and_broken_refs(void)
{
	/* Self-loop, 2-cycle, and 3-cycle. */
	struct clif_thread_input cyc[] = {
		mk_in(0, "self@ex", "self@ex", "self@ex\0", 1, "Self", 1000),
		mk_in(1, "x@ex", "y@ex", "y@ex\0", 1, "Two A", 2000),
		mk_in(2, "y@ex", "x@ex", "x@ex\0", 1, "Two B", 2100),
		mk_in(3, "c1@ex", "c3@ex", "c3@ex\0", 1, "Three 1", 3000),
		mk_in(4, "c2@ex", "c1@ex", "c1@ex\0", 1, "Three 2", 3100),
		mk_in(5, "c3@ex", "c2@ex", "c2@ex\0", 1, "Three 3", 3200),
	};
	struct clif_thread_tree t = { 0 };

	CHECK(clif_thread_build(cyc, 6, false, &t) == 0);
	CHECK(t.node_count == 6);
	CHECK(t.cycles_broken >= 3);
	/* Every message index 0..5 appears exactly once. */
	bool seen[6] = { false };
	for (size_t i = 0; i < t.node_count; i++) {
		CHECK(t.nodes[i].msg_index < 6);
		CHECK(!seen[t.nodes[i].msg_index]);
		seen[t.nodes[i].msg_index] = true;
	}
	clif_thread_free(&t);

	/* Broken references: two replies to a missing parent + missing middle. */
	static const char refs_mid[] = "top@ex\0missing-mid@ex\0";
	struct clif_thread_input brk[] = {
		mk_in(0, "sib1@ex", "gone@ex", "gone@ex\0", 1, "Orphan A", 1000),
		mk_in(1, "sib2@ex", "gone@ex", "gone@ex\0", 1, "Orphan B", 2000),
		mk_in(2, "top@ex", "", NULL, 0, "Top", 3000),
		mk_in(3, "leaf@ex", "missing-mid@ex", refs_mid, 2, "Leaf", 4000),
		mk_in(4, "top@ex", "", NULL, 0, "Duplicate ID", 5000),
	};
	CHECK(clif_thread_build(brk, 5, false, &t) == 0);
	CHECK(t.node_count == 5);
	CHECK(t.broken_refs == 2);
	/* sib1 promoted to root with sib2 as its child. */
	CHECK(t.nodes[0].msg_index == 0 && t.nodes[0].depth == 0 && t.nodes[0].descendant_count == 1);
	CHECK(t.nodes[1].msg_index == 1 && t.nodes[1].depth == 1);
	/* leaf spliced directly under top when missing-mid is pruned. */
	CHECK(t.nodes[2].msg_index == 2 && t.nodes[2].depth == 0 && t.nodes[2].descendant_count == 1);
	CHECK(t.nodes[3].msg_index == 3 && t.nodes[3].depth == 1);
	/* Duplicate Message-ID preserved as its own node. */
	CHECK(t.nodes[4].msg_index == 4 && t.nodes[4].depth == 0);
	clif_thread_free(&t);
}

static void test_deep_chain(void)
{
	enum { N = 256 };
	static char mids[N][32];
	struct clif_thread_input *in = calloc(N, sizeof *in);
	CHECK(in != NULL);
	for (size_t i = 0; i < N; i++) {
		snprintf(mids[i], sizeof mids[i], "m%zu@ex", i);
		in[i] = mk_in(i, mids[i], i > 0 ? mids[i - 1] : "",
		              NULL, 0, "Deep", (int64_t)(1000 + i));
	}
	struct clif_thread_tree t = { 0 };
	CHECK(clif_thread_build(in, N, false, &t) == 0);
	CHECK(t.node_count == N);
	CHECK(t.nodes[0].descendant_count == N - 1);
	CHECK(t.nodes[N - 1].depth == N - 1);

	/* Visual prefix is bounded to CLIF_THREAD_DEPTH_MAX levels. */
	char buf[128];
	size_t w = clif_thread_prefix(&t, N - 1, false, true, buf, sizeof buf);
	CHECK(w > 0 && w < sizeof buf);
	clif_thread_free(&t);
	free(in);
}

static void test_collapse_and_rescan_stability(void)
{
	const struct clif_message msgs1[] = {
		{ "100.M1.h:2,S", "Root" },
		{ "101.M2.h:2,S", "Child 1" },
		{ "102.M3.h:2,S", "Child 2" },
		{ "103.M4.h:2,S", "Solo" },
	};
	const struct clif_mailbox box1[] = {{ ".", "INBOX", msgs1, 4 }};
	const struct clif_account acc1[] = {{ "a", "A", box1, 1, NULL }};
	const struct clif_snapshot snap1 = { acc1, 1 };

	struct clif_thread_input in1[] = {
		mk_in(0, "r@ex", "", NULL, 0, "T", 1000),
		mk_in(1, "c1@ex", "r@ex", "r@ex\0", 1, "Re: T", 1100),
		mk_in(2, "c2@ex", "c1@ex", "r@ex\0c1@ex\0", 2, "Re: T", 1200),
		mk_in(3, "s@ex", "", NULL, 0, "Solo", 1300),
	};

	struct clif_state st = { 0 };
	struct clif_thread_tree t = { 0 };
	CHECK(clif_state_reconcile(&st, &snap1) == 0);
	CHECK(clif_thread_build(in1, 4, true, &t) == 0);
	CHECK(clif_thread_project(&t, &box1[0], &st, false) == 0);
	CHECK(t.visible_count == 4);

	/* Collapse root: 2 descendants hidden -> 2 visible rows (root + solo). */
	CHECK(clif_state_toggle_collapsed(&st, &snap1, "100.M1.h:2,S") == 0);
	CHECK(clif_thread_project(&t, &box1[0], &st, false) == 0);
	CHECK(t.visible_count == 2);
	CHECK(t.nodes[t.visible[0]].msg_index == 0);
	CHECK(t.nodes[t.visible[1]].msg_index == 3);

	/* Rescan: root's flags change (:2,S -> :2,FS) and a new message arrives. */
	const struct clif_message msgs2[] = {
		{ "100.M1.h:2,FS", "Root" },
		{ "101.M2.h:2,S", "Child 1" },
		{ "102.M3.h:2,S", "Child 2" },
		{ "103.M4.h:2,S", "Solo" },
		{ "104.M5.h", "New" },
	};
	const struct clif_mailbox box2[] = {{ ".", "INBOX", msgs2, 5 }};
	const struct clif_account acc2[] = {{ "a", "A", box2, 1, NULL }};
	const struct clif_snapshot snap2 = { acc2, 1 };
	struct clif_thread_input in2[] = {
		mk_in(0, "r@ex", "", NULL, 0, "T", 1000),
		mk_in(1, "c1@ex", "r@ex", "r@ex\0", 1, "Re: T", 1100),
		mk_in(2, "c2@ex", "c1@ex", "r@ex\0c1@ex\0", 2, "Re: T", 1200),
		mk_in(3, "s@ex", "", NULL, 0, "Solo", 1300),
		mk_in(4, "n@ex", "", NULL, 0, "New", 1400),
	};

	CHECK(clif_state_reconcile(&st, &snap2) == 0);
	CHECK(clif_thread_build(in2, 5, true, &t) == 0);
	CHECK(clif_thread_project(&t, &box2[0], &st, false) == 0);
	CHECK(t.visible_count == 3); /* collapsed root + solo + new */
	CHECK(clif_state_is_collapsed(&st, "100.M1.h:2,FS", false));

	/* With default_collapsed = true, the toggled root is now expanded! */
	CHECK(clif_thread_project(&t, &box2[0], &st, true) == 0);
	CHECK(t.visible_count == 5);

	clif_thread_free(&t);
	clif_state_free(&st);
}

static void write_file(const char *path, const char *content)
{
	FILE *f = fopen(path, "w");
	CHECK(f != NULL);
	if (f) {
		fputs(content, f);
		fclose(f);
	}
}

static void test_maildir_build(void)
{
	char dir[] = "/tmp/tam-clif-thread-XXXXXX";
	CHECK(mkdtemp(dir) != NULL);
	char p[300];
	snprintf(p, sizeof p, "%s/cur", dir); CHECK(mkdir(p, 0700) == 0);
	snprintf(p, sizeof p, "%s/new", dir); CHECK(mkdir(p, 0700) == 0);
	snprintf(p, sizeof p, "%s/tmp", dir); CHECK(mkdir(p, 0700) == 0);

	snprintf(p, sizeof p, "%s/cur/1700000100.M1.h:2,S", dir);
	write_file(p, "From: Alice <a@ex>\nSubject: Hello\n"
	              "Date: Tue, 14 Nov 2023 22:15:00 +0000\n"
	              "Message-ID: <root@ex>\n\nBody 1\n");
	snprintf(p, sizeof p, "%s/new/1700000200.M2.h", dir);
	write_file(p, "From: Bob <b@ex>\nSubject: Re: Hello\n"
	              "Date: Tue, 14 Nov 2023 22:20:00 +0000\n"
	              "Message-ID: <reply@ex>\n"
	              "References: <root@ex>\n\nBody 2\n");

	int fd = open(dir, CLIF_DIR_FLAGS);
	CHECK(fd >= 0);
	struct clif_maildir_list list = { 0 };
	CHECK(clif_maildir_scan(fd, 0, &list) == 0);
	CHECK(list.count == 2);

	struct clif_mailbox box = { ".", "INBOX", list.messages, list.count };
	struct clif_thread_tree t = { 0 };
	CHECK(clif_thread_build_maildir(fd, &box, true, &t) == 0);
	CHECK(t.node_count == 2);
	CHECK(t.nodes[0].depth == 0 && t.nodes[0].descendant_count == 1);
	CHECK(t.nodes[1].depth == 1 && t.nodes[1].is_last_sibling);

	clif_thread_free(&t);
	clif_maildir_list_free(&list);
	close(fd);

	snprintf(p, sizeof p, "%s/cur/1700000100.M1.h:2,S", dir); unlink(p);
	snprintf(p, sizeof p, "%s/new/1700000200.M2.h", dir); unlink(p);
	snprintf(p, sizeof p, "%s/cur", dir); rmdir(p);
	snprintf(p, sizeof p, "%s/new", dir); rmdir(p);
	snprintf(p, sizeof p, "%s/tmp", dir); rmdir(p);
	rmdir(dir);
}

int main(void)
{
	test_references_and_siblings();
	test_in_reply_to_and_subject_fallback();
	test_cycles_and_broken_refs();
	test_deep_chain();
	test_collapse_and_rescan_stability();
	test_maildir_build();
	if (failures != 0) {
		fprintf(stderr, "test_thread: %d failure(s)\n", failures);
		return 1;
	}
	puts("test_thread: JWZ threading, cycles, broken refs, collapse and "
	     "Maildir build passed");
	return 0;
}
