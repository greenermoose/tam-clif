/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Checks the made-up mail server in tests/mail-server. */
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <tam.h>
#include <unistd.h>

#define SECRET "made-up-password"
#define LOGIN  "a LOGIN you@example.org " SECRET "\r\n"
#define OPEN   LOGIN "s SELECT INBOX\r\n"
#define DEADLINE_MS 4000

static int failures;
static char server[4096], root[64], log_path[128];

#define CHECK(cond) do { \
	if (!(cond)) { \
		fprintf(stderr, "%s:%d: CHECK failed: %s\n", \
		        __FILE__, __LINE__, #cond); \
		failures++; \
	} \
} while (0)

#define HAS(text, part) check_has(text, part, true, __LINE__)
#define LACKS(text, part) check_has(text, part, false, __LINE__)

static void check_has(const char *text, const char *part, bool want, int line)
{
	if (text != NULL && (strstr(text, part) != NULL) == want)
		return;
	fprintf(stderr, "%s:%d: %s \"%s\" in:\n%s\n", __FILE__, line,
	        want ? "no" : "unwanted", part, text ? text : "(nothing)");
	failures++;
}

/* ---- the store ---- */

static void path_of(char out[256], const char *rel)
{
	snprintf(out, 256, "%s/%s", root, rel);
}

static void put(const char *rel, const char *text)
{
	char path[256];
	path_of(path, rel);
	CHECK(tam_fs_write_atomic(path, text, strlen(text), 0, 0600) == 0);
}

static bool there(const char *rel)
{
	char path[256];
	path_of(path, rel);
	return access(path, F_OK) == 0;
}

static char *get(const char *rel)
{
	char path[256];
	path_of(path, rel);
	return tam_fs_read(path, 0, NULL);
}

static int clear(void)
{
	int tmp = open("/tmp", O_RDONLY | O_DIRECTORY | O_CLOEXEC);
	int rc = tam_fs_remove_tree(tmp, root + strlen("/tmp/"));
	close(tmp);
	return rc;
}

/* A new store with three messages in INBOX and an empty Work/Old. */
static void fresh(void)
{
	char path[256];
	CHECK(clear() == 0);
	path_of(path, "imap/INBOX");
	CHECK(tam_fs_mkdir_p(path, 0700));
	path_of(path, "imap/Work/Old");
	CHECK(tam_fs_mkdir_p(path, 0700));
	put("imap/INBOX/1.eml", "From: one@example.org\nSubject: first\n"
	    " folded\nX-Subject: no\n\nBody one\n");
	put("imap/INBOX/2.eml", "From: two@example.org\nSubject: second\n"
	    "\nBody two\n");
	put("imap/INBOX/3.eml", "Subject: third\n\nBody three\n");
}

/* ---- one connection over pipes, all input at once ---- */

static char *talk_bytes(const char *proto, const char *opt, const char *value,
                        const char *input, size_t len)
{
	const char *argv[9] = { server, "--stdio", proto, "--log", log_path,
	                        root, opt, value, NULL };
	tam_exec_opts_t o = { .timeout_ms = DEADLINE_MS, .input = input,
	                      .input_len = len };
	tam_exec_result_t r = tam_exec_opts(argv, &o);
	if (r.exit_code != 0) {
		fprintf(stderr, "mail-server ended with %d: %s\n", r.exit_code,
		        r.stderr_buf ? r.stderr_buf : "");
		failures++;
	}
	char *out = r.stdout_buf;
	r.stdout_buf = NULL;
	tam_exec_result_free(&r);
	return out;
}

static char *talk(const char *proto, const char *opt, const char *value,
                  const char *input)
{
	return talk_bytes(proto, opt, value, input, strlen(input));
}

static char *imap(const char *input)
{
	return talk("imap", NULL, NULL, input);
}

static char *b64(const char *data, size_t len)
{
	char *out = malloc(tam_b64_encoded_len(len) + 1);
	if (out == NULL)
		abort();
	tam_b64_encode(data, len, out);
	return out;
}

/* ---- IMAP ---- */

