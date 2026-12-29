# Dependencies

Every library and program tam-clif uses, why, and from which version.

## Linked

    libc      POSIX.1-2008 plus the C17 standard library; the only
              library linked dynamically
    libtam    0.15.0 or later, static (libtam.a), found by pkg-config:
              tam_version for the version report in 0.1.0; later
              tam_ini, tam_xdg_path, tam_tty, tam_key and tam_uni

## Run as programs

    mbsync    from 0.6.0: two-way sync between IMAP and Maildir
              (Arch package isync); the sync timer is not tam-clif.
              For Gmail it must be built with Cyrus SASL and loads our
              plug-in, src/xoauth2.c. That links only libc, and needs no
              SASL headers: src/sasl_abi.h declares what it uses, and
              tests/test_xoauth2.c compares it with the system's headers
              where they are installed
    msmtp     from 0.5.3: send through the sendmail interface
    tam-ring  from 0.5.3: credentials, never passed on argv
    gpg       from 0.7.0: PGP/MIME verification, signing and encryption
    filters   from 0.3.2: user commands from [filters], with deadlines
              and bounded output

  These are child processes, not linked libraries. tam-clif opens no
  network connection. See accounts-and-sync.md.

## Building and testing

    tests/mail-server    our own made-up IMAP and SMTP server, built by
              make test, never installed; needs only libc and libtam
    a C17 compiler (gcc or clang), GNU Make and pkg-config
    readelf   binutils; make test checks that libc is the only
              dynamically linked library
    ASan      make test also runs the suite with AddressSanitizer and
    UBSan     UndefinedBehaviorSanitizer

## Not dependencies

  notmuch, Xapian, SQLite, ncurses, terminfo, Go, Python, OpenSSL and
  GUI toolkits stay out of the core binary. Optional indexers stay
  outside it or behind an explicit build boundary.
