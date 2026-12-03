*This project has been created as part of the 42 curriculum by askantar.*

# get_next_line

## Description

`char *get_next_line(int fd);` returns one line per call from a file descriptor (with its `\n`), and `NULL` at the end of the file or on error. Goal: learn static variables, file descriptors, `read()` and memory management.

**`Mandatory`:** one static pointer that reads **one file descriptor at a time**. The saved state is shared, so switching to another fd before the first one is finished is not supported (this is what the bonus solves). `BUFFER_SIZE` must be greater than `0`, otherwise the function returns `NULL`.

**`Bonus`:** one static array that reads several file descriptors at once. Each fd has its own slot, so you can alternate between them. `MAX_OPEN_FD` (default `1048576`) is the **maximum**: an fd must be below this number, otherwise the function returns `NULL`.


## Instructions

- #### Mandatory (BUFFER_SIZE is optional, default 42)
```bash
cc -Wall -Wextra -Werror -D BUFFER_SIZE=42 get_next_line.c get_next_line_utils.c main.c
```

- #### Bonus (MAX_OPEN_FD is optional)
```bash
cc -Wall -Wextra -Werror -D BUFFER_SIZE=42 -D MAX_OPEN_FD=1024 \
   get_next_line_bonus.c get_next_line_utils_bonus.c main.c
```

add this test example into your `main.c`:

```c
#include "get_next_line.h"
#include "get_next_line_bonus.h"
#include <stdio.h>

int main()
{
	int fd = open("file.txt", O_RDONLY);
	char *line;
	
	while ((line = get_next_line(fd)) != NULL)
	{
		printf("%s", line);
		free(line);
	}
	close(fd);
	return (0);
}
```

It also works with standard input (`get_next_line(0)`).

## Algorithm

A static pointer, `leftover`, keeps what was read but not yet returned. Each call to `get_next_line(fd)` checks `fd` and `BUFFER_SIZE`, then uses three helpers:

1. `extract_line`: allocates the read buffer and calls `read_buffer`. It returns `NULL` if `leftover` is empty (end of file).
   - `read_buffer`: calls `read()` and appends each chunk to `leftover` (`ft_strjoin`) until it contains a `\n` or the file ends. On error, it frees everything and returns `NULL`.
2. `get_line`: copies `leftover` up to and including the `\n`. This is the returned line.
3. `get_line` also keeps the rest as the new `leftover` (or `NULL` if empty).

Helpers in `get_next_line_utils.c`: `ft_strjoin`, `ft_strdup`, `fn_line` (finds a character in a string).

**Why this approach:** 
- it reads only what is needed, works with any `BUFFER_SIZE`, and frees every temporary string, so there are no leaks. 
- **Trade-off:** `ft_strjoin` copies all the data read so far at each `read()`. This is fine for normal files, but slow for very long lines with a tiny `BUFFER_SIZE`. I chose it for its simplicity and safety.

**Bonus:** `static char *leftover[MAX_OPEN_FD];` gives each fd its own slot.

## Resources

- `man 2 read`, `man 2 open`
- [Static variables in C — GeeksforGeeks](https://www.geeksforgeeks.org/static-variables-in-c/)
- [File descriptors — Wikipedia](https://en.wikipedia.org/wiki/File_descriptor)
- [File descriptors — Medium](https://medium.com/@tharinduimalka915/linux-file-descriptors-ec945fd36893)

**Use of AI:** AI was used to write and structure this `README.md`. *(explaining a concept and generating test ideas.)*