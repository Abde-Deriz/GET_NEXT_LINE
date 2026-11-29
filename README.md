
## How get_next_line() works

Let's use a concrete example with `BUFFER_SIZE = 50`.

Suppose the file contains:

```text
111111
222222
333333
```

### 1. First call to get_next_line()

`read()` reads the file into `buffer`.

```text
buffer = "111111\n222222\n333333\n"
```

`extract_line()` joins the buffer with the existing leftover:

```c
tmp = ft_strjoin(leftover, buffer);
```

Now:

```text
leftover = "111111\n222222\n333333\n"
```

All three lines are stored in leftover.

### 2. Extract the first line

`get_line()` duplicates the entire leftover:

```c
line = ft_strdup(*leftover);
```

Before inserting the null terminator:

```text
leftover: 111111\n222222\n333333\n\0
line:     111111\n222222\n333333\n\0
```

After `line[i] = '\0'`:

```text
line:     111111\n\0
leftover: 111111\n222222\n333333\n\0
```

The original leftover is unchanged because `ft_strdup()` created a separate allocation.

### 3. Update leftover

```c
tmp = ft_strdup(*leftover + i);
free(*leftover);
*leftover = tmp;
```

Now:

```text
line:     111111\n
leftover: 222222\n333333\n
```

### 4. Second call

The same process happens again:

```text
line:     222222\n
leftover: 333333\n
```

### 5. Third call

```text
line:     333333\n
leftover: NULL
```

### Visual explanation

```mermaid
flowchart TD
    A["File contains 3 lines"] --> B["read()"]
    B --> C["buffer = 111111\\n222222\\n333333\\n"]
    C --> D["extract_line()"]
    D --> E["leftover = all 3 lines"]
    E --> F["get_line()"]
    F --> G["ft_strdup(leftover)"]
    G --> H["Insert \\0 after first newline"]
    H --> I["Return line: 111111"]
    H --> J["Duplicate remaining content"]
    J --> K["leftover = 222222\\n333333\\n"]
    K --> L["Second get_next_line()"]
    L --> M["Return line: 222222"]
    M --> N["leftover = 333333\\n"]
    N --> O["Third get_next_line()"]
    O --> P["Return line: 333333"]
    P --> Q["leftover = NULL"]
```

### Important things to understand

- `extract_line()` reads and accumulates chunks.
- `get_line()` extracts only the first line.
- `ft_strdup()` duplicates the entire leftover.
- `line[i] = '\0'` terminates the returned line.
- The remaining content is duplicated into a new leftover.
- Each call returns one line while preserving the remaining content.
