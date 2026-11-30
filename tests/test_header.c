/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "header.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <tam_uni.h>

static int failures;

#define CHECK(cond) do { \
	if (!(cond)) { \
		fprintf(stderr, "%s:%d: CHECK failed: %s\n", \
		        __FILE__, __LINE__, #cond); \
		failures++; \
	} \
} while (0)

#define FFFD "\xef\xbf\xbd"

static struct clif_header *h;

/* Parse a header section given as text (without the blank line). */
static void parse_len(const char *text, size_t len, unsigned raw_flags)
{
	char *copy = malloc(len + 1);
	CHECK(copy != NULL);
	if (!copy)
		exit(1);
	memcpy(copy, text, len);
	copy[len] = '\0';
	struct clif_raw raw = { .bytes = copy, .len = len, .flags = raw_flags };
	clif_header_parse(&raw, h);
	free(copy);
}

static void parse(const char *text)
{
	parse_len(text, strlen(text), 0);
}

static bool valid_strings(void)
{
	const char *s[] = { h->subject, h->from.name, h->from.addr };
	for (size_t i = 0; i < 3; i++)
		if (!tam_utf8_valid(s[i], strlen(s[i])))
			return false;
	return true;
}

static void test_plain(void)
{
	parse("From: \"Doe, Jane\" <jane@example.org>\n"
	      "To: a@example.org, B <b@example.org>\n"
	      "Cc: c@example.org (Carol C)\n"
	      "Subject: =?utf-8?q?R=C3=A9sum=C3=A9?= attached\n"
	      "Date: Mon, 30 Nov 2026 09:15:00 +0100\n"
	      "Message-ID: <one@example.org>\n"
	      "In-Reply-To: <zero@example.org>\n"
	      "References: <root@example.org>\n <zero@example.org>\n");
	CHECK(h->problems == 0);
	CHECK(h->has_from && strcmp(h->from.name, "Doe, Jane") == 0);
	CHECK(strcmp(h->from.addr, "jane@example.org") == 0);
	CHECK(h->to.count == 2 && h->to.dropped == 0);
	CHECK(strcmp(h->to.items[0].name, "") == 0);
	CHECK(strcmp(h->to.items[0].addr, "a@example.org") == 0);
	CHECK(strcmp(h->to.items[1].name, "B") == 0);
	CHECK(h->cc.count == 1 && strcmp(h->cc.items[0].name, "Carol C") == 0);
	CHECK(strcmp(h->cc.items[0].addr, "c@example.org") == 0);
	CHECK(strcmp(h->subject, "R\xc3\xa9sum\xc3\xa9 attached") == 0);
	/* 2026-11-30T08:15:00Z */
	CHECK(h->has_date && h->date.sec == 1796026500 && h->date_offset == 3600);
	CHECK(strcmp(h->message_id, "one@example.org") == 0);
	CHECK(strcmp(h->in_reply_to, "zero@example.org") == 0);
	CHECK(h->ref_count == 2);
	CHECK(strcmp(h->references, "root@example.org") == 0);
	CHECK(strcmp(h->references + strlen(h->references) + 1,
	             "zero@example.org") == 0);

	/* Absent fields are empty and not problems. */
	parse("X-Other: yes\n");
	CHECK(h->problems == 0 && !h->has_from && !h->has_date);
	CHECK(h->subject[0] == '\0' && h->to.count == 0 && h->ref_count == 0);
	CHECK(h->message_id[0] == '\0' && h->in_reply_to[0] == '\0');
}