static void test_sign_in(void)
{
	char *plain = b64("\0you@example.org\0" SECRET, 17 + strlen(SECRET));
	char *wrong = b64("\0you@example.org\0nope", 21);
	const char *t = "user=you@example.org\1auth=Bearer " SECRET "\1\1";
	const char *u = "user=you@example.org\1auth=Bearer old\1\1";
	char *token = b64(t, strlen(t)), *old = b64(u, strlen(u));
	char in[2048];

	fresh();
	char *out = imap("a LOGIN you@example.org nope\r\n"
	                 "b SELECT INBOX\r\n"
	                 "c LOGIN \"you@example.org\" {16}\r\n" SECRET "\r\n"
	                 "d LOGIN again again\r\n"
	                 "e LOGOUT\r\n");
	HAS(out, "a NO [AUTHENTICATIONFAILED]");
	HAS(out, "b BAD");
	HAS(out, "+ go on");
	HAS(out, "c OK [CAPABILITY IMAP4rev1");
	HAS(out, "d BAD");
	HAS(out, "* BYE");
	HAS(out, "e OK");
	free(out);

	snprintf(in, sizeof in, "a AUTHENTICATE PLAIN %s\r\n"
	         "b AUTHENTICATE PLAIN\r\n%s\r\n", wrong, plain);
	out = imap(in);
	HAS(out, "a NO");
	HAS(out, "b OK");
	free(out);

	/* A refused token is explained, then the client sends an empty line. */
	snprintf(in, sizeof in, "a AUTHENTICATE XOAUTH2 %s\r\n\r\n"
	         "b AUTHENTICATE XOAUTH2 %s\r\n", old, token);
	out = imap(in);
	HAS(out, "+ eyJzdGF0dXMi");
	HAS(out, "a NO");
	HAS(out, "b OK");
	free(out);

	out = talk("imap", "--hide", "AUTH=PLAIN",
	           "a CAPABILITY\r\nb AUTHENTICATE PLAIN\r\n");
	LACKS(out, "AUTH=PLAIN");
	HAS(out, "b NO");
	free(out);

	/* Secrets sent at the wrong time stay out of the log too. */
	snprintf(in, sizeof in, SECRET "\r\n%s\r\na " SECRET "\r\n"
	         "b LOGIN " SECRET "\r\n", plain);
	free(imap(in));
	snprintf(in, sizeof in, "%s\r\nAUTH LOGIN %s\r\n%s\r\nAUTH PLAIN %s\r\n",
	         SECRET, plain, token, plain);
	free(talk("smtp", NULL, NULL, in));
	char *log = get("log");
	HAS(log, "auth LOGIN you@example.org ***");
	HAS(log, "auth AUTHENTICATE PLAIN ***");
	HAS(log, "auth AUTH PLAIN ***");
	LACKS(log, SECRET);
	LACKS(log, plain);
	LACKS(log, token);
	LACKS(log, "nope");
	free(log);

	put("accounts", "me first\nyou@example.org second\n");
	out = imap("a LOGIN me second\r\nb LOGIN you@example.org second\r\n");
	HAS(out, "a NO");
	HAS(out, "b OK");
	free(out);
	free(plain);
	free(wrong);
	free(token);
	free(old);
}

static void test_mailboxes(void)
{
	fresh();
	put("imap/Work/noselect", "");
	char *out = imap(LOGIN
		"b LIST \"\" \"*\"\r\n"
		"c LIST \"\" %\r\n"
		"d LIST \"\" \"\"\r\n"
		"e LSUB Work/ O*d\r\n"
		"f SELECT Work\r\n"
		"g STATUS inbox (MESSAGES UIDNEXT UIDVALIDITY UNSEEN)\r\n"
		"h NAMESPACE\r\n"
		"i CREATE New\r\n"
		"j CREATE New\r\n"
		"k SELECT New\r\n"
		"l DELETE New\r\n"
		"m CREATE New\r\n"
		"n SELECT New\r\n"
		"o DELETE INBOX\r\n");
	HAS(out, "* LIST () \"/\" \"INBOX\"");
	HAS(out, "* LIST (\\Noselect) \"/\" \"Work\"");
	HAS(out, "* LIST () \"/\" \"Work/Old\"\r\nb OK");
	HAS(out, "\"Work\"\r\nc OK");
	HAS(out, "* LIST (\\Noselect) \"/\" \"\"");
	HAS(out, "* LSUB () \"/\" \"Work/Old\"\r\ne OK");
	HAS(out, "f NO");
	HAS(out, "* STATUS \"INBOX\" (MESSAGES 3 UIDNEXT 4 UIDVALIDITY 1 "
	    "UNSEEN 3)");
	HAS(out, "* NAMESPACE ((\"\" \"/\")) NIL NIL");
	HAS(out, "i OK");
	HAS(out, "j NO");
	HAS(out, "[UIDVALIDITY 1000]");
	HAS(out, "[UIDVALIDITY 1001]");
	HAS(out, "o NO");
	free(out);

	/* No name leaves the store. */
	out = imap(LOGIN "b CREATE ../out\r\nc CREATE a/../../out\r\n"
	           "d CREATE /tmp/out\r\ne CREATE \"\"\r\nf SELECT ..\r\n"
	           "g DELETE a/..\r\nh APPEND ../out {2+}\r\nhi\r\n"
	           "i CREATE x.eml\r\nj CREATE {3+}\r\na\001b\r\n");
	for (char tag = 'b'; tag <= 'j'; tag++) {
		char want[8];
		snprintf(want, sizeof want, "\n%c NO", tag);
		HAS(out, want);
	}
	CHECK(!there("out") && !there("../out") && there("imap/INBOX/1.eml"));
	free(out);
}

