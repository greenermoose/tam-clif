/* tam-clif-fetch: download mail now and then with "mbsync -a".
 * Its own timer, so it works the same under systemd, OpenRC and runit.
 * It does nothing until "tam-clif-fetch on". */
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include <tam.h>

#ifndef TAM_CLIF_VERSION
#define TAM_CLIF_VERSION "unknown"
#endif

/* Tests build with a short "minute". */
#ifndef FETCH_MINUTE_MS
#define FETCH_MINUTE_MS 60000
#endif

#define FETCH_DEFAULT_MINUTES 15
#define FETCH_MAX_MINUTES 1440
#define FETCH_DEADLINE_MS (30 * FETCH_MINUTE_MS)
#define FETCH_MAX_OUTPUT (4u * 1024 * 1024)
#define FETCH_BUSY 75 /* EX_TEMPFAIL */

struct paths {
	char *config, *timer_lock, *download_lock, *last;
};

struct timer {
	const struct paths *p;
	tam_loop_t *loop;
	tam_exec_proc_t *proc;
	int lock; /* the download lock while mbsync runs, else -1 */
	int timer_id;
	int minutes;
	bool once; /* one download, then end */
	long saved; /* messages this download saved, over all connections */
	bool check; /* list the folders and download nothing */
	const char *channel; /* what mbsync gets: "-a" or an account */
};

static int complain(const char *what)
{
	fprintf(stderr, "tam-clif-fetch: %s: %s\n", what, strerror(errno));
	return 1;
}

static int paths_get(struct paths *p)
{
	p->config = tam_xdg_path(TAM_XDG_CONFIG, "tam-clif", "fetch.ini", true);
	p->timer_lock = tam_xdg_path(TAM_XDG_STATE, "tam-clif", "fetch.lock", true);
	p->download_lock =
		tam_xdg_path(TAM_XDG_STATE, "tam-clif", "download.lock", true);
	p->last = tam_xdg_path(TAM_XDG_STATE, "tam-clif", "fetch.last", true);
	return p->config && p->timer_lock && p->download_lock && p->last ? 0 : -1;
}

static void paths_free(struct paths *p)
{
	free(p->config);
	free(p->timer_lock);
	free(p->download_lock);
	free(p->last);
}

/* Minutes from 1 to FETCH_MAX_MINUTES, or 0 when the text is not one. */
static int parse_minutes(const char *text)
{
	char *end;
	long n;

	if (*text < '0' || *text > '9')
		return 0;
	n = strtol(text, &end, 10);
	return *end || n < 1 || n > FETCH_MAX_MINUTES ? 0 : (int)n;
}

/* An account as accounts.ini allows it, and never an mbsync option. */
static bool account_name(const char *name)
{
	return *name && *name != '-' && *name != '.' &&
	       !name[strspn(name, "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
				  "abcdefghijklmnopqrstuvwxyz0123456789@._+-")];
}

static int on_setting(void *user, const char *section, const char *name,
		      const char *value)
{
	if (strcmp(section, "fetch") != 0 || strcmp(name, "every") != 0)
		return 1;
	*(int *)user = parse_minutes(value);
	return *(int *)user ? 0 : 1;
}

/* The interval in minutes, 0 when off, -1 when the file is wrong. */
static int read_minutes(const struct paths *p)
{
	int minutes = 0;

	if (access(p->config, F_OK) != 0 && errno == ENOENT)
		return 0;
	if (tam_ini_parse_file(p->config, on_setting, &minutes) != 0 || !minutes) {
		fprintf(stderr, "tam-clif-fetch: %s: expected [fetch] and every = "
				"1 to %d\n", p->config, FETCH_MAX_MINUTES);
		return -1;
	}
	return minutes;
}

static int lock_open(const char *path)
{
	return open(path, O_RDWR | O_CREAT | O_CLOEXEC | O_NOFOLLOW, 0600);
}

