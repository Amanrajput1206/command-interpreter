# mysh — a small Unix shell

A basic Unix shell implemented in C++ directly on top of POSIX syscalls
(`fork`, `execvp`, `pipe`, `dup2`, `waitpid`, `open`) — no subprocess-management
library in between. It supports parsing, running external commands, N-stage
pipelines, and I/O redirection.

## Build & run

Once per machine:

```sh
sudo apt update && sudo apt install -y build-essential
```

Then:

```sh
make            # release build -> build/shell
./build/shell
```

`make debug` builds the same thing with AddressSanitizer/UBSan enabled
(`-fsanitize=address,undefined`) — useful here since fd leaks and double-closes
in the pipe-wiring code are exactly the bug class those tools catch well.

`make clean` removes `build/`.

A non-interactive smoke test can be run with:

```sh
./build/shell < tests/sample_commands.txt
```

## Supported syntax

- Simple commands: `ls -la`
- Pipelines of any length: `ls -la | grep .cpp | wc -l`
- Redirection: `<`, `>`, `>>`, composable with pipes on any stage
  (e.g. `cmd1 < in.txt | cmd2 | cmd3 > out.txt`, or a redirect on a middle
  stage of a pipeline)
- Single and double quoted arguments: `echo "hello world"`

## Known limitations

- No backslash-escape support inside (or outside) quoted strings.
- No command chaining operators — no `;`, `&&`, `||`, and no background jobs
  (`&`). One pipeline per line.
- No shell builtins yet (`cd`, `exit`, `export`) — every command is executed
  via `fork`/`execvp`. There is a dispatch hook (`tryRunBuiltin` in
  `src/executor.cpp`, called at the top of `executePipeline` before any
  `fork()`) left in place for adding these later.
- Ctrl+C currently terminates the shell itself — there is no process-group or
  signal handling yet.

## Design notes

- The tokenizer treats `|`, `<`, and `>` as token boundaries even without
  surrounding whitespace (`ls|wc` tokenizes the same as `ls | wc`).
- `executePipeline` creates all pipes before forking any child, then closes
  every pipe fd in both every child and the parent after wiring, rather than
  closing incrementally. Any lingering copy of a pipe's write end in any
  process prevents downstream readers from ever seeing EOF — closing
  everything unconditionally after the fork loop removes that entire class of
  hang bugs at the cost of a few fds staying open slightly longer than
  strictly necessary.
- Per-stage redirections are applied *after* the pipe `dup2` calls in each
  child, so an explicit `<`/`>`/`>>` always overrides the pipe wiring. This is
  what makes redirects on the first, middle, or last stage of a pipeline
  compose correctly with no special-casing.

## Project structure

```
command-interpreter/
├── Makefile
├── README.md
├── PROJECT_PLAN.md
├── src/
│   ├── main.cpp       # REPL loop only
│   ├── parser.h/.cpp  # tokenizer + pipeline/stage construction
│   └── executor.h/.cpp # fork/pipe/dup2/exec/wait logic
└── tests/
    └── sample_commands.txt
```
