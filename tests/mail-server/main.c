/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "server.h"

#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/prctl.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>

static const char USAGE[] =
	"usage: mail-server [options] STORE\n"
	"  --stdio imap|smtp  serve one connection on standard input and output\n"
	"                     (otherwise listen on free ports of 127.0.0.1)\n"
	"  --log FILE         append every command to FILE\n"
	"  --fault KIND:VERB[:N]\n"
	"                     KIND: refuse, drop, drop-after or hold; N: only\n"
	"                     the Nth VERB of a connection\n"
	"  --drop-in BYTES    close after reading that many bytes\n"
	"  --drop-out BYTES   close after sending that many bytes\n"
	"  --hide CAPABILITY  leave out an IMAP capability\n";

static _Noreturn void usage(const char *problem)
{
	fprintf(stderr, "mail-server: %s\n%s", problem, USAGE);
	exit(2);
}

static bool parse_fault(const char *text, struct fault *f)
{
	static const struct { const char *name; enum fault_kind kind; } kinds[] = {
		{ "refuse", FAULT_REFUSE }, { "drop", FAULT_DROP },
		{ "drop-after", FAULT_DROP_AFTER }, { "hold", FAULT_HOLD },
	};
	static const char *const verbs[] = {
		"CONNECT", "LOGIN", "CAPABILITY", "NOOP", "LOGOUT", "NAMESPACE",
		"LIST", "LSUB", "SELECT", "EXAMINE", "STATUS", "CREATE",
		"DELETE", "APPEND", "CHECK", "CLOSE", "UNSELECT", "EXPUNGE",
		"SEARCH", "FETCH", "STORE", "COPY", "MOVE", "EHLO", "HELO",
		"MAIL", "RCPT", "DATA", "MESSAGE", "RSET", "QUIT"
	};
	*f = (struct fault){ 0 };
	size_t n = strcspn(text, ":");
	for (size_t i = 0; i < sizeof kinds / sizeof *kinds; i++)
		if (word_is(text, n, kinds[i].name))
			f->kind = kinds[i].kind;
	if (f->kind == FAULT_NONE || text[n] != ':')
		return false;
	text += n + 1;
	n = strcspn(text, ":");
	for (size_t i = 0; i < sizeof verbs / sizeof *verbs; i++)
		if (word_is(text, n, verbs[i]))
			strcpy(f->verb, verbs[i]);
	if (f->verb[0] == '\0')
		return false;
	uint64_t nth = 0;
	if (text[n] == ':' &&
	    (tam_parse_u64(text + n + 1, strlen(text + n + 1), 10, 0,
	                   &nth) != 0 || nth == 0 || nth > 1000000))
		return false;
	f->nth = (unsigned)nth;
	return true;
}

static uint64_t parse_bytes(const char *text)
{
	uint64_t n;
	if (tam_parse_u64(text, strlen(text), 10, 0, &n) != 0 || n == 0)
		usage("BYTES is a number above 0");
	return n;
}

static void serve(const char *proto, int in, int out, int log,
                  struct store *st, const struct options *opt)
{
	struct conn *c = malloc(sizeof *c);
	if (c == NULL)
		die("out of memory");
	conn_init(c, proto, in, out, log, st, opt);
	if (strcmp(proto, "imap") == 0)
		imap_serve(c);
	else
		smtp_serve(c);
	conn_free(c);
	free(c);
}

/* End with the program that started this one, so no test leaves a server. */
static void end_with_parent(pid_t parent)
{
	if (prctl(PR_SET_PDEATHSIG, SIGTERM) != 0 || getppid() != parent)
		exit(1);
}

static int listen_here(const char *proto)
{
	struct sockaddr_in a = { .sin_family = AF_INET };
	socklen_t len = sizeof a;
	a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	int fd = socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC, 0);
	if (fd < 0 || bind(fd, (struct sockaddr *)&a, sizeof a) != 0 ||
	    listen(fd, 16) != 0 ||
	    getsockname(fd, (struct sockaddr *)&a, &len) != 0)
		die("cannot listen on 127.0.0.1");
	printf("%s 127.0.0.1 %u\n", proto, (unsigned)ntohs(a.sin_port));
	return fd;
}

