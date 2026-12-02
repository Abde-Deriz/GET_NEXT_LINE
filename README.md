*This project has been created as part of the 42 curriculum by <login1>.*

# get_next_line

## Description

**get_next_line** is a C function that returns, one call at a time, a single line read from a file descriptor.

```c
char *get_next_line(int fd);
```

- Each call returns the next line, **including the terminating `\n`**, except for the last line if the file does not end with a newline.
- Returns `NULL` when there is nothing left to read or when an error occurs.
- Works on regular files, standard input, pipes, and any other readable file descriptor.
- The read size is controlled at compile time by `BUFFER_SIZE`.

The goal of the project is to learn about **static variables**, **file descriptors**, `read()`, and **dynamic memory management** (no leaks, no crashes), while respecting the 42 Norm.

### Allowed / forbidden

| Allowed | Forbidden |
|---|---|
| `read`, `malloc`, `free` | `libft`, `lseek()`, global variables |

### Project files

| Part | Files |
|---|---|
| Mandatory | `get_next_line.c`, `get_next_line_utils.c`, `get_next_line.h` |
| Bonus | `get_next_line_bonus.c`, `get_next_line_utils_bonus.c`, `get_next_line_bonus.h` |

### Bonus

- Uses **a single static variable**.
- Handles **multiple file descriptors at the same time**: you can alternate calls on fd 3, 4, 5, then 3 again, without losing the reading state of any of them.
- The bonus header defines a `MAX_OPEN_FD` macro (default `1048576`) which sets the size of the static array of leftovers, indexed by file descriptor.

## Instructions

### Compilation

Mandatory part (the `BUFFER_SIZE` value is adjustable):

```bash
cc -Wall -Wextra -Werror -D BUFFER_SIZE=42 get_next_line.c get_next_line_utils.c main.c
```

Without the flag, the default value defined in `get_next_line.h` (`42`) is used:

```bash
cc -Wall -Wextra -Werror get_next_line.c get_next_line_utils.c main.c
```

Bonus part (optionally override the maximum number of file descriptors):

```bash
cc -Wall -Wextra -Werror -D BUFFER_SIZE=42 -D MAX_OPEN_FD=1024 \
   get_next_line_bonus.c get_next_line_utils_bonus.c main.c
```

`main.c` is your own test program (it is not part of the submission).

### Usage example

```c
#include <fcntl.h>
#include <stdio.h>
#include "get_next_line.h"

int main(void)
{
	int		fd;
	char	*line;

	fd = open("file.txt", O_RDONLY);
	if (fd < 0)
		return (1);
	while ((line = get_next_line(fd)) != NULL)
	{
		printf("%s", line);
		free(line);
	}
	close(fd);
	return (0);
}
```

Reading from standard input also works: `get_next_line(0)`.

### Testing suggestions

- `BUFFER_SIZE` values of `1`, `42`, `9999`, `10000000`.
- Empty file, file with only `\n`, file without a trailing newline, very long lines, many short lines.
- Standard input, pipes, invalid fd (`-1`, closed fd).
- Memory checks with `valgrind --leak-check=full` or `-fsanitize=address`.
- Bonus: interleaved reads across several open file descriptors.

## Algorithm

### Overview

The function keeps what it has read but not yet returned in a **static pointer** (`leftover`). That string persists between calls, which is what makes it possible to read a file line by line while `read()` only gives fixed-size chunks.

Each call follows three steps:

1. **`extract_line` / `read_buffer` — fill the leftover.**
   A temporary buffer of `BUFFER_SIZE + 1` bytes is allocated. The function calls `read()` repeatedly, null-terminates the chunk, and appends it to `leftover` with `ft_strjoin`. It stops as soon as `leftover` contains a `\n` (checked with `fn_line`) or when `read()` returns `0` (end of file). If `read()` returns `-1` or an allocation fails, everything is freed and `NULL` is returned.
2. **`get_line` — cut the line.**
   The function finds the first `\n` (or the end of the string), duplicates the content and truncates it just after the newline to build the returned line.
3. **Keep the remainder.**
   The part of `leftover` after the newline is duplicated into a new string, the old `leftover` is freed, and the remainder becomes the new `leftover` for the next call. If nothing remains, `leftover` is set to `NULL`.

When `leftover` is empty after reading (nothing left in the file), the function frees it and returns `NULL`.

### Why this approach?

- **Reads as little as possible:** the loop stops as soon as a newline is found, so the file is never read entirely and then split (as required by the subject).
- **Independent of `BUFFER_SIZE`:** the logic does not depend on the chunk size, so it works with `1`, `9999` or `10000000`. A small size means more `read()` calls; a huge size means a large temporary allocation, but the result stays correct. `BUFFER_SIZE <= 0` is rejected and returns `NULL`.
- **Simple and safe memory ownership:** `leftover` is the only persistent allocation. Every temporary string (`buffer`, old `leftover`, failed joins) is freed on every path, including error paths.
- **Correct end-of-file behaviour:** the last line is returned without `\n` if the file does not end with one; subsequent calls return `NULL`.
- **Trade-off:** using `ft_strjoin` re-allocates and copies `leftover` at each read, which is quadratic in the worst case (very long line with a tiny `BUFFER_SIZE`). This was chosen for clarity and robustness over raw performance.

### Bonus: multiple file descriptors

The only change is the static variable:

```c
static char *leftover[MAX_OPEN_FD];
```

Each file descriptor owns its own slot (`leftover[fd]`), so the state of every fd is independent and alternating calls between several fds never mix their content. It is still **one** static variable (an array). The helper functions are identical to the mandatory part.

`MAX_OPEN_FD` is defined in the bonus header (default `1048576`, similar to a typical system limit on open descriptors) and can be overridden with `-D MAX_OPEN_FD=n`.

## Resources

### References

- `man 2 read`, `man 3 malloc`, `man 3 free`
- [Static variables in C — GeeksforGeeks](https://www.geeksforgeeks.org/static-variables-in-c/)
- [File descriptors — Wikipedia](https://en.wikipedia.org/wiki/File_descriptor)
- Valgrind documentation: https://valgrind.org/docs/manual/

### Use of AI

<!-- Fill this section honestly: say which tasks AI was used for and which parts of the project. -->

AI was used for:

- Writing/structuring this `README.md`.
- *(Add any other use here: e.g. explaining a concept, generating test ideas, reviewing edge cases. If AI was not used for something, do not list it.)*

All code was written, tested, and understood by the author(s).