/* A held lock's descriptor, or -1 with errno (EAGAIN or EACCES: taken). */
static int lock_take(const char *path)
{
	struct flock fl = { .l_type = F_WRLCK, .l_whence = SEEK_SET };
	int fd = lock_open(path), saved;

	if (fd < 0)
		return -1;
	if (fcntl(fd, F_SETLK, &fl) == 0)
		return fd;
	saved = errno;
	close(fd);
	errno = saved;
	return -1;
}

static bool lock_is_taken(void)
{
	return errno == EAGAIN || errno == EACCES;
}

/* The process holding the lock, or 0. */
static pid_t lock_holder(const char *path)
{
	struct flock fl = { .l_type = F_WRLCK, .l_whence = SEEK_SET };
	int fd = lock_open(path);
	pid_t pid = 0;

	if (fd < 0)
		return 0;
	if (fcntl(fd, F_GETLK, &fl) == 0 && fl.l_type != F_UNLCK && fl.l_pid > 0)
		pid = fl.l_pid;
	close(fd);
	return pid;
}

/* mbsync shows a refused command as it was sent. With another XOAUTH2
 * plug-in than ours, AUTHENTICATE carries the token: skip what follows the
 * method's name. */
static size_t sign_in_text(const char *s)
{
	static const char verb[] = "AUTHENTICATE ";
	size_t i = sizeof verb - 1;

	if (strncmp(s, verb, i) != 0)
		return 0;
	i += strcspn(s + i, " '\n");
	return s[i] == ' ' ? i + 1 : 0;
}

/* How it went, in one line. Server text is made harmless. */
static void describe(const tam_exec_result_t *res, char *why, size_t size)
{
	if (!res || (res->error && res->exit_code != 127)) {
		snprintf(why, size, "failed: mbsync could not be run");
	} else if (res->exit_code == 127) {
		snprintf(why, size, "failed: mbsync was not found");
	} else if (res->timed_out) {
		snprintf(why, size, "failed: stopped at the time limit");
	} else if (res->truncated) {
		snprintf(why, size, "failed: too much output");
	} else if (res->exit_code == 0) {
		snprintf(why, size, "ok");
	} else {
		const char *s = res->stderr_buf ? res->stderr_buf : "";
		size_t n = (size_t)snprintf(why, size, "failed (%d): ",
					    res->exit_code);

		while (*s && *s != '\n' && n < size - 1) {
			size_t secret = sign_in_text(s);

			if (secret) {
				n += (size_t)snprintf(why + n, size - n,
						      "%.*s***", (int)secret, s);
				if (n >= size)
					n = size - 1;
				s += secret;
				s += strcspn(s, " '\n");
				continue;
			}
			why[n++] = *s >= 0x20 && *s < 0x7f ? *s : '?';
			s++;
		}
		why[n] = '\0';
	}
}

/* Keep one line about the last download. */
static void record(const struct paths *p, const tam_exec_result_t *res)
{
	char line[400], when[32] = "?", why[200] = "";
	time_t now = time(NULL);
	struct tm tm;
	int n;

	if (localtime_r(&now, &tm))
		strftime(when, sizeof when, "%Y-%m-%d %H:%M", &tm);
	describe(res, why, sizeof why);
	n = snprintf(line, sizeof line, "%s %s\n", when, why);
	if (tam_fs_write_atomic(p->last, line, (size_t)n,
				TAM_FS_REPLACE_LINK, 0) < 0)
		complain(p->last);
	if (strcmp(why, "ok") != 0)
		fprintf(stderr, "tam-clif-fetch: download %s\n", why);
}

/* Show the folders the server listed. Their names are its text. */
static void show_folders(const tam_exec_result_t *res)
{
	char why[200];

	describe(res, why, sizeof why);
	if (strcmp(why, "ok") != 0) {
		fprintf(stderr, "tam-clif-fetch: check %s\n", why);
		return;
	}
	for (size_t i = 0; i < res->stdout_len; i++) {
		unsigned char c = (unsigned char)res->stdout_buf[i];

		putchar(c == '\n' || (c >= 0x20 && c < 0x7f) ? c : '?');
	}
}

/* How many messages mbsync says it saved: the "+N" after "Near:" in the
 * line it ends with. It counts refused messages too. */
