# AnyPS5: test and file six new PRs (laptop, 24 Dec 2026)

Work in `Z:\Projects\Codecaps\savedata-windows-test\AnyPS5` with my primary GitHub account. Don't change code and don't push. If a PR fails a step, skip that PR, keep its output for the end, and carry on with the others.

The branches are already on `GODOSTROYER/AnyPS5`:

| # | Branch | Head starts with | Title | Body file |
|---|---|---|---|---|
| 1 | `fix/app-archive-copy-buffer` | `8937175b70` | `fix(libc): copy app0.zar files through a heap buffer` | `fix_app-archive-copy-buffer.md` |
| 2 | `fix/avplayer-leading-audio` | `e43c8731a8` | `fix(libSceAvPlayer): keep the audio before the first video frame` | `fix_avplayer-leading-audio.md` |
| 3 | `fix/appcontent-space-scan-race` | `c46f38a04b` | `fix(libSceAppContent): keep the free-space query running when download files vanish` | `fix_appcontent-space-scan-race.md` |
| 4 | `fix/http2-tcp-nodelay` | `e354c91fcf` | `fix(libSceHttp2): send small frames without waiting for a delayed ACK` | `fix_http2-tcp-nodelay.md` |
| 5 | `fix/http2-dns-queue-limit` | `b5c1807877` | `fix(libSceHttp2): do not refuse requests while host lookups are busy` | `fix_http2-dns-queue-limit.md` |
| 6 | `fix/relinker-code-segment-tables` | `c68225af70` | `fix(relinker): accept constant tables referenced from code` | `fix_relinker-code-segment-tables.md` |

## Step 0: fetch and check
1. Run `git fetch https://github.com/GODOSTROYER/AnyPS5 notes/upstream-bodies`. Save every file in `out/r5/` from FETCH_HEAD to `..\ub\r5\` as UTF-8 without a BOM. Use Python, never PowerShell `>`.
2. Fetch the six branches from `GODOSTROYER/AnyPS5` and `main` from `boykopovar/AnyPS5`. Each head must match the table.
3. Run `gh pr list --repo boykopovar/AnyPS5 --author "@me" --state open --limit 50 --json number,headRefName`. Skip a branch that already has an open PR. The limit is 20 open PRs, so stop filing if it is reached.

## Step 1: run the new tests on Windows
One build covers all six:
1. In a separate worktree, check out upstream `main` detached and merge the six branches one after another. This merge stays local. They merged without conflicts on `main` at `d4408d3655`; if a branch conflicts now, abort that merge, skip that PR and tell me.
2. Configure it with WinLibs GCC 15.2, Release and `-DBUILD_TESTING=ON`. BUILD.md has the setup.
3. Build `guest_fiber_app_archive_tests`, `guest_avplayer_tests`, `guest_appcontent_download_usage_tests`, `guest_http2_transport_tests` and `relinker`.
4. Run each pattern with `ctest --test-dir <build> -V -R "<pattern>"`:

| # | Pattern | Tests |
|---|---|---|
| 1 | `^guest_fiber_app_archive_` | 2 |
| 2 | `^guest_avplayer_leading_audio$` | 1 |
| 3 | `^guest_appcontent_download_usage$` | 1 |
| 4 | `^guest_http2_connection_nodelay$` | 1 |
| 5 | `^guest_http2_lookups_` | 5 |
| 6 | `^code_segment_tables$` | 1 |

5. If a test isn't registered or doesn't build on Windows for a reason that is the same on `main`, that is not a failure: leave the body's "Not run: Windows" as it is and say so at the end. If a new test runs and fails, don't file that PR.
6. For each PR whose tests passed, edit its body in `..\ub\r5\`: add one line under `### Tested` with the real result (Windows build, compiler, passed count, "in a local merge of `main` and my six open branches"), and correct the sentence that says Windows was not run. Change nothing else.

## Step 2: file the PRs
For each PR that is left, in the table's order:
1. Check out its branch and run `python tools/check_conventions.py --title "<title>" --body ..\ub\r5\<body file>`. It must pass.
2. `gh pr create --repo boykopovar/AnyPS5 --base main --head GODOSTROYER:<branch> --title "<title>" --body-file ..\ub\r5\<body file>`
3. Read the PR back with `gh pr view <number> --repo boykopovar/AnyPS5 --json headRefOid,title,isDraft,mergeable`. The head must match the table.

PR 6 is on hold until its overlap check finishes. Just before filing it, fetch `notes/upstream-bodies` again and read `out/r5/fix_relinker-code-segment-tables.md` from FETCH_HEAD. File it only if that file has a line starting with `` `tools/pr_overlap.py --branch` ``; use that newer body and apply your Windows edit to it. If the line isn't there, leave PR 6 unfiled and tell me.

Don't add comments, labels or reviewers.

## At the end
Remove the local merge worktree. Give me one table with a row per PR: number and link, head, Windows result, conventions result, mergeable, and anything skipped with the reason.
