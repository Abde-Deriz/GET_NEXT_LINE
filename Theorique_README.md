# Linux File Descriptors

A **file descriptor (FD)** is an integer that identifies an open file, socket, pipe, or other I/O resource inside a process.

## Schema

Scenario: Process A opens `example.txt` (fd 5) and duplicates it with `dup()` (fd 6). Process B opens the same file separately (fd 3) and has read 120 bytes.

```mermaid
classDiagram
  direction LR

  namespace USER_MODE {
    class ProcessA["Process A"] {
      pid : 1201
      stdin : 0
      stdout : 1
      stderr : 2
      fd : 5 = open example.txt
      fd2 : 6 = dup of fd
    }
    class ProcessB["Process B"] {
      pid : 1305
      fd : 3 = open example.txt
    }
  }

  namespace KERNEL_MODE {
    class FDTableA["FD Table of A"] {
      fd0 : terminal
      fd1 : terminal
      fd2 : terminal
      fd5 : OFD 1
      fd6 : OFD 1
    }
    class FDTableB["FD Table of B"] {
      fd3 : OFD 2
    }
    class OFD1["Open File Description 1"] {
      file_offset : 0
      access_mode : O_RDONLY
      ref_count : 2
      inode_ptr : 131075
    }
    class OFD2["Open File Description 2"] {
      file_offset : 120
      access_mode : O_RDWR
      ref_count : 1
      inode_ptr : 131075
    }
    class Inode["Inode Table entry"] {
      inode_no : 131075
      file_type : regular file
      size : 8192 bytes
      uid : 1000
      gid : 1000
      permissions : 0644
      atime : 2025-01-11 10:30
      mtime : 2025-01-11 10:15
      ctime : 2025-01-11 10:15
      link_count : 1
      direct_ptrs : 8801, 8802
      indirect_ptr : 0
      double_indirect_ptr : 0
      triple_indirect_ptr : 0
      file_name : not stored
    }
  }

  namespace HARDWARE {
    class Disk["Physical Disk"] {
      block 8801 : first 4096 bytes
      block 8802 : last 4096 bytes
    }
  }

  ProcessA --> FDTableA : syscall with fd
  ProcessB --> FDTableB : syscall with fd
  FDTableA --> OFD1 : fd5 and fd6
  FDTableB --> OFD2 : fd3
  OFD1 --> Inode : inode_ptr
  OFD2 --> Inode : inode_ptr
  Inode --> Disk : block pointers
```

## Field Reference

| Structure | Scope | Field | Meaning |
|---|---|---|---|
| **User process** | User mode | `fd` | Integer returned by `open()`; the only thing the program holds |
| **FD Table** | Per process | `fdN` (index) | The FD number |
| | | pointer | Points to an Open File Description |
| **Open File Description (OFD)** | System-wide | `file_offset` | Current read/write position |
| | | `access_mode` | `O_RDONLY`, `O_WRONLY`, or `O_RDWR` |
| | | `ref_count` | How many FDs share this OFD |
| | | `inode_ptr` | Which inode (file) it refers to |
| **Inode** | System-wide | `inode_no` | Unique inode number |
| | | `file_type` | Regular file, directory, symlink, device |
| | | `size` | File size in bytes |
| | | `uid` / `gid` | Owner and group |
| | | `permissions` | Access bits (e.g. `0644`) |
| | | `atime` / `mtime` / `ctime` | Last access / content change / metadata change |
| | | `link_count` | Number of hard links |
| | | direct / indirect / double / triple pointers | Locations of data blocks on disk |
| | | file name | **Not stored**, lives in the directory entry |
| **Physical disk** | Hardware | data blocks | The actual file content |

## Connections

| From | To | Meaning |
|---|---|---|
| Process (user mode) | FD Table | Passes the FD integer through a system call |
| FD number | OFD | Each FD maps to exactly one OFD |
| OFD | Inode | The OFD knows which file it refers to |
| Inode | Disk blocks | Real file content |
| Several FDs | One OFD | `dup()`, `dup2()`, `fork()` (shared offset), e.g. fd5 and fd6 → OFD 1 |
| Several OFDs | One Inode | Separate `open()` calls on the same file (separate offsets), e.g. OFD 1 and OFD 2 → inode 131075 |

