# Custom C Shell

A robust custom shell implementation in C, designed for OSN functionality. It supports standard shell features along with custom built-ins for enhanced navigation and process management.
This shell is POSIX-Compliant.

## Features

### Built-in Commands
- **hop**: Smart directory navigation.
  - `hop <path>`: Change directory to path.
  - `hop ~`: Switch to home directory.
  - `hop -`: Switch to the previous directory.
  - Supports multiple arguments for consecutive hops.
- **reveal**: Enhanced file listing.
  - `reveal`: List files in current directory.
  - `reveal <path>`: List files in specific path.
  - Flags: `-a` (show hidden files), `-l` (long format with details).
- **log**: Command history management.
  - `log`: Display up to 15 most recent commands.
  - `log purge`: Clear the command history.
  - `log execute <index>`: Re-execute a command by its numeric index (1-indexed from most recent).
- **activities**: List all currently running background processes spawned by the shell.
- **ping**: Send signals to processes.
  - `ping <pid> <signal_number>`
- **fg**: Bring a background process to the foreground.
- **bg**: Resume a stopped background process.

### Shell Capabilities
- **System Commands**: Executes standard system executable commands (e.g., `ls`, `grep`, `vim`) via `execvp`.
- **I/O Redirection**:
  - `>`: Output redirection (overwrite).
  - `>>`: Output redirection (append).
  - `<`: Input redirection.
- **Pipes**: Connect commands via `|` (e.g., `reveal | grep .c`).
- **Background Execution**: Run commands in background using `&` (e.g., `sleep 10 &`).
- **Command Chaining**: Execute multiple commands sequentially using `;`.

## Compilation & Usage

The project includes a `Makefile` for easy compilation.

### Build
To compile the project, run:
```bash
make
```

### Run
To start the shell:
```bash
./shell.out
```

### Clean
To remove build artifacts:
```bash
make clean
```
