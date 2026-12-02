# AnyPS5: apply the fix round on GitHub (laptop, primary account)

Work in `Z:\Projects\Codecaps\savedata-windows-test\AnyPS5` with gh logged in as GODOSTROYER. Don't change code. Don't push anything. Don't file new PRs. Steps 2–4 post to boykopovar/AnyPS5 as me; that is intended.

## Step 0: fetch
Run `git fetch https://github.com/GODOSTROYER/AnyPS5 notes/upstream-bodies`. For every file named below, save `git show FETCH_HEAD:<path>` to `..\ub\<file name>` as UTF-8 without BOM (Python, never PowerShell `>`).

## Step 1: bodies (and one title)
For each row, check `gh pr view <PR> --repo boykopovar/AnyPS5 --json headRefOid --jq .headRefOid` starts with the SHA; if not, skip that row and tell me. Then run `python tools/check_conventions.py --title "<current title>" --body ..\ub\<PR>.md` (must pass), then `gh pr edit <PR> --repo boykopovar/AnyPS5 --body-file ..\ub\<PR>.md`.

| PR | Head | Body |
|---|---|---|
| 28549 | dcc8f58006 | out/28549.md |
| 28550 | 8507329779 | out/28550.md |
| 28551 | a1bfd801b0 | out/28551.md |
| 28552 | a4c1e702e4 | out/28552.md |
| 28556 | 36050540b3 | out/28556.md |
| 28557 | 86f78b5795 | out/28557.md |
| 28558 | 8be0b90b55 | out/28558.md |
| 28568 | fad1cb11b2 | out/28568.md |
| 28569 | 06c3d91371 | out/28569.md |
| 28570 | 318f4ba661 | out/28570.md |
| 28571 | be7618e372 | out/28571.md |
| 28572 | c262ff733f | out/28572.md |
| 28573 | 74a5c2ea94 | out/28573.md |
| 28575 | 0fa06e1f8f | out/28575.md |
| 28576 | db497592a1 | out/28576.md |
| 28577 | 0204749b89 | out/28577.md |
| 28578 | 342c55e97d | out/28578.md |
| 28579 | 11cf82676d | out/28579.md |

For #28551 use the new title instead, in both commands: `gh pr edit 28551 --repo boykopovar/AnyPS5 --title "feat(libSceOpusDec): name the multistream exports and implement their argument checks" --body-file ..\ub\28551.md`.

## Step 2: replies
Post each file as a PR comment with `gh pr comment <PR> --repo boykopovar/AnyPS5 --body-file ..\ub\<file>`:
- #28558 ← `out/reply-28558.md` (answers MarcZX10's change request)
- #28549 ← `out/reply-28549.md` (CodeRabbit nit)
- #28551 ← `out/reply-28551.md` (CodeRabbit context-leak note)
- #28552 ← `out/reply-28552.md` (CodeRabbit `utrie_swap` note)

## Step 3: re-request review
`gh pr edit 28558 --repo boykopovar/AnyPS5 --add-reviewer MarcZX10`

## Step 4: mark drafts ready
For each of 28558, 28568, 28569, 28570, 28571, 28572, 28573, 28575, 28576, 28577, 28578, 28579 (NOT 28525):
1. `gh pr checks <PR> --repo boykopovar/AnyPS5`. If any check is failing, skip it and tell me which check failed (pending is fine).
2. `gh pr view <PR> --repo boykopovar/AnyPS5 --json mergeable --jq .mergeable` must not be `CONFLICTING`; otherwise skip and tell me.
3. `gh pr ready <PR> --repo boykopovar/AnyPS5`.
Leave #28525 as a draft.

## At the end
One table: PR | body applied | comment posted | ready | anything skipped and why. Then run `python tools/pr_ready.py --author GODOSTROYER` and paste its output.