## Standard FDs

| FD | Name |
|---|---|
| 0 | stdin |
| 1 | stdout |
| 2 | stderr |

## Lifecycle

1. **open()**: kernel picks a free FD, creates a **new** OFD (offset = 0), links it to the inode.
2. **read()/write()**: FD → OFD (offset) → inode → disk blocks.
3. **close()**: FD freed, OFD ref count decremented; at 0 the OFD is removed and pending data is flushed.

## Notes

- **Terminology:** the "system-wide file table" entry is called an **Open File Description (OFD)**.
- The FD table is **per process**; the OFD and inode tables are **system-wide**.
- User mode only ever sees the **integer**. The tables are kernel data structures.
- An inode **does not store the file name**, only metadata and block pointers.
- Every `open()` call creates a **new** OFD, even for the same file. Sharing only happens through `dup()`, `dup2()`, or `fork()`.
- FDs also represent **sockets, pipes, and devices**, not only files.
- `open()` fails with `-1` and `errno` = `EMFILE` (per-process limit) or `ENFILE` (system-wide limit) when FDs run out.
- File locking (`fcntl`, `flock`) prevents race conditions on shared files.
- Redirection (e.g. `> file`) uses `dup2()` to point FD 1 at another OFD.
- All example values are illustrative; real numbers differ per system.

## Why Questions

**Why is there a user mode / kernel mode split?**
Protection. User programs can't corrupt kernel tables or other processes' files; they must ask the kernel through system calls.

**Why does user mode only get an integer?**
It is a safe, simple handle. The kernel validates it and maps it to the real structures, so the program never holds raw pointers into kernel memory.

**Why is the FD table per process?**
Isolation. FD 3 in Process A is unrelated to FD 3 in Process B.

**Why a separate Open File Description?**
It stores state per *open instance* (offset, mode). In the schema, OFD 1 is at offset 0 while OFD 2 is at offset 120, even though both reach the same file.

**Why is the inode separate from the OFD?**
The inode describes the *file itself* and exists whether or not it is open. The OFD describes one *open session*.

**Why doesn't the inode store the file name?**
Names live in directory entries. This allows several hard links to one inode, which is why the inode keeps a link count.

**Why does the OFD have a reference count?**
Several FDs can share one OFD (fd5 and fd6 share OFD 1). It is only freed when the last one closes.

**Why does each `open()` create a new OFD?**
So each open has an independent offset and access mode.

**Why do `dup`'d FDs affect each other's position?**
They point to the same OFD, so they share one offset.

**Why does the inode have direct, indirect, double, and triple pointers?**
Small files only need direct pointers (fast). Larger files chain through indirect blocks, so the inode stays small while still addressing huge files.

**Why can `open()` fail with EMFILE/ENFILE?**
FD slots are limited per process and system-wide to prevent resource exhaustion.

**Why flush on close?**
To make sure pending data and metadata reach the physical disk.

## References

- Inode in Operating System, GeeksforGeeks
- Understanding Linux Filesystems: Inodes, Block Sizes, and Data Structures, Linux Journal
- Linux File Descriptors [In-Depth Tutorial], GoLinuxCloud

---

# Follow-up Q&A

## 1. Who gives the `inode_no`?

The **filesystem** (for example ext4), not the process and not the generic kernel.

- When a file is created (`open` with `O_CREAT`, `mkdir`, `creat`), the filesystem takes a **free inode** from its inode table (tracked by an inode bitmap) and that slot's number becomes the `inode_no`.
- The number stays the same for the whole life of the file. It is released when `link_count` is 0 **and** no OFD still uses the file.
- It is unique **only inside one filesystem**. A file is globally identified by the pair `(device, inode_no)`, which is why `stat` prints both `Device` and `Inode`.
- A directory entry is the link between the two: **file name → inode_no**.
- For virtual files (pipes, sockets, `/proc`), the kernel generates the inode number itself.

