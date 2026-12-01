# AnyPS5: apply the fix round to the open upstream PRs (laptop)

Work in `Z:\Projects\Codecaps\savedata-windows-test\AnyPS5`. Don't change code. Don't push, except in step 1. Don't mark anything ready and don't post anything; I do that myself.

## Step 0: fetch the bodies
Run `git fetch https://github.com/GODOSTROYER/AnyPS5 notes/upstream-bodies`. FETCH_HEAD must contain `out/28549.md`.

For each file used below, save `git show FETCH_HEAD:out/<PR>.md` to `..\ub\out-<PR>.md` as UTF-8 without a BOM. Use Python, never PowerShell `>`.

## Step 1: push the #28571 fix
Only do this if I said "push 28571" when I gave you this prompt.

The fix is an add-only commit that resolves its debt conflict with #28549 and #28570.
1. Run `git fetch https://github.com/GODOSTROYER/AnyPS5 review/28571-fix`. FETCH_HEAD must start with `be7618e372`.
2. Confirm that its parent is `a3eec7cf47`.
3. Run `git push https://github.com/GODOSTROYER/AnyPS5 be7618e372c2288a04da2ddfb660bf6ee1d790a0:refs/heads/upstream/icu-name-placeholders-sce-v2`.

## Step 2: check the heads
Run `gh pr view <PR> --repo boykopovar/AnyPS5 --json headRefOid --jq .headRefOid` for each PR. It must start with the SHA below. If it doesn't, skip that PR's body and tell me.

| PR | Expected head | Body file |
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
| 28571 | be7618e372 (after step 1; otherwise skip it) | out/28571.md |
| 28572 | c262ff733f | out/28572.md |
| 28573 | 74a5c2ea94 | out/28573.md |
| 28575 | 0fa06e1f8f | out/28575.md |
| 28576 | db497592a1 | out/28576.md |
| 28577 | 0204749b89 | out/28577.md |
| 28578 | 342c55e97d | out/28578.md |
| 28579 | 11cf82676d | out/28579.md |

## Step 3: overlap on the new heads
Some bodies say the overlap "needs a rerun on the new head". For each of those PRs:
1. Fetch the PR head into a local ref, e.g. `git fetch https://github.com/GODOSTROYER/AnyPS5 <branch>:refs/remotes/fork/<branch>`.
2. Run `python tools/pr_overlap.py --branch fork/<branch> --repo boykopovar/AnyPS5 --head-repo GODOSTROYER/AnyPS5`.
3. Replace the sentence that says a rerun is needed with a one-sentence summary of the new result.

If the result shows "Same exports" with any PR other than the stale #14144, #14340 and #14443, stop and show me.

## Step 4: apply the bodies and the one title
For each PR:
1. `python tools/check_conventions.py --title "<current title>" --body ..\ub\out-<PR>.md` must pass.
2. Then run `gh pr edit <PR> --repo boykopovar/AnyPS5 --body-file ..\ub\out-<PR>.md`.

Exception for #28551: use the new title in step 4.1, and run `gh pr edit 28551 --repo boykopovar/AnyPS5 --title "feat(libSceOpusDec): name the multistream exports and implement their argument checks" --body-file ..\ub\out-28551.md`.

## At the end
Give me a table with one row per PR: head OK?, overlap result, body applied?

Also list the replies to post, from `git show FETCH_HEAD:out/reply-28558.md` and the reply texts in my chat. Don't post them.
