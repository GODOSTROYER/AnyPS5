### What
Implements named POSIX semaphores and `rtld_printf` in libkernel_sys from FreeBSD 11.4, and records why other FreeBSD/POSIX exports there still throw. The dynlib/dl-info and CFI families are separate work. `progress.py --module libkernel_sys` goes from 185 to 188 of 777; libkernel is unchanged at 757/803.

- **Named POSIX semaphores: `ksem_open`, `ksem_close`, `ksem_unlink`** (done). These extend libkernel's existing ksem table (`Semaphore/src/Ksem.cpp`) with a name table, following FreeBSD 11.4 [`uipc_sem.c`](https://github.com/freebsd/freebsd-src/blob/release/11.4.0/sys/kern/uipc_sem.c#L628-L698):
  - the syscall argument order;
  - `O_CREAT`/`O_EXCL`, `EEXIST`, `ENOENT`, `EINVAL` for other flags, a value above `SEM_VALUE_MAX` or a name without a leading `/`, and `ENAMETOOLONG`;
  - the id copied out before the name is read, as FreeBSD does;
  - ids from repeated opens share one semaphore, and `ksem_close` gives `EINVAL` on anonymous ids;
  - after `ksem_unlink`, open ids keep the semaphore and a new `O_CREAT` open makes a fresh one;
  - named and anonymous semaphores share the `SEM_MAX` of 30 (`ENFILE` when it is reached on open);
  - `ksem_destroy` on a named semaphore gives `EINVAL`.

  The name table is per host process, not system-wide like FreeBSD's `ksem_dictionary`. Names are taken as unjailed (full `MAXPATHLEN`), and MAC policy and supplementary groups are not modelled. The debt entry records these gaps.
- **Access check.** `ksem_access` grants the guest's uid 0 under the repository's agreed jail model ([#11216](https://github.com/boykopovar/AnyPS5/pull/11216), already used for `chflags`, `mlock` and `settimeofday`): in a jail, `prison_priv_check` allows the `PRIV_VFS_READ` and `PRIV_VFS_WRITE` that `vaccess` checks. Any other uid gets the read and write bits of the owner, else of the group, else of the others, as `vaccess` picks them. The guest's `getuid` returns 0 today, so only the uid 0 path runs.
- **`rtld_printf`** (implemented; still listed as todo, see below). A port of FreeBSD 11.4 `libexec/rtld-elf/rtld_printf.c`: `rtld_printf` is `rtld_fdprintf(STDOUT_FILENO, ...)` there, so the export runs its `kvprintf` with the 512-byte buffered write to guest descriptor 1. The FreeBSD copyright is kept verbatim, with a link to the pinned commit.
  - Every conversion is ported.
  - It returns 0 and `%n` stores 0, because that `kvprintf` never counts. As in FreeBSD, the character that meets a full 512-byte buffer is dropped.
  - `%b` inputs that FreeBSD itself leaves undefined throw: base 0 (division by zero), a base past the 36-digit table, base 1 with a nonzero value (stack overrun), and a bit number outside 1–32 (undefined shift). That is why `progress.py` still counts it as todo.
- **Investigated and left throwing, with evidence in debt or below:**
  - `amd64_set_fsbase`: guest and host share FS/TLS. The fragment adds a debt entry for it.
  - `profil` with a nonzero scale: needs statclock PC sampling. The fragment adds a debt entry for it.
  - `aio_cancel`: the remaining path needs asynchronous `SI_ASYNCIO` signal delivery with a value, which libkernel's signal model lacks.
  - `__sys_rdup` with a foreign pid: no measured model.
  - `__sys_kqueueex`, `openintr`, `mmap2`: Sony syscalls, not in FreeBSD, and no in-repo definition.
  - The chown family to another owner: `stat` reports owner 0 for every file, and there is no persistent owner store.
  - `lchmod`/`fchmodat` on a symlink: Linux keeps no link mode, and Windows `lstat` reports a fixed 0777.
  - `linkat` of a Windows directory link.
  - Absolute-target `symlink`: needs one guest-space link walker shared by every path call.
  - `revoke` of a character device: device open counts are not modelled.

Overlap: `tools/pr_overlap.py` could not reach the GitHub API here; it will be run before marking this ready. Instead, every open upstream PR was listed through the search API, every `refs/pull/N/head` fetched, and the libkernel_sys diffs of the 26 PRs that touch it grepped against the todo names. None touches a function in this PR. This PR conflicts with the libkernel_sys dynlib-info work (`upstream/libkernel-sys-dynlib-info`, not filed yet) in adjacent `target_sources` lines of `core/libs/prx/libkernel_sys/CMakeLists.txt`. This PR should land first.

### Tested
<!-- OS, title or homebrew, what was checked. "Not tested" is a valid answer. A performance change: the summary lines of main and of this PR from the same machine and scene, with the traces attached, captured as the Performance report issue form describes. -->
Results below were recorded during development; the full build was not rerun after the final rebase.

Linux x86-64, GCC, Release; no title.
- `guest_kernel_sys_ksem`: new named-semaphore cases (arguments, sharing, unlink, permissions under the jail model, the shared limit) pass.
- `guest_kernel_sys_rtld_printf`: every conversion, flushing at 512 and 1100 bytes, and the `%b` throws for base 0, a bit number of 33 and one of 255. Passes.
- `public_headers`: passes.
- `ctest -R kernel`: everything passes except four tests unrelated to this change. Three fail with `EAFNOSUPPORT` because the container has no IPv6 (`guest_sce_net_kernel_forwards`, `guest_kernel_socket_creation_bounds`, `guest_kernel_sock_names`); `guest_ssl_transport_kernel` was not built.
- `tools/check_conventions.py` and `tools/debt_fold.py --check`: pass.
- Not built on Windows.

### Checklist
<!-- Rules behind each item: https://github.com/boykopovar/AnyPS5/blob/main/CONTRIBUTING.md -->
- [x] Based on current `main`; no other open PR implements the same functions
- [x] One topic per PR; follow-ups go in a new PR
- [x] No comments in code except [technical debt](https://github.com/boykopovar/AnyPS5/blob/main/docs/dev/CONVENTIONS.md) and the licence notice of code adapted from upstream (see AGENTS.md)
- [x] Unimplemented paths throw (`NotImplemented_nid_no_patch`); silent stubs are listed under Silent stubs in their library's [technical debt](https://github.com/boykopovar/AnyPS5/tree/main/docs/dev/debt) file
- [x] No notes, investigation `.md` files or images added to the repository (attach them to this PR)
- [x] New third-party code is a submodule built from source
- [x] Generic behaviour, not specific to one title
- [x] Depends on: none
- [x] Fixes: none
- [x] Unblocks: none
- [x] GPUs tested: n/a
- [x] AI-assisted: yes

<sub>Written with Claude Opus 5.5 (Claude Code).</sub>

Signed-off-by: Arnav Bule <94260402+GODOSTROYER@users.noreply.github.com>