static long saved_count(const tam_exec_result_t *res)
{
	const char *s = res->stdout_buf, *last = NULL;
	long n;

	while (s && (s = strstr(s, "Near: +")))
		last = s += sizeof "Near: +" - 1;
	n = last ? strtol(last, NULL, 10) : 0;
	return n > 0 && n < LONG_MAX ? n : 0;
}

/* The server answered and said no, so asking again at once is wrong. */
static bool refused(const tam_exec_result_t *res)
{
	const char *err = res->stderr_buf ? res->stderr_buf : "";

	return strstr(err, "returned an error") || strstr(err, "[LIMIT]");
}

/* The connection ended part way. Yahoo ends each one after five minutes, in
 * the middle of a message, so mbsync may call it a protocol error. */
static bool cut_off(const tam_exec_result_t *res)
{
	const char *s = res->stderr_buf;

	if (res->error || res->timed_out || res->truncated || refused(res))
		return false;
	for (; s && *s; s = strchr(s, '\n'), s = s ? s + 1 : NULL) {
		if (strncmp(s, "IMAP error: ", 12) == 0 ||
		    strncmp(s, "Socket error", 12) == 0)
			return true;
	}
	return false;
}

static void report(struct timer *t, const tam_exec_result_t *res)
{
	if (t->check)
		show_folders(res);
	else
		record(t->p, res);
}

static void start_download(struct timer *t);
static void start_mbsync(struct timer *t);

static bool on_time(void *data)
{
	struct timer *t = data;

	t->timer_id = 0;
	start_download(t);
	return false;
}

/* The next download is timed from the end of this one, so they cannot
 * overlap. */
static void wait_for_next(struct timer *t)
{
	tam_loop_timer_cancel(t->loop, t->timer_id);
	t->timer_id = tam_loop_timer(t->loop,
				     (uint64_t)t->minutes * FETCH_MINUTE_MS,
				     on_time, t);
	if (t->timer_id < 0) {
		complain("cannot set the timer");
		tam_loop_quit(t->loop, 1);
	}
}

static void download_over(struct timer *t, int code)
{
	close(t->lock);
	t->lock = -1;
	if (t->once)
		tam_loop_quit(t->loop, code);
	else
		wait_for_next(t);
}

static void on_downloaded(tam_exec_result_t *res, void *data)
{
	struct timer *t = data;
	tam_exec_proc_t *proc = t->proc;
	int code = res->exit_code < 0 ? 1 : res->exit_code;
	bool counted = t->once && !t->check && !refused(res);
	long now = counted ? saved_count(res) : 0;

	t->proc = NULL;
	t->saved += now;
	/* Only while each connection brings new mail, so this ends. */
	if (now && code && cut_off(res)) {
		printf("%ld messages so far; the connection ended, "
		       "carrying on\n", t->saved);
		fflush(stdout);
		start_mbsync(t);
	} else {
		if (t->saved) {
			printf("%ld messages downloaded\n", t->saved);
			fflush(stdout);
		}
		report(t, res);
		download_over(t, code);
	}
	tam_exec_finish(proc);
}

/* With the download lock held. */
static void start_mbsync(struct timer *t)
{
	tam_exec_opts_t opts = { .timeout_ms = FETCH_DEADLINE_MS,
				 .max_output = FETCH_MAX_OUTPUT };
	const char *const get[] = { "mbsync", t->channel, NULL };
	const char *const list[] = { "mbsync", "--list", t->channel, NULL };

	t->proc = tam_exec_start(t->loop, t->check ? list : get, &opts,
				 on_downloaded, t);
	if (!t->proc) {
		report(t, NULL);
		download_over(t, 1);
	}
}

static void start_download(struct timer *t)
{
	t->lock = lock_take(t->p->download_lock);
	if (t->lock < 0) {
		bool busy = lock_is_taken();

		if (!busy)
			complain(t->p->download_lock);
		else if (t->once)
			fprintf(stderr, "tam-clif-fetch: a download is "
					"already running\n");
		if (t->once)
			tam_loop_quit(t->loop, busy ? FETCH_BUSY : 1);
		else
			wait_for_next(t); /* someone else is downloading */
		return;
	}
	start_mbsync(t);
}