static void test_fetch(void)
{
	fresh();
	char *out = imap(OPEN
		"b UID FETCH 1 (UID FLAGS RFC822.SIZE BODY.PEEK[])\r\n"
		"c FETCH 1 BODY.PEEK[HEADER.FIELDS (SUBJECT DATE)]\r\n"
		"d FETCH 2:* (BODY.PEEK[TEXT]<5.3>)\r\n"
		"e UID FETCH 9:* UID\r\n"
		"f FETCH 1 FLAGS\r\n");
	HAS(out, "* 3 EXISTS");
	HAS(out, "[UIDNEXT 4]");
	HAS(out, "* 1 FETCH (UID 1 FLAGS () RFC822.SIZE 75 BODY[] {75}\r\n"
	    "From: one@example.org\r\nSubject: first\r\n folded\r\n"
	    "X-Subject: no\r\n\r\nBody one\r\n)\r\nb OK");
	HAS(out, "BODY[HEADER.FIELDS (SUBJECT DATE)] {27}\r\n"
	    "Subject: first\r\n folded\r\n\r\n)\r\nc OK");
	HAS(out, "* 2 FETCH (UID 2 BODY[TEXT]<5> {3}\r\ntwo)");
	HAS(out, "* 3 FETCH (UID 3 BODY[TEXT]<5> {3}\r\nthr)");
	HAS(out, "* 3 FETCH (UID 3)\r\ne OK");
	HAS(out, "* 1 FETCH (UID 1 FLAGS ())\r\nf OK");
	free(out);
	char *log = get("log");
	LACKS(log, " change ");
	free(log);

	/* Without PEEK a fetch marks the message read, so it is a change. */
	out = imap(LOGIN "b EXAMINE INBOX\r\nc FETCH 1 BODY[]\r\n"
	           "d SELECT INBOX\r\ne FETCH 1 BODY[TEXT]\r\n");
	HAS(out, "Body one\r\n)\r\nc OK");
	HAS(out, "Body one\r\n FLAGS (\\Seen))\r\ne OK");
	free(out);
	log = get("log");
	HAS(log, "read FETCH 1 BODY[]");
	HAS(log, "change FETCH 1 BODY[TEXT]");
	free(log);
}