static _Noreturn void serve_ports(struct store *st, const struct options *opt,
                                  int log)
{
	static const char *const protos[] = { "imap", "smtp" };
	struct pollfd p[2];
	pid_t self = getpid();
	signal(SIGCHLD, SIG_IGN);
	for (size_t i = 0; i < 2; i++)
		p[i] = (struct pollfd){ .fd = listen_here(protos[i]),
		                        .events = POLLIN };
	fflush(stdout);
	for (;;) {
		if (poll(p, 2, -1) < 0 && errno != EINTR)
			die("poll failed");
		for (size_t i = 0; i < 2; i++) {
			if (p[i].revents == 0)
				continue;
			int fd = accept(p[i].fd, NULL, NULL);
			if (fd < 0)
				continue;
			pid_t pid = fork();
			if (pid < 0)
				die("cannot fork");
			if (pid == 0) {
				end_with_parent(self);
				close(p[0].fd);
				close(p[1].fd);
				serve(protos[i], fd, fd, log, st, opt);
				/* Stopping the server may end this process while
				 * it leaves, so skip the leak check here; tests
				 * over pipes make it. */
				_exit(0);
			}
			close(fd);
		}
	}
}

int main(int argc, char **argv)
{
	static struct options opt;
	static struct store st;
	const char *root = NULL, *stdio = NULL, *log_path = NULL;
	int log = -1;
	pid_t parent = getppid();
	bool holds = false;

	for (int i = 1; i < argc; i++) {
		const char *a = argv[i], *v = i + 1 < argc ? argv[i + 1] : NULL;
		if (a[0] != '-') {
			if (root != NULL)
				usage("one STORE only");
			root = a;
			continue;
		}
		if (v == NULL)
			usage("unknown option or missing value");
		i++;
		if (strcmp(a, "--stdio") == 0) {
			if (strcmp(v, "imap") != 0 && strcmp(v, "smtp") != 0)
				usage("--stdio takes imap or smtp");
			stdio = v;
		} else if (strcmp(a, "--log") == 0) {
			log_path = v;
		} else if (strcmp(a, "--drop-in") == 0) {
			opt.drop_in = parse_bytes(v);
		} else if (strcmp(a, "--drop-out") == 0) {
			opt.drop_out = parse_bytes(v);
		} else if (strcmp(a, "--hide") == 0) {
			if (opt.hide_count == 8)
				usage("too many --hide");
			opt.hide[opt.hide_count++] = v;
		} else if (strcmp(a, "--fault") == 0) {
			if (opt.fault_count == 16 ||
			    !parse_fault(v, &opt.faults[opt.fault_count]))
				usage("bad --fault");
			holds = holds || opt.faults[opt.fault_count].kind ==
			                 FAULT_HOLD;
			opt.fault_count++;
		} else {
			usage("unknown option");
		}
	}
	if (root == NULL)
		usage("no STORE");
	end_with_parent(parent);
	signal(SIGPIPE, SIG_IGN);
	umask(077);
	if (!store_open(&st, root))
		die("cannot open the store");
	if (holds) {
		char path[2100];
		snprintf(path, sizeof path, "%s/release", root);
		if (mkfifo(path, 0600) != 0 && errno != EEXIST)
			die("cannot make the release pipe");
	}
	if (log_path != NULL &&
	    (log = open(log_path, O_WRONLY | O_CREAT | O_APPEND | O_CLOEXEC,
	                0600)) < 0)
		die("cannot open the log");
	if (stdio == NULL)
		serve_ports(&st, &opt, log);
	serve(stdio, 0, 1, log, &st, &opt);
	if (log >= 0)
		close(log);
	return 0;
}
