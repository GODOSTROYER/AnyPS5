# Status: webrtc stack (#28575, #28577, #28578) and #28525

Paused on fleet request. Completion: about 45% of the brief. Reviews, fixes and checks are done. The builds and ctest runs are mostly still to do, and nothing is pushed or posted.

Environment: Ubuntu 24.04, GCC 13.3, Release with BUILD_TESTING=ON, lavapipe (Mesa 25.2.8). Upstream main is fc294cbbb5.

| PR | Build | ctest (merge) | ctest (main) | 3 checks | pr_overlap | Review | Fixes | Comment |
|---|---|---|---|---|---|---|---|---|
| #28575 | not yet | not yet | not yet | pass | blocked | done | 98cdc3280b, local, not pushed | not posted |
| #28577 | not yet | not yet | not yet | pass | blocked | done, no findings | merge d99d9e3b12, local, not pushed | not posted |
| #28578 | not yet | not yet | not yet | pass | blocked | done | 9cb2f7b317, 502a25941c, merge f6c55aad3d, local, not pushed | not posted |
| #28525 | not yet | not yet | not yet | pass | blocked | done | none yet; test tightening waits on a run | not posted |

The main build stopped at step 6865 of 12969, with 0 failures. No ctest suite has run yet.

## Findings

### #28575
- **AsyncPacketSocket.cpp:202.** After the packet callback is disposed, only the close receivers were checked again. A signal damaged by disposal therefore throws only after every `delete_` has run, which the debt says cannot happen.
  - Fix: the four signals and `has_slots` are checked again after disposal.
- **Network.cpp:102 and the close-receiver free.** Vectors of 0x1000 bytes or more were freed without the large-allocation header.
  - Fix: the header is checked first, and the free goes through `GuestStringStorage::Deallocate`.
- Three tests cover these.

### #28577
No findings. All 50 renamed NIDs and the 31 data NIDs reproduce with compute_nid.

### #28578
- **Alias and unwritable-map tests.** They passed malformed maps, so the checks they were meant to cover could be deleted without a test failing. They now use well-formed maps, and the debt wording is fixed.
- **EqualsIgnoreCase debt (line 7).** This was MarcZX10's open note. The wording is fixed and a test is added.

### #28525
No code bugs.
- **Debt omission (owner).** The wave-mask-branch debt line leaves out `s_cbranch_vcc[n]z`. That line comes from #28316's commit aa6c79e5bd, so it is for the owner to decide.
- **Possible test tightening.** The test could require at least 2 workgroup barriers. This is not run yet.

## Blockers
- The session has no GitHub API access to boykopovar/AnyPS5: attaching it with write access was denied by the auto-mode permission check. Because of that:
  - `tools/pr_overlap.py` cannot run.
  - `gh pr comment` cannot post.

## Next step
Run chain.sh again. It finishes the main build and runs ctest on main, then rebuilds and runs ctest on each of the four merges. After that:
1. Run the #28525 two-barrier experiment.
2. Run `git ls-remote`, then fast-forward push the webrtc stack.
3. Post the comments, if posting access is granted.