static void test_changes(void)
{
	fresh();
	char *out = imap(OPEN
		"b UID STORE 1 +FLAGS (\\Seen \\Flagged $Odd)\r\n"
		"c STORE 1 -FLAGS.SILENT (\\Seen)\r\n"
		"d FETCH 1 FLAGS\r\n"
		"e UID COPY 1:2 Work/Old\r\n"
		"f UID MOVE 3 Work/Old\r\n"
		"g COPY 1 Missing\r\n"
		"h APPEND INBOX (\\Seen) \" 7-Jul-2026 02:44:25 -0700\" {10+}\r\n"
		"X: y\r\n\r\nhi\r\n"
		"i FETCH 3 (INTERNALDATE FLAGS)\r\n"
		"j STORE 1:2 FLAGS (\\Deleted)\r\n"
		"k UID EXPUNGE 2\r\n"
		"l EXPUNGE\r\n"
		"m APPEND Missing {2+}\r\nhi\r\n");
	HAS(out, "* 1 FETCH (UID 1 FLAGS (\\Seen \\Flagged))\r\nb OK");
	HAS(out, "b OK done\r\nc OK");
	HAS(out, "* 1 FETCH (UID 1 FLAGS (\\Flagged))\r\nd OK");
	HAS(out, "e OK [COPYUID 1 1,2 1,2]");
	HAS(out, "* OK [COPYUID 1 3 3] copied\r\n* 3 EXPUNGE\r\nf OK");
	HAS(out, "g NO [TRYCREATE]");
	/* UID 3 is gone, and its number is not used again. */
	HAS(out, "* 3 EXISTS\r\nh OK [APPENDUID 1 4]");
	HAS(out, "INTERNALDATE \"07-Jul-2026 09:44:25 +0000\" FLAGS (\\Seen)");
	HAS(out, "* 2 EXPUNGE\r\nk OK");
	HAS(out, "* 1 EXPUNGE\r\nl OK");
	HAS(out, "m NO [TRYCREATE]");
	free(out);
	CHECK(!there("imap/INBOX/1.eml") && !there("imap/INBOX/3.eml"));
	CHECK(there("imap/INBOX/4.eml") && there("imap/Work/Old/3.eml"));
	char *flags = get("imap/Work/Old/1.flags");
	HAS(flags, "\\Flagged");
	free(flags);
	char *log = get("log");
	HAS(log, "change UID STORE 1 +FLAGS");
	HAS(log, "change UID COPY 1:2 Work/Old");
	HAS(log, "change UID MOVE 3 Work/Old");
	HAS(log, "change APPEND INBOX (\\Seen) \" 7-Jul-2026 02:44:25 -0700\" "
	    "{10+}\n");
	HAS(log, "change EXPUNGE");
	LACKS(log, "X: y");
	free(log);

	/* The highest message deleted between runs still keeps its number. */
	fresh();
	free(imap(OPEN));
	char path[256];
	path_of(path, "imap/INBOX/3.eml");
	CHECK(unlink(path) == 0);
	out = imap(OPEN "b APPEND INBOX {2+}\r\nhi\r\n");
	HAS(out, "b OK [APPENDUID 1 4]");
	free(out);

	/* A mailbox opened read-only stays as it was; CLOSE counts as a
	 * change only when it removes mail. */
	fresh();
	out = imap(LOGIN "b EXAMINE INBOX\r\nc STORE 1 FLAGS (\\Deleted)\r\n"
	           "d EXPUNGE\r\ne MOVE 1 Work/Old\r\nf CLOSE\r\n"
	           "g FETCH 1 FLAGS\r\nh SELECT INBOX\r\ni CLOSE\r\n");
	HAS(out, "c NO");
	HAS(out, "d NO");
	HAS(out, "e NO");
	HAS(out, "f OK");
	HAS(out, "g BAD");
	free(out);
	log = get("log");
	LACKS(log, "change CLOSE");
	free(log);
	free(imap(OPEN "b STORE 1 +FLAGS (\\Deleted)\r\nc CLOSE\r\n"));
	log = get("log");
	HAS(log, "change CLOSE");
	free(log);
	CHECK(!there("imap/INBOX/1.eml") && there("imap/INBOX/2.eml"));

	out = talk("imap", "--hide", "MOVE", OPEN "b MOVE 2 Work/Old\r\n");
	HAS(out, "b BAD");
	free(out);
	out = talk("imap", "--hide", "UIDPLUS",
	           OPEN "b UID EXPUNGE 2\r\nc COPY 1 Work/Old\r\n");
	HAS(out, "b BAD");
	LACKS(out, "COPYUID");
	HAS(out, "c OK");
	free(out);
}

static void test_search(void)
{
	fresh();
	char *out = imap(OPEN "b UID STORE 2 +FLAGS (\\Seen)\r\n"
		"c SEARCH ALL\r\n"
		"d UID SEARCH UNSEEN UID 2:*\r\n"
		"e SEARCH HEADER Subject THIRD\r\n"
		"f SEARCH HEADER Subject \"\" 1:2\r\n"
		"g SEARCH BODY x\r\n");
	HAS(out, "* SEARCH 1 2 3\r\nc OK");
	HAS(out, "* SEARCH 3\r\nd OK");
	HAS(out, "* SEARCH 3\r\ne OK");
	HAS(out, "* SEARCH 1 2\r\nf OK");
	HAS(out, "g BAD");
	free(out);
}

