### What
Docs only; no code changes. The new fragment `feat-npcppwebapi-native-vector.md` records where the `sce::Np::CppWebApi::Common::Vector` exports read a guest layout without checking it, and why `pushBack`, `copyFrom` and `reserve` throw on bodies the module built.

`Vector` members work on host bodies: the ones a title builds through this library's `Vector(LibContext*)` and `pushBack`. For bodies the module built, the measured layouts conflict, and nothing at run time identifies the producing build:
- PPSA09809 reads the element pointers at this+0/+0x10;
- PPSA21564/PPSA23732 (`J03093737`/`J03341606`) and PPSA31544 read them at object +0x18/+0x28.

Offline, module-built bodies do not reach these exports: every `start` fails with `NOT_SIGNED_IN`, and titles that bundle the module run their own copy.

The fragment:
- **Audited members, `## change`:** the existing "`Common::Vector` audited members" entry now says these members follow the bundled module on host bodies. Except for the `Friend` vector, `begin`, `end`, `size`, `empty` and `operator[]` throw on an adopted `Vector<String>`, on a handle this library copied over a non-host object and on a non-host object with a null deleter, and read other non-host vectors unchecked. It also names the conflicting measurements above. The fragment changes this entry and not the general `Common::Vector` entry because the pending `fix-npcpp-native-vector-iterators.md` already changes that one, and `tools/debt_fold.py` refuses two fragments that change the same entry.
- **Functional, `pushBack`, `copyFrom` and `reserve`:** they throw on a `self` or `copyFrom` source whose +0 word is non-zero and not a host body. Growing a body the module built needs the module's allocator. Its free path is recorded, but its allocation path, `pushBack` growth rule and failure code are not, and the host `LibContext` holds no such allocator. The entry also records that `Vector<IntrusivePtr<Leaderboards::V1::User>>(LibContext*)` builds the 0x40-byte inline `RankingUserVector` layout (begin +0x18, end +0x28, references +0x30), and that its `pushBack` treats any `self` as that layout and grows it with the host allocator. Every other vector built through `Vector(LibContext*)` starts as an empty handle that its first `pushBack` makes a host body.
- **Silent stubs, readers on unregistered handles:**
  - `begin`, `end`, `size`, `empty` and `operator[]`, except the `Friend` ones, do not throw on a `self` that is neither a tagged host body nor a handle this library registered, when its +0 and +8 words are both non-zero. They silently take `self`+0 as the first element and `self`+0x10 as the end (the PPSA09809 layout), even for a host-body handle copied outside this library.
  - A non-host vector whose +0 word is zero is taken for an empty handle. `size`/`empty` report empty, `begin`/`end` return null and `copyFrom` copies nothing from it. `copyFrom`, `reserve` and every `pushBack` but the `Leaderboards::V1::User` one write a host body over its +0/+8.
- **Silent stubs, +0x18/+0x28 readers:**
  - The `Vector<IntrusivePtr<SessionManager::V1::Friend>>` readers (`size`, `empty`, `begin`, `end`, `operator[]`) and `Vector<IntrusivePtr<SessionManager::V1::FriendJoinedPlayerSession>>::operator[]` read the element bounds at `self`+0x18/+0x28 for every `self`.
  - The `create` calls of the four `Matches::V1` factories (`JoinMatchRequestFactory`, `LeaveMatchRequestFactory`, `RequestPlayerStatisticFactory`, `RequestTeamMemberStatisticFactory`) copy a vector argument whose +0 word is not a host `IntrusivePtr` body from its +0x18/+0x28 words, and copy nothing when that word is zero.
  - Neither checks the layout, so a vector in the PPSA09809 +0/+0x10 layout is read at the wrong offsets without throwing.

What would settle it: a measurement of PPSA09809's `IntrusivePtr<Vector<...>>::operator->` and reference-count offset, showing whether its `this` is object +0x18; and the module's `pushBack`/`reserve` allocation path.

Note for reviewers: `tools/progress.py` follows helper calls only within one `.cpp`. It counts 110 of these `Vector` members as todo; moving their helpers to another file would count them as done while they still throw or read unchecked on module-built bodies.

`tools/pr_overlap.py` could not reach the GitHub API here; it will be run before marking this ready.

### Tested
<!-- OS, title or homebrew, what was checked. "Not tested" is a valid answer. A performance change: the summary lines of main and of this PR from the same machine and scene, with the traces attached, captured as the Performance report issue form describes. -->
Results below were recorded during development; the full build was not rerun after the final rebase.

- No code changed, so nothing was built.
- `python3 tools/debt_fold.py --check` and `python3 tools/check_conventions.py` pass.
- `progress.py --module libSceNpCppWebApi` is unchanged at 1537/1875.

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