/* "on" and "off" send SIGHUP to say the settings changed. Any signal ends a
 * single download, and mbsync with it. */
static void on_signal(int signo, void *data)
{
	struct timer *t = data;
	int minutes = signo == SIGHUP && !t->once ? read_minutes(t->p) : 0;

	if (t->once) {
		tam_loop_quit(t->loop, 128 + signo);
		return;
	}
	if (minutes <= 0) {
		tam_loop_quit(t->loop, minutes < 0);
		return;
	}
	t->minutes = minutes;
	if (!t->proc)
		wait_for_next(t);
}

/* Let mbsync's libsasl find our XOAUTH2 plug-in, installed beside us, for
 * Gmail. SASL_PATH replaces the usual folder, so name that one too. Without
 * the plug-in nothing changes. */
static void add_plugin_folder(void)
{
	static const char ours[] = "/../lib/tam-clif/sasl2";
	const char *usual = getenv("SASL_PATH");
	char path[PATH_MAX + sizeof ours], *real = NULL, *all = NULL;
	ssize_t n = readlink("/proc/self/exe", path, PATH_MAX);
	char *slash;

	if (n <= 0 || n >= PATH_MAX)
		return;
	path[n] = '\0';
	slash = strrchr(path, '/');
	if (!slash)
		return;
	memcpy(slash, ours, sizeof ours);
	real = realpath(path, NULL);
	if (!real || strchr(real, ':'))
		goto out;
	if (!usual || !*usual)
		usual = access("/usr/lib64/sasl2", F_OK) == 0 ?
			"/usr/lib64/sasl2" : "/usr/lib/sasl2";
	all = malloc(strlen(usual) + strlen(real) + 2);
	if (!all)
		goto out;
	sprintf(all, "%s:%s", usual, real);
	(void)setenv("SASL_PATH", all, 1);
out:
	free(real);
	free(all);
}

/* Download and stay until told to stop, or do one thing and end. */
static int run_loop(const struct paths *p, bool once, bool check,
		    const char *channel)
{
	struct timer t = { .p = p, .lock = -1, .once = once, .check = check,
			   .channel = channel };
	int lock = -1, code = 1;
	sigset_t signals;

	add_plugin_folder();
	t.loop = tam_loop_new();
	if (!t.loop)
		return complain("cannot start");
	/* Watch the signals before taking the lock that names us. */
	sigemptyset(&signals);
	sigaddset(&signals, SIGHUP);
	sigaddset(&signals, SIGTERM);
	sigaddset(&signals, SIGINT);
	if (sigprocmask(SIG_BLOCK, &signals, NULL) != 0 ||
	    tam_loop_add_signal(t.loop, SIGHUP, on_signal, &t) < 0 ||
	    tam_loop_add_signal(t.loop, SIGTERM, on_signal, &t) < 0 ||
	    tam_loop_add_signal(t.loop, SIGINT, on_signal, &t) < 0) {
		complain("cannot watch signals");
		goto out;
	}
	if (!once) {
		lock = lock_take(p->timer_lock);
		if (lock < 0) {
			if (lock_is_taken()) {
				fprintf(stderr, "tam-clif-fetch: already running\n");
				code = FETCH_BUSY;
			} else {
				complain(p->timer_lock);
			}
			goto out;
		}
		t.minutes = read_minutes(p);
		if (t.minutes <= 0) {
			/* Off is normal, so a login can always start us. */
			code = t.minutes < 0;
			goto out;
		}
	}
	start_download(&t);
	/* The loop forgets an earlier quit when it starts running. */
	code = tam_loop_quitting(t.loop) ? tam_loop_exit_code(t.loop)
					 : tam_loop_run(t.loop);
	if (code < 0)
		code = complain("cannot wait");
	if (t.proc)
		tam_exec_finish(t.proc); /* stops mbsync */
	if (t.lock >= 0)
		close(t.lock);
out:
	if (lock >= 0)
		close(lock);
	tam_loop_free(t.loop);
	return code;
}