/* ---- SMTP ---- */

static char *smtp_login(void)
{
	static char line[256];
	char *plain = b64("\0you@example.org\0" SECRET, 17 + strlen(SECRET));
	snprintf(line, sizeof line, "EHLO here\r\nAUTH PLAIN %s\r\n", plain);
	free(plain);
	return line;
}

static char *send_mail(const char *opt, const char *value, const char *rest)
{
	char in[4096];
	snprintf(in, sizeof in, "%s%s", smtp_login(), rest);
	return talk("smtp", opt, value, in);
}

#define ENVELOPE "MAIL FROM:<you@example.org> SIZE=9\r\n" \
	"RCPT TO:<a@example.org>\r\nRCPT TO:<b@example.org>\r\n"

static void test_smtp(void)
{
	fresh();
	char *out = talk("smtp", NULL, NULL, "EHLO here\r\n"
	                 "MAIL FROM:<you@example.org>\r\nAUTH NTLM\r\nQUIT\r\n");
	HAS(out, "220 ");
	HAS(out, "250-AUTH PLAIN LOGIN XOAUTH2");
	HAS(out, "250 SIZE ");
	HAS(out, "530 ");
	HAS(out, "504 ");
	HAS(out, "221 ");
	free(out);

	/* Leading dots are undone, and only CRLF.CRLF ends the message. */
	out = send_mail(NULL, NULL, "DATA\r\n" ENVELOPE "DATA\r\n"
		"Subject: hi\r\n\r\n..dot\r\n\n.\nMAIL FROM:<x@y>\r\n.\n\r\n"
		".\r\nDATA\r\nQUIT\r\n");
	HAS(out, "235 ");
	HAS(out, "503 no recipients\r\n250 ok\r\n250 ok\r\n250 ok\r\n354 ");
	HAS(out, "250 kept\r\n503 ");
	free(out);
	char *mail = get("sent/1.eml"), *envelope = get("sent/1.envelope");
	CHECK(mail && strcmp(mail, "Subject: hi\r\n\r\n.dot\r\n\n.\n"
	                     "MAIL FROM:<x@y>\r\n\n\r\n") == 0);
	CHECK(envelope && strcmp(envelope, "from you@example.org\n"
	                         "to a@example.org\nto b@example.org\n") == 0);
	CHECK(!there("sent/2.eml"));
	free(mail);
	free(envelope);
	char *log = get("log");
	HAS(log, "read RCPT TO:<b@example.org>");
	HAS(log, "change MESSAGE ");
	free(log);

	char *user = b64("you@example.org", 15);
	char *secret = b64(SECRET, strlen(SECRET)), in[512];
	snprintf(in, sizeof in, "AUTH LOGIN\r\n%s\r\n%s\r\nAUTH LOGIN\r\n"
	         "%s\r\n%s\r\n", user, user, user, secret);
	out = talk("smtp", NULL, NULL, in);
	HAS(out, "535 ");
	HAS(out, "235 ");
	free(out);
	free(user);
	free(secret);

	out = send_mail("--fault", "refuse:RCPT:2", ENVELOPE "DATA\r\nx\r\n.\r\n");
	HAS(out, "550 refused");
	HAS(out, "250 kept");
	free(out);
	envelope = get("sent/2.envelope");
	LACKS(envelope, "b@example.org");
	free(envelope);

	out = send_mail("--fault", "refuse:MESSAGE",
	                ENVELOPE "DATA\r\nx\r\n.\r\n");
	HAS(out, "554 refused");
	CHECK(!there("sent/3.eml"));
	free(out);

	/* Kept, but the client never hears of it. */
	out = send_mail("--fault", "drop-after:MESSAGE",
	                ENVELOPE "DATA\r\nx\r\n.\r\nNOOP\r\n");
	HAS(out, "354 ");
	LACKS(out, "250 kept");
	CHECK(there("sent/3.eml"));
	free(out);

	/* Cut off in the middle of a message: nothing is kept. */
	out = send_mail(NULL, NULL, ENVELOPE "DATA\r\nhalf a mess");
	HAS(out, "354 ");
	CHECK(!there("sent/4.eml"));
	free(out);
}

