# Status: PR review/test brief for boykopovar/AnyPS5 #28557, #28558, #28568, #28576 (PAUSED)

Completion: about 40% of the brief.

Done:
- Fetched upstream main fc294cbbb5 and each PR head. Merged each locally into main; all merge cleanly.
- Ran three of the four checks on each merge.
- Finished the in-depth review of all four PRs.

Not done:
- The main build (stopped at step 9881/12969, 0 failures).
- No ctest run yet (main or any merge).
- No fixes, no comments posted.

## Per PR

| Step | #28557 | #28558 | #28568 | #28576 |
|---|---|---|---|---|
| Head / branch | 86f78b5795 feat/npmanager-named-exports | 6e67b6c1b0 feat/nkwebkit-complete-partials | 79daa5776c upstream/libcinternal-locale-leftovers | 7d35b3b4c4 upstream/jsc-wtf-text |
| Merge into main | clean | clean | clean | clean |
| Build (merge) | not started | not started | not started | not started |
| ctest merge / main | not run | not run | not run | not run |
| check_conventions | pass | pass | pass | pass |
| debt_fold --check | pass | pass | pass | pass |
| public headers --audit-only | pass | pass | pass | pass |
| pr_overlap | blocked | blocked | blocked | blocked |
| Review | done: no findings | done: no findings | done: no findings | done: 1 note for owner |
| Fixes | none needed | none needed | none needed | none (owner's call) |
| Comment | drafted, not posted | drafted, not posted | drafted, not posted | drafted, not posted |

pr_overlap is blocked because it needs the GitHub API for boykopovar/AnyPS5.

Main baseline build: Release, BUILD_TESTING=ON, Ubuntu 24.04, GCC 13.3, ccache. Paused at step 9881/12969 with 0 failures. No ctest yet.

## Review results

- #28557: all 16 NIDs recomputed with tools/nid_names.compute_nid; they match. Bodies are unchanged NotImplemented stubs.
- #28558: colour serialization, SecurityOriginData::securityOrigin and canDisplay checked against PS5-WebKit 11.x 80f77e94. The tests can fail.
- #28568:
  - _Fput checked against crt.vc12 f1d4712 xlocnum L1371-1457.
  - _Setgloballocale and _Equivalent checked against locale0.cpp and filesys.h.
  - Nothing is left dangling after the numpunct<char> destructor removal.
  - One proposed debt-text change was rejected after verification.
- #28576:
  - Checked against WebKit c55364d53f97, PS5-WebKit 80f77e94 and ICU 78.1/68.2.
  - Note for the owner, not fixed (wording/pin choice): docs/dev/debt/changes/feat-jsc-wtf-text-break.md:5-6 says the 3.20 break-iterator pool and iterator layouts are unpinned.
  - But c55364d, which feat-jsc-wtf-text-misc.md pins, declares all of them:
    - openLatin1UTextProvider: UTextProviderLatin1.h:41
    - TextBreakIterator(StringView, Mode, const AtomString&): TextBreakIterator.h:86
    - acquireLineBreakIterator / releaseLineBreakIterator: TextBreakIterator.h:202-203
    - LineBreakIteratorPool::sharedPool: LineBreakIteratorPoolICU.h:44

## Blockers

1. No GitHub API/push access to boykopovar/AnyPS5 in this cloud session: the attach was denied by the auto-mode classifier. Because of that:
   - `gh pr comment` on upstream cannot run here.
   - tools/pr_overlap.py cannot run here.
2. Paused by fleet request. Builds and ctest still need about 1-2 h for main, plus incremental rebuilds and four more full ctest runs.

## Next step on resume

1. Resume the main build: `cmake --build build -- -j5 -k 0` in /home/user/anyps5, with CCACHE_DIR=/home/user/.ccache.
2. Run `ctest --test-dir build --timeout 120 -j4` on main.
3. For each PR: `git checkout --detach refs/merge/<n>`, rebuild, run ctest, and diff the failures against main.
4. Post the comments. This needs upstream API access, or post them from another session.