static void test_addresses(void)
{
	struct clif_addr_list list;
	unsigned p;

#define ADDR(s) clif_addr_parse(s, strlen(s), &list, CLIF_HDR_BAD_TO)

	/* Groups, empty elements, routes, comments around dots. */
	p = ADDR("undisclosed-recipients:;");
	CHECK(p == 0 && list.count == 0);
	p = ADDR("Team: a@x.org, \"B\" <b@x.org>;, c@x.org");
	CHECK(p == 0 && list.count == 3);
	CHECK(strcmp(list.items[1].name, "B") == 0);
	CHECK(strcmp(list.items[2].addr, "c@x.org") == 0);
	p = ADDR(", , a@x.org,,");
	CHECK(p == 0 && list.count == 1);
	p = ADDR("Old <@relay.org,@hop.org:user@x.org>");
	CHECK(p == 0 && strcmp(list.items[0].addr, "user@x.org") == 0);
	p = ADDR("user (the (nested) user) @ x . org");
	CHECK(p == 0 && strcmp(list.items[0].addr, "user@x.org") == 0);
	CHECK(strcmp(list.items[0].name, "the (nested) user") == 0);
	p = ADDR("\"quoted, \\\"name\\\"\" <q@x.org>");
	CHECK(p == 0 && strcmp(list.items[0].name, "quoted, \"name\"") == 0);
	p = ADDR("\"odd local\"@x.org");
	CHECK(p == 0 && strcmp(list.items[0].addr, "\"odd local\"@x.org") == 0);
	/* Encoded words in names, adjacent ones joined. */
	p = ADDR("=?utf-8?q?J=C3=B6rg?= =?utf-8?q?_M?= <j@x.org>");
	CHECK(p == 0 && strcmp(list.items[0].name, "J\xc3\xb6rg M") == 0);
	/* Encoded words are not decoded in addresses. */
	p = ADDR("<=?utf-8?q?x?=@x.org>");
	CHECK(strcmp(list.items[0].addr, "=?utf-8?q?x?=@x.org") == 0);

	/* Malformed: noted, never fatal, still bounded. */
	p = ADDR("\"unterminated <a@x.org>");
	CHECK((p & CLIF_HDR_BAD_TO) && list.count == 1);
	p = ADDR("Name (unterminated <a@x.org>");
	CHECK(p & CLIF_HDR_BAD_TO);
	p = ADDR("Name <a@x.org");
	CHECK((p & CLIF_HDR_BAD_TO) && strcmp(list.items[0].addr, "a@x.org") == 0);
	p = ADDR("Just A Name");
	CHECK((p & CLIF_HDR_BAD_TO) && list.count == 1);
	CHECK(strcmp(list.items[0].name, "Just A Name") == 0);
	CHECK(list.items[0].addr[0] == '\0');
	p = ADDR("((((((((((deep)))))))))) a@x.org");
	CHECK((p & CLIF_HDR_BAD_TO) && strcmp(list.items[0].addr, "a@x.org") == 0);
	p = ADDR("Bell\x07 <a@x.org>");
	CHECK((p & CLIF_HDR_REPLACED) && strcmp(list.items[0].name, "Bell" FFFD) == 0);

	/* More than the list holds. */
	char many[40 * 12 + 1];
	size_t at = 0;
	for (int i = 0; i < 40; i++)
		at += (size_t)sprintf(many + at, "u%02d@x.org, ", i);
	p = ADDR(many);
	CHECK(list.count == CLIF_ADDR_LIST_MAX && list.dropped == 8);
	CHECK(p & CLIF_HDR_CUT);
	CHECK(strcmp(list.items[31].addr, "u31@x.org") == 0);

	/* Long names and addresses are cut, never overrun. */
	char longname[700];
	memset(longname, 'n', 600);
	strcpy(longname + 600, " <a@x.org>");
	p = ADDR(longname);
	CHECK((p & CLIF_HDR_CUT) && strlen(list.items[0].name) == CLIF_NAME_MAX - 1);
	char longaddr[700];
	memset(longaddr, 'a', 600);
	strcpy(longaddr + 600, "@x.org");
	p = ADDR(longaddr);
	CHECK((p & CLIF_HDR_CUT) && strlen(list.items[0].addr) == CLIF_ADDR_MAX - 1);
#undef ADDR
}

static int64_t date_of(const char *s, int *offset)
{
	tam_instant_t t = { -1, 0 };
	errno = 0;
	if (clif_date_parse(s, strlen(s), &t, offset) < 0)
		return errno == EINVAL ? -1 : -2;
	return t.sec;
}