/* ---- faults ---- */

static void test_faults(void)
{
	fresh();
	char *out = talk("imap", "--fault", "refuse:CONNECT", LOGIN);
	HAS(out, "* BYE");
	LACKS(out, "a OK");
	free(out);
	out = talk("imap", "--fault", "drop:CONNECT", LOGIN);
	CHECK(out != NULL && out[0] == '\0');
	free(out);
	out = talk("imap", "--fault", "refuse:LOGIN:1", LOGIN "b LOGIN "
	           "you@example.org " SECRET "\r\n");
	HAS(out, "a NO");
	HAS(out, "b OK");
	free(out);
	out = talk("imap", "--fault", "drop:FETCH:2", OPEN "b FETCH 1 UID\r\n"
	           "c UID FETCH 2 UID\r\nd NOOP\r\n");
	HAS(out, "b OK");
	LACKS(out, "* 2 FETCH");
	LACKS(out, "d OK");
	free(out);

	/* The change is made and only its reply is lost. */
	out = talk("imap", "--fault", "drop-after:APPEND", OPEN "b NOOP\r\n"
	           "c APPEND INBOX {2+}\r\nhi\r\nd NOOP\r\n");
	HAS(out, "b OK");
	LACKS(out, "c OK");
	LACKS(out, "* 4 EXISTS");
	LACKS(out, "d OK");
	CHECK(there("imap/INBOX/4.eml"));
	free(out);

	/* Cut off in the middle of an upload, and of a reply. */
	out = talk("imap", "--drop-in", "80", LOGIN
	           "b APPEND INBOX {500+}\r\nxxxxxxxxxxxxxxxxxxxxxxxxx");
	HAS(out, "a OK");
	CHECK(!there("imap/INBOX/5.eml"));
	free(out);
	out = talk("imap", "--drop-out", "150", LOGIN);
	CHECK(out != NULL && strlen(out) == 150);
	free(out);
	char *log = get("log");
	HAS(log, "fault drop FETCH");
	HAS(log, "fault drop-after APPEND");
	HAS(log, "fault drop-in");
	HAS(log, "fault drop-out");
	free(log);

	static const char *const wrong[] = {
		"", "drop", "drop:", "drop:NOPE", "lose:FETCH", "drop:FETCH:0",
		"drop:FETCH:x"
	};
	for (size_t i = 0; i < sizeof wrong / sizeof *wrong; i++) {
		const char *argv[] = { server, "--fault", wrong[i], root, NULL };
		tam_exec_result_t r = tam_exec(argv, DEADLINE_MS);
		CHECK(r.exit_code == 2);
		tam_exec_result_free(&r);
	}
}

/* ---- hostile input ---- */

