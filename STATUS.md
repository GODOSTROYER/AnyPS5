# Status: #28549, #28571, #28550, #28573 (paused)

Overall: about 45% of the brief. All four reviews are done. The fixes are committed locally but are neither tested nor pushed. No ctest has run yet. No comments are posted.

Main build (upstream/main fc294cbbb5, Release, BUILD_TESTING=ON, Ubuntu 24.04, GCC 13.3): stopped at step 10653 of 12969 when the pause came, with no failures before it. Ninja resumes it incrementally. Main has had no ctest run.

| PR | Build + ctest on the merge | ctest on main | 3 checks | pr_overlap | Review | Fixes | Comment |
|---|---|---|---|---|---|---|---|
| #28549 | not run | not run | pass on the original head merged into main | blocked | done | 2668c214b8, local, untested | drafted, not posted |
| #28571 | not run | not run | pass on the original head merged into main | blocked | done, no findings | 3f5391410f merges the parent, local | drafted, not posted |
| #28550 | not run | not run | pass on the original head merged into main | blocked | done | e598e1336a and abbff30dd8, local, untested | drafted, not posted |
| #28573 | not run | not run | pass on the original head merged into main | blocked | done | e00c234dc2 (merge) and 0d02272dc8, local, untested | drafted, not posted |

Findings:
- #28549: the debt entry at chore-icu-name-placeholders.md:5 does not state the gap first and says the NIDs hash to the functions. It is reworded like #28571's entry. All 154 NIDs match.
- #28571: no findings. All 59 NIDs match and each name is emitted by ICU 68.2.
- #28550: the snapshot test cannot catch a call that also writes false to `playing_` or `recording_`. The setter debt entry also says "every offset moves" under RTC_DCHECK_IS_ON, but the vtable pointer and `main_thread_checker_` stay put. Both are fixed.
- #28573: the RTCConfiguration destructor can throw from the RTCCertificate destructor after it has started releasing, when an identity has no vtable or no deleting destructor. Fixed with an identity check during validation, a test and the debt text. One cosmetic nit is left: AudioDeviceBufferConstructor.cpp:248 reports the destructor's message.

Blockers:
- `pr_overlap.py` and posting comments need GitHub API access to boykopovar/AnyPS5. Attaching that repository with write access was refused in this session, so it needs the owner's permission.
- The pause.

Next steps:
1. Finish the main build and run ctest on main.
2. For each fix head merged into main, rebuild incrementally and run the full ctest suite.
3. Rerun the three checks on each fix head.
4. Check the remote heads with `git ls-remote`, then push fast-forward in this order: #28550, #28573, #28549, #28571.
5. Post the comments.