### Filesystem and disk (read this first)

A **filesystem** is the way a storage device organizes files: where data, names, permissions, and sizes are kept, so the OS can find a file again. A raw disk is only a row of bytes. The rule is **one filesystem per formatted partition (or volume)**, not one per disk and not one per directory.

**Who creates it:** you or the installer, by formatting with `mkfs`. This also creates that filesystem's **inode table** and **inode bitmap**.

```bash
sudo mkfs.ext4 /dev/sdb1     # create an ext4 filesystem (with its inode table) on partition sdb1
```

**Example: disks, partitions, and filesystems (illustrative)**

| Disk | Partition | Filesystem | Mounted on | Own inode table? |
|---|---|---|---|---|
| `sda` | `sda1` (500 MB) | `vfat` | `/boot/efi` | Yes |
| `sda` | `sda2` (100 GB) | `ext4` | `/` | Yes |
| `sdb` | `sdb1` (1 TB) | `xfs` | `/data` | Yes |
| none | RAM | `tmpfs` | `/tmp` | Virtual, no disk |
| none | kernel | `proc` | `/proc` | Virtual, no disk |

One disk (`sda`) holds two filesystems here. Each real filesystem has its **own** inode table.

The same layout as a tree. One disk can hold several filesystems, and each has its own inode table:

```text
Disk /dev/sda
├── sda1 (500 MB)  -> filesystem vfat   (own inode table)
└── sda2 (100 GB)  -> filesystem ext4   (own inode table)

Disk /dev/sdb
└── sdb1 (1 TB)    -> filesystem xfs    (own inode table)
```

**Example: which filesystem owns a path?** A directory is a file that lives *inside* a filesystem. It changes only where another filesystem is **mounted** on a directory.

| Path | Filesystem | Why |
|---|---|---|
| `/home/user/example.txt` | ext4 on `sda2` | No mount point on the way, so it stays in `/` |
| `/data/logs/app.log` | xfs on `sdb1` | `/data` is a mount point, everything below it is on `sdb1` |
| `/tmp/cache.bin` | tmpfs (RAM) | `/tmp` is a mount point |

**Example: the same `inode_no` on two filesystems**

| File | Filesystem (device) | `inode_no` | Identified by |
|---|---|---|---|
| `/home/user/example.txt` | `sda2` | 131075 | `(sda2, 131075)` |
| `/data/logs/app.log` | `sdb1` | 131075 | `(sdb1, 131075)`, a different file |

Each filesystem numbers its own inodes, so a file is identified by `(device, inode_no)`.

**Commands**

| Command | Shows |
|---|---|
| `lsblk -f` | Disks, partitions, and their filesystem type |
| `df -hT` | Mounted filesystems, type, size, mount point |
| `df -i` | Inode usage per filesystem (ext4 can run out of inodes while space is free) |
| `findmnt -T <path>` | Which filesystem and mount point a path belongs to |
| `df /home/user` | The filesystem that holds this directory |
| `stat <file>` | `Device` and `Inode` of a file |

**Exceptions:** one filesystem can span several disks (RAID, LVM, Btrfs, ZFS) and is still one filesystem. Some filesystems (XFS, Btrfs) allocate inodes dynamically, while ext4 fixes the inode count at `mkfs`.

**Common filesystem types**

| Type | What it is |
|---|---|
| `ext4` | Default on many distros, general purpose |
| `xfs`, `btrfs` | Other disk filesystems (XFS is common on servers, Btrfs has snapshots) |
| `vfat`, `ntfs` | Windows / USB compatibility |
| `tmpfs` | Lives in RAM |
| `proc`, `sysfs` | Virtual: files that show kernel information (like `/proc/<pid>/fd`) |

**How Linux handles all of them (VFS):** programs call the same `open()`, `read()`, `write()` on every filesystem. The kernel's **VFS (Virtual File System)** layer passes each call to the right driver.