static void test_hostile(void)
{
	static const char *const lines[] = {
		"b FETCH 0 UID", "b FETCH 1: UID", "b FETCH , UID",
		"b FETCH 4294967296 UID", "b FETCH 1 (UID", "b FETCH 1 BODY",
		"b FETCH 1 BODY[", "b FETCH 1 BODY[]<1", "b FETCH 1 BODY[]<1.>",
		"b FETCH 1 BODY[HEADER.FIELDS (", "b FETCH", "b UID", "b UID UID",
		"b STORE 1 FLAGS", "b STORE 1 *FLAGS (x)", "b SEARCH UID",
		"b SEARCH", "b COPY 1", "b LIST \"", "b LIST \"\\", "b STATUS INBOX (",
		"b APPEND INBOX (", "b APPEND INBOX", "b LOGIN", "b", "", " ", "b ",
		"b APPEND INBOX \"99-Foo-1\" {1}x", "b UID NOOP", "b AUTHENTICATE",
	};
	fresh();
	for (size_t i = 0; i < sizeof lines / sizeof *lines; i++) {
		char in[256];
		snprintf(in, sizeof in, OPEN "%s\r\nz NOOP\r\n", lines[i]);
		char *out = imap(in);
		HAS(out, " BAD");
		LACKS(out, "b OK");
		HAS(out, "z OK");
		free(out);
	}

	char *out = imap(LOGIN "b APPEND INBOX {99999999999}\r\nc NOOP\r\n");
	HAS(out, "b NO [TOOBIG]");
	HAS(out, "c OK");
	free(out);
	static const char *const huge[] = {
		LOGIN "b APPEND INBOX {99999999999+}\r\nc NOOP\r\n",
		LOGIN "b APPEND INBOX {18446744073709551615+}\r\nc NOOP\r\n",
		"b LOGIN {70000+}\r\nc NOOP\r\n",       /* before signing in */
	};
	for (size_t i = 0; i < 3; i++) {
		out = imap(huge[i]);
		HAS(out, "* BYE");
		LACKS(out, "c OK");
		free(out);
	}

	size_t size = 100000;
	char *big = malloc(size + 1);
	if (big == NULL)
		abort();
	memset(big, 'x', size);
	big[size] = '\0';
	out = talk_bytes("imap", NULL, NULL, big, size);
	HAS(out, "* BYE");
	free(out);
	out = talk_bytes("smtp", NULL, NULL, big, size);
	HAS(out, "500 ");
	free(out);

	/* A pattern that would take a naive matcher for ever. */
	tam_str_t in = tam_str_new(LOGIN "b LIST \"\" \"");
	for (int i = 0; i < 5000 && in != NULL; i++)
		in = tam_str_cat(in, "*%");
	in = in ? tam_str_cat(in, "q\"\r\nc NOOP\r\n") : NULL;
	CHECK(in != NULL);
	if (in != NULL) {
		out = imap(in);
		HAS(out, "c OK");
		LACKS(out, "* LIST");
		free(out);
	}
	tam_str_free(in);

	/* Repeatable noise after signing in: any reply will do, but the
	 * server must end cleanly, which talk_bytes checks. */
	static const char bits[] = "(){}[]<>\"\\*%:,+-.\r\n\n  19\0\377b";
	static const char *const words[] = {
		"b FETCH 1 ", "b UID STORE 1 ", "b APPEND INBOX ", "b LIST ",
		"b SEARCH ", "b STATUS INBOX ", "BODY[HEADER.FIELDS ", "{3+}\r\n",
		"MAIL FROM:<", "RCPT TO:<", "DATA\r\n",
	};
	uint32_t seed = 9;
	for (int round = 0; round < 40; round++) {
		size_t at = (size_t)snprintf(big, size, "%s",
		                             round % 2 ? OPEN : smtp_login());
		while (at < 6000) {
			seed = seed * 1664525u + 1013904223u;
			uint32_t r = seed >> 16;
			if (r % 5 == 0) {
				const char *w = words[(r / 5) % 11];
				memcpy(big + at, w, strlen(w));
				at += strlen(w);
			} else {
				big[at++] = bits[(r / 5) % (sizeof bits - 1)];
			}
		}
		free(talk_bytes(round % 2 ? "imap" : "smtp", NULL, NULL, big,
		                at));
	}
	free(big);
	char *log = get("log");
	LACKS(log, "\033");
	free(log);
}

/* ---- over TCP: several clients at once ---- */

struct tcp {
	pid_t    pid;
	unsigned imap, smtp;
};

static struct tcp start(const char *fault)
{
	struct tcp t = { 0 };
	int p[2];
	char line[128] = "";
	if (pipe(p) != 0)
		abort();
	t.pid = fork();
	if (t.pid == 0) {
		dup2(p[1], 1);
		close(p[0]);
		close(p[1]);
		execl(server, server, "--log", log_path, root,
		      fault ? "--fault" : NULL, fault, (char *)NULL);
		_exit(127);
	}
	close(p[1]);
	for (size_t n = 0; n + 1 < sizeof line; n++)
		if (read(p[0], line + n, 1) != 1 ||
		    (line[n] == '\n' && strstr(line, "smtp") != NULL))
			break;
	close(p[0]);
	CHECK(sscanf(line, "imap 127.0.0.1 %u smtp 127.0.0.1 %u", &t.imap,
	             &t.smtp) == 2);
	return t;
}

static void stop(struct tcp t)
{
	int status;
	CHECK(kill(t.pid, SIGTERM) == 0);
	CHECK(waitpid(t.pid, &status, 0) == t.pid);
	CHECK(WIFSIGNALED(status) && WTERMSIG(status) == SIGTERM);
}

