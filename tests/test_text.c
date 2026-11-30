/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "text.h"

#include <stdio.h>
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

static unsigned flags;
static char out[256];

static const char *dec(const char *in)
{
	flags = 0;
	clif_text_decode(in, strlen(in), out, sizeof out, &flags);
	CHECK(tam_utf8_valid(out, strlen(out)));
	return out;
}

static void test_words(void)
{
	CHECK(strcmp(dec("plain text"), "plain text") == 0 && flags == 0);
	CHECK(strcmp(dec("=?UTF-8?B?Q2Fmw6k=?="), "Caf\xc3\xa9") == 0);
	CHECK(flags == 0);
	CHECK(strcmp(dec("=?utf-8?q?caf=C3=A9_au_lait?="),
	             "caf\xc3\xa9 au lait") == 0);
	CHECK(strcmp(dec("=?ISO-8859-1?Q?Gr=FC=DFe?="), "Gr\xc3\xbc\xc3\x9f" "e") == 0);
	/* Windows-1252 0x80 is the euro sign; ISO-8859-1 is read the same way. */
	CHECK(strcmp(dec("=?windows-1252?Q?=80_5?="), "\xe2\x82\xac 5") == 0);
	CHECK(strcmp(dec("=?iso-8859-1?q?=93quoted=94?="),
	             "\xe2\x80\x9cquoted\xe2\x80\x9d") == 0);
	/* RFC 2231 language suffix. */
	CHECK(strcmp(dec("=?utf-8*en?q?hi?="), "hi") == 0);
	/* Adjacent words join; white space between a word and text stays. */
	CHECK(strcmp(dec("=?utf-8?q?a?= =?utf-8?q?b?=\t =?utf-8?q?c?="), "abc") == 0);
	CHECK(strcmp(dec("Re: =?utf-8?q?x?= and =?utf-8?q?y?= end"),
	             "Re: x and y end") == 0);
	/* A character split between two words is put back together. */
	CHECK(strcmp(dec("=?utf-8?q?=C3?= =?utf-8?q?=A9?="), "\xc3\xa9") == 0);
	CHECK(flags == 0);
	/* An encoded space is kept. */
	CHECK(strcmp(dec("=?utf-8?q?a_?= =?utf-8?q?b?="), "a b") == 0);
}

static void test_left_alone(void)
{
	CHECK(strcmp(dec("=?koi8-r?B?8NLJ18XU?="), "=?koi8-r?B?8NLJ18XU?=") == 0);
	CHECK(flags & CLIF_TEXT_UNDECODED);
	CHECK(strcmp(dec("=?utf-8?B?not*base64?="), "=?utf-8?B?not*base64?=") == 0);
	CHECK(flags & CLIF_TEXT_UNDECODED);
	CHECK(strcmp(dec("=?utf-8?Q?bad=ZZhex?="), "=?utf-8?Q?bad=ZZhex?=") == 0);
	CHECK(flags & CLIF_TEXT_UNDECODED);
	CHECK(strcmp(dec("=?utf-8?Q?no end"), "=?utf-8?Q?no end") == 0);
	CHECK(strcmp(dec("=?utf-8?X?abc?="), "=?utf-8?X?abc?=") == 0);
	CHECK(strcmp(dec("a =? b ?= c"), "a =? b ?= c") == 0);
	/* Unknown words do not swallow the white space around them. */
	CHECK(strcmp(dec("=?utf-8?q?a?= =?x-unknown?q?b?="),
	             "a =?x-unknown?q?b?=") == 0);

	/* An oversized word is left as it stands. */
	static char big[2200];
	strcpy(big, "=?utf-8?q?");
	memset(big + 10, 'x', 2000);
	strcpy(big + 2010, "?=");
	char wide[2400];
	flags = 0;
	clif_text_decode(big, strlen(big), wide, sizeof wide, &flags);
	CHECK(strcmp(wide, big) == 0 && (flags & CLIF_TEXT_UNDECODED));

	/* clif_text_plain decodes nothing. */
	flags = 0;
	clif_text_plain("=?utf-8?q?a?=", 13, out, sizeof out, &flags);
	CHECK(strcmp(out, "=?utf-8?q?a?=") == 0 && flags == 0);
}

static void test_unsafe(void)
{
	/* Escapes hidden in encoded words are caught after decoding. */
	CHECK(strcmp(dec("=?utf-8?q?=1B[2J?="), FFFD "[2J") == 0);
	CHECK(flags & CLIF_TEXT_REPLACED);
	CHECK(strcmp(dec("=?utf-8?B?G10yOwo=?="), FFFD "]2;" FFFD) == 0);
	CHECK(strcmp(dec("=?utf-8?q?a=0D=0Ab=00c?="), "a" FFFD FFFD "b" FFFD "c") == 0);
	/* C1 CSI, in UTF-8 and through Latin-1. */
	CHECK(strcmp(dec("=?utf-8?q?=C2=9B31m?="), FFFD "31m") == 0);
	CHECK(strcmp(dec("=?iso-8859-1?q?=9B31m?="), "\xe2\x80\xba" "31m") == 0);
	CHECK(strcmp(dec("=?windows-1252?q?=81?="), FFFD) == 0);
	/* Bidi override and isolate. */
	CHECK(strcmp(dec("a\xe2\x80\xae" "b\xe2\x81\xa6" "c"), "a" FFFD "b" FFFD "c") == 0);
	CHECK(strcmp(dec("tab\there"), "tab here") == 0);
	CHECK(strcmp(dec("del\x7f"), "del" FFFD) == 0);
	/* Invalid raw bytes; a real U+FFFD is not counted as a replacement. */
	CHECK(strcmp(dec("bad\xff\xc3"), "bad" FFFD FFFD) == 0);
	CHECK(flags & CLIF_TEXT_REPLACED);
	CHECK(strcmp(dec("ok" FFFD), "ok" FFFD) == 0 && flags == 0);
	CHECK(strcmp(dec("\xe2\x82\xac"), "\xe2\x82\xac") == 0 && flags == 0);
}

static void test_truncation(void)
{
	char small[6];

	flags = 0;
	size_t n = clif_text_decode("ab\xc3\xa9\xc3\xa9", 6, small, sizeof small,
	                            &flags);
	/* Five bytes of room: "ab", one e-acute, and not half of the next. */
	CHECK(n == 4 && strcmp(small, "ab\xc3\xa9") == 0);
	CHECK(flags & CLIF_TEXT_TRUNCATED);

	flags = 0;
	n = clif_text_decode("=?utf-8?q?abcdef?=", 18, small, sizeof small, &flags);
	CHECK(n == 5 && strcmp(small, "abcde") == 0 && (flags & CLIF_TEXT_TRUNCATED));

	char one[1];
	CHECK(clif_text_decode("abc", 3, one, sizeof one, NULL) == 0 && one[0] == '\0');
	CHECK(clif_text_decode("", 0, small, sizeof small, NULL) == 0 && small[0] == '\0');
}

int main(void)
{
	test_words();
	test_left_alone();
	test_unsafe();
	test_truncation();
	if (failures != 0) {
		fprintf(stderr, "test_text: %d failure(s)\n", failures);
		return 1;
	}
	printf("test_text: encoded words, charsets, unsafe text and bounds passed\n");
	return 0;
}