```text
Process:  open("/data/file.txt")
            │
          VFS layer           <- one common interface
        ┌───┼─────┬─────────┐
      ext4  xfs  vfat  ...    <- filesystem drivers
        │    │     │
      sda2  sdb1  sda1        <- the partitions
```

### Inode table, inode, and inode bitmap

Each filesystem (for example one partition) has **one inode table**. The inode table is the **array**, and an **inode is one element (one slot)** of that array. Every file has exactly one inode, whether or not any process has it open. A process has no inodes, only an FD table.

| Piece | What it is |
|---|---|
| **Inode table** | The whole array of fixed-size slots, one per filesystem |
| **Inode** | One slot of the array: `type`, `size`, `links`, `perms`, `uid`, `gid`, timestamps, block pointers |
| **`inode_no`** | The slot number (the index into the array) |
| **Inode bitmap** | One bit per slot: `1` = used, `0` = free. It is the `used` column in the table below |

Small example of one filesystem's inode table. Each row is **one inode (one slot)**, and the `used` column is that slot's inode bitmap bit. The real slot also holds `uid`, `gid`, and the timestamps, which are left out here to keep it narrow.

```text
┌──────────┬──────┬──────────┬──────┬───────┬───────┬────────────┐
│ inode_no │ used │ type     │ size │ links │ perms │ blocks     │
├──────────┼──────┼──────────┼──────┼───────┼───────┼────────────┤
│ 1        │ 1    │ reserved │ -    │ -     │ -     │ -          │
│ 2        │ 1    │ dir      │ 4096 │ 3     │ 0755  │ 7001       │  <- /
│ ...      │      │          │      │       │       │            │
│ 131074   │ 1    │ dir      │ 4096 │ 2     │ 0755  │ 7002       │  <- /home/user
│ 131075   │ 1    │ file     │ 8192 │ 1     │ 0644  │ 8801,8802  │  <- example.txt
│ 131076   │ 0    │ FREE     │ -    │ -     │ -     │ -          │  <- free slot
│ ...      │      │          │      │       │       │            │
└──────────┴──────┴──────────┴──────┴───────┴───────┴────────────┘
```

How to read it:
- **`inode_no 131075`** is one element of the array. It is a regular file of 8192 bytes, 1 name, data in blocks 8801 and 8802.
- **`used = 0`** (slot 131076) means free. The next file created can take this slot.
- `blocks` are the data block pointers, `links` is `link_count`.

A directory is itself a file whose data is a list of `name → inode_no`. This is how a name finds its inode:

```text
Data of directory /home/user  (inode 131074)
┌─────────────┬──────────┐
│ name        │ inode_no │
├─────────────┼──────────┤
│ .           │ 131074   │
│ ..          │ 2        │
│ example.txt │ 131075   │  <- name -> slot
└─────────────┴──────────┘
```

**Creating a file**, step by step:
1. The filesystem scans the inode bitmap for a `0` bit (here, slot 131076).
2. It sets that bit to `1`. The slot number becomes the new file's `inode_no`.
3. It fills the slot: `type`, `perms`, `uid`/`gid`, timestamps, `links = 1`, `size = 0`.
4. It adds a directory entry `name → inode_no` to the parent directory.

**Finding an inode from its number** (ext4 style): the table is split into block groups, so the filesystem computes the position:

```text
group  = (inode_no - 1) / inodes_per_group
index  = (inode_no - 1) % inodes_per_group
offset = index * inode_size            (for example 256 bytes per inode)
```

**Where the inode lives:** the permanent copy is in the **on-disk** inode table. When a file is opened or looked up, the kernel loads that slot into the **in-memory inode cache**, and the OFD's `inode_ptr` points to this cached copy. The "Inode Table" box in the schema above represents these in-memory copies, not a separate structure.

Because each filesystem has its own inode table, the same `inode_no` can appear on two different filesystems. That is why a file is identified by `(device, inode_no)`. When a file is deleted (`links = 0` and no OFD uses it), its bitmap bit returns to `0` and the slot can be reused by a later file.