static int dial(unsigned port)
{
	struct sockaddr_in a = { .sin_family = AF_INET,
	                         .sin_port = htons((uint16_t)port) };
	a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	int fd = socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC, 0);
	CHECK(connect(fd, (struct sockaddr *)&a, sizeof a) == 0);
	return fd;
}

static void say(int fd, const char *text)
{
	CHECK(write(fd, text, strlen(text)) == (ssize_t)strlen(text));
}

/* Read until `part` arrives; the text read stays in `buf`. */
static bool hear(int fd, char *buf, size_t size, const char *part)
{
	size_t n = 0;
	buf[0] = '\0';
	while (strstr(buf, part) == NULL && n + 1 < size) {
		struct pollfd p = { .fd = fd, .events = POLLIN };
		if (poll(&p, 1, DEADLINE_MS) != 1)
			return false;
		ssize_t got = read(fd, buf + n, size - n - 1);
		if (got <= 0)
			return false;
		n += (size_t)got;
		buf[n] = '\0';
	}
	return strstr(buf, part) != NULL;
}

static void test_tcp(void)
{
	char buf[4096];
	fresh();
	struct tcp t = start(NULL);
	int one = dial(t.imap), two = dial(t.imap), mail = dial(t.smtp);
	say(one, OPEN);
	CHECK(hear(one, buf, sizeof buf, "s OK"));
	say(two, OPEN "b STORE 1 +FLAGS (\\Seen)\r\n"
	    "c STORE 2 +FLAGS.SILENT (\\Deleted)\r\nd EXPUNGE\r\n"
	    "e APPEND INBOX {2}\r\n");
	/* The message waits for the server's "+", as an old client does. */
	CHECK(hear(two, buf, sizeof buf, "+ go on"));
	say(two, "hi\r\nf APPEND INBOX {2+}\r\nhi\r\n");
	CHECK(hear(two, buf, sizeof buf, "f OK"));

	/* The other client hears of it at its next NOOP. */
	say(one, "b NOOP\r\n");
	CHECK(hear(one, buf, sizeof buf, "b OK"));
	HAS(buf, "* 2 EXPUNGE\r\n* 4 EXISTS\r\n"
	    "* 1 FETCH (UID 1 FLAGS (\\Seen))\r\nb OK");
	CHECK(hear(mail, buf, sizeof buf, "220 "));
	close(one);
	close(two);
	close(mail);
	stop(t);

	/* A held reply waits for a byte in the release pipe. */
	t = start("hold:FETCH");
	one = dial(t.imap);
	say(one, OPEN "b FETCH 1 UID\r\n");
	CHECK(hear(one, buf, sizeof buf, "s OK"));
	char path[256];
	path_of(path, "release");
	int fd = open(path, O_WRONLY | O_CLOEXEC);
	CHECK(fd >= 0 && write(fd, "\n", 1) == 1);
	CHECK(hear(one, buf, sizeof buf, "b OK"));

	/* A client that gives up while held ends its connection: the server
	 * closes its side, so nothing is left waiting. */
	say(one, "c FETCH 1 UID\r\n");
	CHECK(shutdown(one, SHUT_WR) == 0);
	CHECK(!hear(one, buf, sizeof buf, "c OK"));
	CHECK(buf[0] == '\0');
	close(fd);
	close(one);
	stop(t);
	char *log = get("log");
	HAS(log, "fault hold FETCH");
	HAS(log, "close client gone");
	free(log);
}

int main(void)
{
	/* The server is built beside this test. */
	ssize_t n = readlink("/proc/self/exe", server, sizeof server - 16);
	if (n <= 0)
		return 1;
	server[n] = '\0';
	strcpy(strrchr(server, '/') + 1, "mail-server");
	snprintf(root, sizeof root, "/tmp/tam-clif-mail.XXXXXX");
	if (mkdtemp(root) == NULL)
		return 1;
	snprintf(log_path, sizeof log_path, "%s/log", root);

	test_sign_in();
	test_mailboxes();
	test_fetch();
	test_changes();
	test_search();
	test_smtp();
	test_faults();
	test_hostile();
	test_tcp();

	CHECK(clear() == 0);
	if (failures > 0) {
		fprintf(stderr, "test_mail_server: %d failed\n", failures);
		return 1;
	}
	printf("test_mail_server: ok\n");
	return 0;
}
