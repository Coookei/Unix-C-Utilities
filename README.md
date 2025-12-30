# Unix C Utilities

Two C programs focused on Unix-style systems programming.

## Projects

- `executables`: scans one or more directories (supports colon-separated lists) and lists regular files that are executable by the user.
- `simple-shell`: a minimalist command shell with a prompt, a built-in `cd`, and fork/exec execution for other commands in `/usr/bin`.

## Build

```sh
cmake -S . -B build
cmake --build build
```

## Run

```sh
# Executable finder
./build/executables/executables
./build/executables/executables /bin /usr/bin
./build/executables/executables /bin:/usr/bin

# Simple shell
./build/simple-shell/simple_shell
```