| Thing | Who assigns it | When |
|---|---|---|
| FD number (`5`) | Kernel | At `open()`, `dup()`, `pipe()`, `socket()`: lowest unused index in the process's FD table |
| OFD | Kernel | At every successful `open()` |
| `inode_no` | Filesystem | When the file is created |
| File name → inode link | Filesystem (directory entry) | When the file or a hard link is created |

## 2. Where are the counts and `stat`?

I read "amount count" as the counts (`ref_count`, `link_count`). There are different counters in different places, and they count different things:

| Counter | Lives in | Counts what | Visible with |
|---|---|---|---|
| `ref_count` (kernel: `f_count`) | **OFD** | How many FDs (in any process) point to this OFD | Not shown by `stat`; only via kernel debugging tools |
| `link_count` (kernel: `i_nlink`) | **Inode** (saved on disk) | How many **names** (hard links) point to this inode | `stat` (Links), `ls -l` (2nd column) |
| In-memory inode count (kernel: `i_count`) | Inode (RAM only) | How many kernel users hold the cached inode (OFDs, directory cache, ...) | Not exposed |
| Sharing count of the table | FD table | Only how many threads share the same FD table (`CLONE_FILES`) | Not exposed |

**`ref_count` is not `link_count`:** if you `rm` a file that is still open, `link_count` becomes 0 (no names left) but the data stays alive because an OFD still points to the inode. The space is freed only when the last FD closes.

### Where is `stat`?

`stat` is a command (and a system call `stat()` / `fstat(fd)`) that **reads the inode**. Everything it prints comes from the inode, not from the FD table or the OFD:

```text
$ stat example.txt
  File: example.txt
  Size: 8192          Blocks: 16         IO Block: 4096   regular file
Device: 801h/2049d    Inode: 131075      Links: 1
Access: (0644/-rw-r--r--)  Uid: ( 1000/ user)   Gid: ( 1000/ user)
Access: 2025-01-11 10:30:00
Modify: 2025-01-11 10:15:00
Change: 2025-01-11 10:15:00
```

| `stat` output | Comes from |
|---|---|
| Size, Blocks, file type | Inode |
| Inode | Inode number (assigned by the filesystem) |
| Links | Inode `link_count` |
| Access (permissions), Uid, Gid | Inode |
| Access / Modify / Change times | Inode `atime` / `mtime` / `ctime` |
| Device | Which filesystem holds the inode |
| File offset, access mode (`O_RDONLY`...), `ref_count` | **Not in `stat`**: these are in the OFD |

`fstat(fd)` takes the path FD → OFD → inode and then reports the inode, so it gives the same data.

## 3. FD table is "per process", so OFD is per what?

All three are **kernel memory**. "Per process" does not mean the process owns it in user space; it means the kernel keeps **one separate instance for each process**. The scopes differ:

| Structure | Kernel struct | One instance per... | Shared between processes? |
|---|---|---|---|
| **FD table** | `struct files_struct` (`task_struct->files`) | **Process** | No. Each process has its own numbering (threads may share one table) |
| **OFD** | `struct file` | **Successful `open()` call** (one "open session") | Yes, only through `fork()`, `dup()`, or passing the FD over a Unix socket |
| **Inode** | `struct inode` | **File** | Yes, every OFD of that file points to it |

So the OFD belongs to **no single process**. It sits in a global kernel pool, and a process only *references* it through an FD table entry. In the schema, Process A and Process B each have their own FD table, but both end up at the same inode, each through its own OFD (their `open()` calls were separate).

## 4. `EMFILE` and `ENFILE` explained

When you call `open()`, `dup()`, `socket()`, `pipe()`, or `accept()`, the kernel needs a free slot. If there is none, the call returns **-1** and sets `errno`:

| Error | errno | Message | Meaning | Limit that was hit |
|---|---|---|---|---|
| `EMFILE` | 24 | Too many open files | **This process** has no free FD number left | Per-process: `RLIMIT_NOFILE` (the soft limit) |
| `ENFILE` | 23 | Too many open files in system | **The whole system** has too many open files (OFDs) | System-wide: `fs.file-max` |