static void test_dates(void)
{
	int off = 99;

	CHECK(date_of("Thu, 01 Jan 1970 00:00:00 +0000", &off) == 0 && off == 0);
	CHECK(date_of("1 Jan 1970 01:00 +0100", &off) == 0 && off == 3600);
	CHECK(date_of("Thu, 1 Jan 1970 00:00:00 -0130", &off) == 5400);
	CHECK(off == -5400);
	/* Obsolete forms: comments, two- and three-digit years, named zones. */
	CHECK(date_of("Thu (a comment), 1 Jan 70 00:00:00 GMT", &off) == 0);
	CHECK(date_of("1 Jan 00 00:00:00 +0000", &off) == 946684800);
	CHECK(date_of("1 Jan 100 00:00:00 +0000", &off) == 946684800);
	CHECK(date_of("1 Jan 1970 00:00:00 EST", &off) == 5 * 3600 && off == -18000);
	CHECK(date_of("1 Jan 1970 00:00:00 PDT", &off) == 7 * 3600);
	CHECK(date_of("1 Jan 1970 00:00:00 J", &off) == 0 && off == 0);
	CHECK(date_of("1 Jan 1970 00:00:00 +0000 (UTC)", &off) == 0);
	CHECK(date_of("Thursday, 1 January 1970 00:00:00 +0000", &off) == 0);
	CHECK(date_of("1 Jan 1970 00:00:00", &off) == 0);
	CHECK(date_of("31 Dec 1998 23:59:60 +0000", &off) == 915148799);
	CHECK(date_of("1 Jan 1970 1:2:3 +0000", &off) == 3723);

	/* Refused, with the outputs untouched. */
	off = 99;
	CHECK(date_of("30 Feb 2026 10:00:00 +0000", &off) == -1 && off == 99);
	CHECK(date_of("1 Foo 2026 10:00:00 +0000", &off) == -1);
	CHECK(date_of("1 Jan 2026 25:00:00 +0000", &off) == -1);
	CHECK(date_of("1 Jan 2026 10:61:00 +0000", &off) == -1);
	CHECK(date_of("1 Jan 2026 10:00:00 +9999", &off) == -1);
	CHECK(date_of("1 Jan 2026 10:00:00 +2400", &off) == -1);
	CHECK(date_of("1 Jan 2026 10:00:00 GMT+1", &off) == -1);
	CHECK(date_of("1 Jan 20266 10:00:00 +0000", &off) == -1);
	CHECK(date_of("Jan 1 2026 10:00:00 +0000", &off) == -1);
	CHECK(date_of("1 Jan 2026", &off) == -1);
	CHECK(date_of("1 Jan 2026 10:00: +0000", &off) == -1);
	CHECK(date_of("1 Jan 2026 (unterminated 10:00:00 +0000", &off) == -1);
	CHECK(date_of("", &off) == -1 && off == 99);
}

static void test_ids(void)
{
	parse("Message-ID: (comment) <a@x.org> (more)\n");
	CHECK(h->problems == 0 && strcmp(h->message_id, "a@x.org") == 0);
	parse("Message-ID: <a b@x.org>\n");
	CHECK((h->problems & CLIF_HDR_BAD_MESSAGE_ID) && h->message_id[0] == '\0');
	parse("Message-ID: a@x.org\n");
	CHECK((h->problems & CLIF_HDR_BAD_MESSAGE_ID) && h->message_id[0] == '\0');
	parse("Message-ID: <a@x.org> <b@x.org>\n");
	CHECK(h->problems & CLIF_HDR_BAD_MESSAGE_ID);
	parse("Message-ID: <>\n");
	CHECK(h->problems & CLIF_HDR_BAD_MESSAGE_ID);
	parse("Message-ID: <\xc3\xa9@x.org>\n");
	CHECK(h->problems & CLIF_HDR_BAD_MESSAGE_ID);

	/* In-Reply-To: obsolete phrases around the ID are passed over. */
	parse("In-Reply-To: Your message of Monday <p@x.org> \"(quoted <q@x>)\"\n");
	CHECK(h->problems == 0 && strcmp(h->in_reply_to, "p@x.org") == 0);
	parse("In-Reply-To: <bad id> <good@x.org>\n");
	CHECK((h->problems & CLIF_HDR_BAD_IN_REPLY_TO) &&
	      strcmp(h->in_reply_to, "good@x.org") == 0);
	parse("In-Reply-To: no id here\n");
	CHECK((h->problems & CLIF_HDR_BAD_IN_REPLY_TO) && h->in_reply_to[0] == '\0');

	/* References over 998 bytes fold over many lines and all fit. */
	char *buf = malloc(64 * 1024);
	CHECK(buf != NULL);
	if (!buf)
		return;
	size_t at = (size_t)sprintf(buf, "References:");
	for (int i = 0; i < 60; i++)
		at += (size_t)sprintf(buf + at, "\n <ref%03d@example.org>", i);
	buf[at++] = '\n';
	parse_len(buf, at, 0);
	CHECK(h->problems == 0 && h->ref_count == 60);

	/* More than CLIF_REFS_MAX: the root and the newest are kept, in order. */
	at = (size_t)sprintf(buf, "References:");
	for (int i = 0; i < 400; i++)
		at += (size_t)sprintf(buf + at, "\n <ref%03d@example.org>", i);
	buf[at++] = '\n';
	parse_len(buf, at, 0);
	CHECK((h->problems & CLIF_HDR_CUT) && h->ref_count > 100);
	CHECK(h->ref_count < 400);
	CHECK(strcmp(h->references, "ref000@example.org") == 0);
	const char *last = h->references, *second = h->references +
		strlen(h->references) + 1;
	for (size_t i = 1; i < h->ref_count; i++)
		last += strlen(last) + 1;
	CHECK(strcmp(last, "ref399@example.org") == 0);
	char want[32];
	snprintf(want, sizeof want, "ref%03zu@example.org", 400 - (h->ref_count - 1));
	CHECK(strcmp(second, want) == 0);

	/* Over CLIF_UNFOLDED_MAX: refused as a whole, other fields unharmed. */
	at = (size_t)sprintf(buf, "Subject: still here\nReferences:");
	for (int i = 0; i < 900; i++)
		at += (size_t)sprintf(buf + at, "\n <ref%03d@example.org>", i);
	at += (size_t)sprintf(buf + at, "\nMessage-ID: <m@x.org>\n");
	parse_len(buf, at, 0);
	CHECK((h->problems & CLIF_HDR_BAD_REFERENCES) && h->ref_count == 0);
	CHECK(strcmp(h->subject, "still here") == 0);
	CHECK(strcmp(h->message_id, "m@x.org") == 0);
	free(buf);
}