static void tell_timer(const struct paths *p)
{
	pid_t pid = lock_holder(p->timer_lock);

	if (pid > 0 && kill(pid, SIGHUP) != 0)
		complain("cannot tell the running timer");
}

static int turn_on(const struct paths *p, int minutes)
{
	char text[64];
	int n = snprintf(text, sizeof text, "[fetch]\nevery = %d\n", minutes);

	if (tam_fs_write_atomic(p->config, text, (size_t)n, 0, 0) < 0)
		return complain(p->config);
	tell_timer(p);
	printf("on, every %d minutes\n", minutes);
	if (!lock_holder(p->timer_lock))
		printf("not running: start it with \"tam-clif-fetch run\"\n");
	return 0;
}

static int turn_off(const struct paths *p)
{
	if (unlink(p->config) != 0 && errno != ENOENT)
		return complain(p->config);
	tell_timer(p);
	printf("off\n");
	return 0;
}

static int status(const struct paths *p)
{
	int minutes = read_minutes(p);
	pid_t pid = lock_holder(p->timer_lock);
	FILE *f = fopen(p->last, "re");
	char line[400];

	if (minutes < 0)
		return 1;
	if (minutes)
		printf("on, every %d minutes\n", minutes);
	else
		printf("off\n");
	if (pid)
		printf("running (process %ld)\n", (long)pid);
	else
		printf("not running\n");
	if (f && fgets(line, sizeof line, f))
		printf("last download: %s", line);
	else
		printf("last download: none\n");
	if (f)
		fclose(f);
	return 0;
}

static void usage(FILE *out)
{
	fprintf(out,
		"usage: tam-clif-fetch on [minutes]   allow downloads (every %d)\n"
		"       tam-clif-fetch off            stop them\n"
		"       tam-clif-fetch run            be the timer; stays running\n"
		"       tam-clif-fetch once [account] download now, all or one\n"
		"       tam-clif-fetch check account  sign in and list the folders\n"
		"       tam-clif-fetch status\n"
		"       tam-clif-fetch --version\n",
		FETCH_DEFAULT_MINUTES);
}

int main(int argc, char **argv)
{
	const char *cmd = argc > 1 ? argv[1] : "";
	const char *channel = "-a";
	int minutes = FETCH_DEFAULT_MINUTES, code;
	struct paths p;

	if (argc == 2 && (strcmp(cmd, "--version") == 0 || strcmp(cmd, "-V") == 0)) {
		printf("tam-clif-fetch %s (libtam %s)\n", TAM_CLIF_VERSION,
		       tam_version());
		return 0;
	}
	if (argc == 3 && strcmp(cmd, "on") == 0) {
		minutes = parse_minutes(argv[2]);
		if (!minutes) {
			usage(stderr);
			return 2;
		}
	} else if (argc == 3 && (strcmp(cmd, "once") == 0 ||
				 strcmp(cmd, "check") == 0)) {
		channel = argv[2];
		if (!account_name(channel)) {
			usage(stderr);
			return 2;
		}
	} else if (argc != 2 || (strcmp(cmd, "on") && strcmp(cmd, "off") &&
				 strcmp(cmd, "run") && strcmp(cmd, "once") &&
				 strcmp(cmd, "status"))) {
		usage(stderr);
		return 2;
	}
	umask(077); /* mail and our records are private, mbsync's too */
	if (paths_get(&p) < 0)
		code = complain("cannot find a home for settings");
	else if (strcmp(cmd, "on") == 0)
		code = turn_on(&p, minutes);
	else if (strcmp(cmd, "off") == 0)
		code = turn_off(&p);
	else if (strcmp(cmd, "run") == 0)
		code = run_loop(&p, false, false, channel);
	else if (strcmp(cmd, "once") == 0)
		code = run_loop(&p, true, false, channel);
	else if (strcmp(cmd, "check") == 0)
		code = run_loop(&p, true, true, channel);
	else
		code = status(&p);
	paths_free(&p);
	return code;
}