Important details:

- The limit applies to the **FD number range**, `0` to `limit - 1`. `open()` always returns the **lowest unused number**. With a limit of 20, FDs `0..19` exist, and 0, 1, 2 are already used by stdin/stdout/stderr.
- **Everything** uses FDs: files, sockets, pipes, epoll instances, timers. A server with 1000 client connections needs 1000+ FDs.
- The usual real-world cause is an **FD leak**: opening files or sockets and never calling `close()`. Eventually the program hits `EMFILE`.
- `EMFILE` is common. `ENFILE` is rare, because `file-max` is usually very large.

Try it (this output is from a real run):

```bash
python3 - <<'PY'
import resource
resource.setrlimit(resource.RLIMIT_NOFILE, (20, 20))   # soft = hard = 20
files = []
try:
    while True:
        files.append(open('/etc/hostname'))
except OSError as e:
    print(len(files), e.errno, e)
PY
# 17 24 [Errno 24] Too many open files: '/etc/hostname'
```

17 files + the 3 standard FDs = 20 slots used, so the next `open()` fails with `EMFILE` (errno 24). With `strace` you would see:

```text
openat(AT_FDCWD, "/etc/hostname", O_RDONLY) = -1 EMFILE (Too many open files)
```

How to diagnose and fix:

```bash
ls /proc/<pid>/fd | wc -l        # how many FDs the process has open now
lsof -p <pid>                    # what they are (find the leak)
grep "open files" /proc/<pid>/limits   # its soft and hard limits
```

Fix the leak first (close what you open). If the program legitimately needs more, raise the soft limit (see section 6).

## 5. Commands to observe the kernel tables

From user mode you **cannot read the kernel tables directly**, but the kernel exposes **views** of them through system calls and `/proc`. You are not limited to the FD table: you can see the FD table, most OFD fields, and the inode. Only `ref_count` needs kernel debugging tools.

| Command | Shows | Table |
|---|---|---|
| `ls -l /proc/<pid>/fd` | Every FD number and what it points to | FD table |
| `cat /proc/<pid>/fdinfo/<fd>` | `pos` (file offset), `flags` (access mode and open flags, octal), `ino` | OFD (+ inode number) |
| `stat <file>`, `ls -i <file>`, `stat -L /proc/<pid>/fd/<n>` | Inode fields (`inode_no`, size, perms, links, times) | Inode |
| `lsof -p <pid>` or `lsof <file>` | FD, type, device, offset, inode (`NODE`); who has the file open | FD table + OFD + inode |
| `strace -e trace=openat,dup2,close <cmd>` | Each syscall with the FD it returned or the errno | Syscall level |
| `cat /proc/sys/fs/file-nr` | System-wide: allocated file handles, unused (always 0 now), max | OFD pool |
| `cat /proc/sys/fs/file-max` | The `ENFILE` limit | OFD pool |
| `sudo bpftrace`, `crash`, `drgn` | Real kernel struct fields such as `f_count` | All (needs root) |

### Experiment: prove FD, OFD, inode, and `ref_count` behavior

Output below is from a real run (PID and inode numbers will differ on your system).

```bash
echo "hello world, this is example text" > example.txt

exec 3< example.txt          # fd 3 -> new OFD (open #1)
exec 4<&3                    # fd 4 -> dup of fd 3: SAME OFD
exec 5< example.txt          # fd 5 -> new OFD (open #2), same inode

head -c 5 <&3 > /dev/null    # read 5 bytes through fd 3
grep pos /proc/$$/fdinfo/3 /proc/$$/fdinfo/4 /proc/$$/fdinfo/5
```

```text
/proc/97/fdinfo/3:pos:	5      <- fd 3 and fd 4 share one OFD, one offset
/proc/97/fdinfo/4:pos:	5
/proc/97/fdinfo/5:pos:	0      <- fd 5 has its own OFD, its own offset
```

