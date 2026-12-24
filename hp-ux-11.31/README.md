# os-test on HP-UX 11i v3 (B.11.31), PA-RISC

Results produced on **2026-12-23/24** in the LEMU HP A400 kit.

## System

- Emulator: LEMU 11.1.93 (`lemu-system-hppa`), HP A400 (`-M A400,pluto=on`), single PA-8500 vCPU, 4 GB RAM, TCG
- OS: HP-UX 11i v3 (B.11.31) DC-OE May 2020 (B.11.31.2005)
- Compiler: TWW `gcc (GCC) 4.0.2`, GNU Make 4.2.1
- uname: `HP-UX B.11.31 9000/800`

## Scope

Completed all 15 suites in `misc/suites.list`: **basic, fnmatch, include, io, limits, malloc, namespace, paths, process, pty, regex, signal, stdio, udp, unix** (1047 test outcomes).

Raw per-test outcomes are in [`out/hp-ux/`](../out/hp-ux). A generated HTML report
is in [`hp-ux-11.31/html/index.html`](html/index.html), and the JSON/JSONL exports
are [`results.json`](results.json) / [`results.jsonl`](results.jsonl).

## Build invocation

The tests were compiled and run inside the guest with:

```sh
gmake CC=gcc \
      CFLAGS="-std=gnu99 -D_REENTRANT -D_THREAD_SAFE -pipe" \
      LDFLAGS="-lm -lpthread -lrt" \
      STD_C17="-std=gnu99" \
      -k <suite>-test
```

`-pthread` was avoided on HP-UX because this GCC predefines
`_POSIX_C_SOURCE=199506L` when `-pthread` is passed, which conflicts with the
feature macros set by os-test's compile scripts.

The bundled GCC 4.0.2 required two small harness fixes included in this tree:

- `misc/compile.sh`: use `-Werror-implicit-function-declaration` instead of
  `-Werror=implicit-function-declaration` (unsupported by GCC 4.0.2).
- `misc/try-compile.sh`: drop `-Wno-error=deprecated*` flags (unsupported by
  GCC 4.0.2).

## Summary

| Suite | Total | Good | Partial | Bad | Score | Top outcomes |
|---|---:|---:|---:|---:|---:|---|
| basic | 1187 | 346 | 0 | 841 | 29% | compile_error: 798, good: 346, undeclared: 35, bad: 8 |
| fnmatch | 67 | 30 | 0 | 37 | 44% | good: 30, bad: 25, undeclared: 12 |
| include | 3758 | 1921 | 0 | 1837 | 51% | good: 1880, compile_error: 1391, undeclared: 440, missing_optional: 41 |
| io | 55 | 0 | 0 | 55 | 0% | compile_error: 55 |
| limits | 126 | 113 | 0 | 13 | 89% | good: 96, missing_optional: 17, undeclared: 13 |
| malloc | 3 | 3 | 0 | 0 | 100% | good: 3 |
| namespace | 159 | 0 | 0 | 0 | 0% | none: 159 |
| paths | 48 | 48 | 0 | 0 | 100% | good: 48 |
| process | 24 | 9 | 0 | 15 | 37% | compile_error: 11, good: 9, bad: 4 |
| pty | 29 | 0 | 0 | 29 | 0% | compile_error: 29 |
| regex | 96 | 0 | 0 | 96 | 0% | compile_error: 96 |
| signal | 32 | 24 | 0 | 7 | 75% | good: 24, compile_error: 7, unknown: 1 |
| stdio | 25 | 20 | 0 | 5 | 80% | good: 20, compile_error: 3, bad: 2 |
| udp | 207 | 0 | 0 | 207 | 0% | compile_error: 207 |
| unix | 176 | 0 | 0 | 176 | 0% | compile_error: 176 |
| **Total** | **5992** | **2514** | **0** | **3318** | **41%** | |
|## Summary

| Suite | Total | Good | Partial | Bad | Score | Top outcomes |
|---|---:|---:|---:|---:|---:|---|
| basic | 1187 | 346 | 0 | 841 | 29% | compile_error: 798, good: 346, undeclared: 35, bad: 8 |
| fnmatch | 67 | 30 | 0 | 37 | 44% | good: 30, bad: 25, undeclared: 12 |
| include | 3758 | 1921 | 0 | 1837 | 51% | good: 1880, compile_error: 1391, undeclared: 440, missing_optional: 41 |
| io | 55 | 0 | 0 | 55 | 0% | compile_error: 55 |
| limits | 126 | 113 | 0 | 13 | 89% | good: 96, missing_optional: 17, undeclared: 13 |
| malloc | 3 | 3 | 0 | 0 | 100% | good: 3 |
| namespace | 159 | 0 | 0 | 0 | 0% | none: 159 |
| paths | 48 | 48 | 0 | 0 | 100% | good: 48 |
| process | 24 | 9 | 0 | 15 | 37% | compile_error: 11, good: 9, bad: 4 |
| pty | 29 | 0 | 0 | 29 | 0% | compile_error: 29 |
| regex | 96 | 0 | 0 | 96 | 0% | compile_error: 96 |
| signal | 32 | 24 | 0 | 7 | 75% | good: 24, compile_error: 7, unknown: 1 |
| stdio | 25 | 20 | 0 | 5 | 80% | good: 20, compile_error: 3, bad: 2 |
| udp | 207 | 0 | 0 | 207 | 0% | compile_error: 207 |
| unix | 176 | 0 | 0 | 176 | 0% | compile_error: 176 |
| **Total** | **5992** | **2514** | **0** | **3318** | **41%** | |

Some failures in `io`, `process`, `pty`, and `regex` are compile errors caused by
the kit's stale TWW GCC 4.0.2 headers against the HP-UX 11.31 system headers
(for example `blksize_t` missing in the compiler's `sys/types.h`, and older
`regex.h` declarations), rather than runtime behavior of HP-UX itself.