static void test_isolation(void)
{
	/* Injected CR, NUL and controls spoil only their own field. */
	static const char nul[] = "Subject: a\0b\nFrom: f@x.org\n";
	parse_len(nul, sizeof nul - 1, CLIF_RAW_HAS_NUL);
	CHECK((h->problems & CLIF_HDR_BAD_SUBJECT) && h->subject[0] == '\0');
	CHECK(h->has_from && strcmp(h->from.addr, "f@x.org") == 0);

	parse("Subject: x\rBcc: evil@x.org\nTo: t@x.org\n");
	CHECK((h->problems & CLIF_HDR_BAD_SUBJECT) && h->to.count == 1);
	parse("Subject: \033[2Jclear\nDate: 1 Jan 1970 00:00:00 +0000\n");
	CHECK((h->problems & CLIF_HDR_BAD_SUBJECT) && h->has_date);

	/* Raw 8-bit text, a decoded escape and an unknown charset. */
	parse("Subject: caf\xe9 =?utf-8?q?=1B]0;x=07?= =?x-mac?q?y?=\n"
	      "From: =?utf-8?b?4oCuZXZpbA==?= <e@x.org>\n");
	CHECK(strcmp(h->subject, "caf" FFFD " " FFFD "]0;x" FFFD " =?x-mac?q?y?=") == 0);
	CHECK(strcmp(h->from.name, FFFD "evil") == 0);
	CHECK((h->problems & CLIF_HDR_REPLACED) && (h->problems & CLIF_HDR_UNDECODED));
	CHECK(valid_strings());

	/* A long subject is cut on a character boundary. */
	char *buf = malloc(4096);
	CHECK(buf != NULL);
	if (!buf)
		return;
	strcpy(buf, "Subject: ");
	for (int i = 0; i < 600; i++)
		strcat(buf, "\xc3\xa9");
	strcat(buf, "\n");
	parse(buf);
	CHECK((h->problems & CLIF_HDR_CUT) && valid_strings());
	CHECK(strlen(h->subject) == CLIF_TEXT_MAX - 2);
	free(buf);

	/* Repeated fields: the first wins, as in clif_raw_field. */
	parse("From: one@x.org\nFrom: two@x.org\n");
	CHECK(strcmp(h->from.addr, "one@x.org") == 0);
	/* Several authors: the first is kept. */
	parse("From: one@x.org, two@x.org\n");
	CHECK(h->problems == 0 && strcmp(h->from.addr, "one@x.org") == 0);
	parse("From: undisclosed:;\n");
	CHECK(!h->has_from);
}

int main(void)
{
	h = malloc(sizeof *h);
	if (!h) {
		perror("malloc");
		return 1;
	}
	test_plain();
	test_addresses();
	test_dates();
	test_ids();
	test_isolation();
	free(h);
	if (failures != 0) {
		fprintf(stderr, "test_header: %d failure(s)\n", failures);
		return 1;
	}
	printf("test_header: addresses, dates, IDs and adversarial headers passed\n");
	return 0;
}