```bash
ls -l /proc/$$/fd                                        # fd 3, 4, 5 all -> example.txt
stat -L -c "inode=%i links=%h" /proc/$$/fd/3 /proc/$$/fd/5
# inode=679937 links=1
# inode=679937 links=1     <- different OFDs, same inode
```

**`ref_count` going down:**

```bash
exec 4<&-                    # close fd 4: OFD 1 ref_count 2 -> 1
head -c 3 <&3 > /dev/null    # fd 3 still works and keeps its offset
grep pos /proc/$$/fdinfo/3   # pos: 8
```

The offset continued from 5 to 8, which proves the OFD was **not** freed when fd 4 closed. Only closing fd 3 as well (`exec 3<&-`) takes `ref_count` to 0 and frees the OFD. The counter itself is not printed by any standard command, so you prove it by behavior (or read `f_count` with a kernel tool).

**`link_count` vs open files:**

```bash
ln example.txt hard.txt
stat -c "%n inode=%i links=%h" example.txt hard.txt
# example.txt inode=679937 links=2
# hard.txt inode=679937 links=2     <- two names, one inode

exec 6< example.txt
rm example.txt hard.txt             # link_count -> 0, but fd 6 still holds the inode
ls -l /proc/$$/fd/6
# /proc/97/fd/6 -> /tmp/example.txt (deleted)
```

### Our terms vs. real kernel names

| In this README | Linux kernel |
|---|---|
| FD table | `struct files_struct` |
| Open File Description (OFD) | `struct file` |
| `file_offset` | `f_pos` |
| `access_mode` / flags | `f_mode` / `f_flags` |
| `ref_count` | `f_count` |
| `inode_ptr` | `f_inode` |
| Inode | `struct inode` |
| `inode_no` | `i_ino` |
| `link_count` | `i_nlink` |

## 6. Why a soft limit and a hard limit?

Every process has two values for its open-file limit (`RLIMIT_NOFILE`):

| | Soft limit | Hard limit |
|---|---|---|
| **Role** | The limit that is **actually enforced** (hitting it gives `EMFILE`) | The **ceiling** the soft limit may be raised to |
| **Who can change it** | The process itself, anywhere from 0 up to the hard limit | Unprivileged: can only **lower** it (irreversible). Root (`CAP_SYS_RESOURCE`) can raise it |
| **Inherited by children** | Yes | Yes |

**Why two values?**

- **Safety by default:** a low soft limit (commonly 1024) stops a buggy program that leaks FDs from eating system resources. It fails early with `EMFILE` instead of exhausting the system.
- **Flexibility without root:** a program that really needs more (a web server, a database) can raise **its own** soft limit, up to the hard limit, with no administrator involved.
- **Admin control:** the administrator sets the hard limit as the maximum any user program may ask for, so one user cannot take the whole system.

The values are layered:

```text
soft limit  <=  hard limit  <=  fs.nr_open (kernel max per process)

All processes together  <=  fs.file-max (system-wide, the ENFILE limit)
```

Commands:

```bash
ulimit -Sn                # show soft limit
ulimit -Hn                # show hard limit
ulimit -Sn 4096           # raise soft limit only (must be <= hard)
grep "open files" /proc/<pid>/limits     # limits of a running process
prlimit --pid <pid> --nofile             # show or change limits of a running process
cat /proc/sys/fs/nr_open                 # kernel ceiling per process
cat /proc/sys/fs/file-max                # system-wide limit
```

> **Careful:** in bash, `ulimit -n 4096` **without** `-S` or `-H` sets **both** soft and hard. Lowering the hard limit as a normal user cannot be undone in that shell. Use `ulimit -Sn` to change only the soft limit.

In C:

```c
struct rlimit rl;
getrlimit(RLIMIT_NOFILE, &rl);       // rl.rlim_cur = soft, rl.rlim_max = hard
rl.rlim_cur = rl.rlim_max;           // raise soft up to the hard limit
setrlimit(RLIMIT_NOFILE, &rl);
```

To make limits permanent: `/etc/security/limits.conf` (`nofile`) for user sessions, or `LimitNOFILE=` in a systemd service file.