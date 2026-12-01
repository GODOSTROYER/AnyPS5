### What

Stacked on #17 (`upstream/webrtc-name-unknown-exports`), which is stacked on #<upstream of upstream/webrtc-packet-socket>; this PR's own change is the last commit. Implements eight `libwebrtc` exports whose mangled names (recovered in #17) show short M134 bodies that are identical at M125 and M137:

| Export | NID | Behaviour |
|---|---|---|
| `webrtc::AudioEncoder::ReclaimContainedEncoders()` | `qli1Cjz9UIo` | returns an empty `rtc::ArrayView<std::unique_ptr<AudioEncoder>>` (`return nullptr;`) in RAX:RDX, without reading the encoder |
| `webrtc::IceCandidateTypeToString(IceCandidateType)` | `SGDTMkzQm78` | `host`, `srflx`, `prflx`, `relay` for 0 to 3, as an `absl::string_view` in RAX:RDX pointing at static read-only data |
| `absl::EqualsIgnoreCase(absl::string_view, absl::string_view)` | `DdAZMMuUzBg` | size check, then `memcasecmp` with ASCII-only folding (`A` to `Z`); bytes above 0x7F compare exactly |
| `webrtc::SdpAudioFormat::SdpAudioFormat(absl::string_view, int, size_t)` | `qGXgWFIHHgk` | name copied into the 40-byte guest string, empty parameters |
| `... (absl::string_view, int, size_t, const CodecParameterMap&)` | `VfqMb0eRCr0` | same, parameters cloned with `SdpFormatStorage.hpp`'s `CloneMap` |
| `... (absl::string_view, int, size_t, CodecParameterMap&&)` | `OnkJ4kSZYkk` | same, parameters taken as libc++'s map move constructor does (an empty source is left untouched) |
| `webrtc::AudioDecoder::ParseResult::ParseResult(uint32_t, int, std::unique_ptr<EncodedAudioFrame>)` | `vzyzE1cN1b8` | on the existing 16-byte model; the `unique_ptr` arrives by invisible reference (Itanium ABI, non-trivial destructor), is moved from and left null for the caller to destroy; `RTC_DCHECK_GE(priority, 0)` is left out as in a release build |
| `rtc::LogSink::OnLogMessage(absl::string_view, LoggingSeverity)` | `SsXGM-KrjHo` | ignores the severity and calls vtable slot 7, `OnLogMessage(absl::string_view)` (two destructors, then the overloads in declaration order; LogMessage.cpp already uses slots 3 and 8 of the same table) |

Out-of-range `IceCandidateType`: upstream's switch (M125, M134 and M137) has no `default` and no `RTC_CHECK_NOTREACHED()`, so any other value runs off the end of a non-void function, which is undefined behaviour. What the console returns is unknown, so other values throw `std::invalid_argument`, and the debt fragment says so.

Code layout: five new files (`src/AudioEncoderReclaim.cpp`, `src/IceCandidateType.cpp`, `src/EqualsIgnoreCase.cpp`, `src/SdpAudioFormatConstructors.cpp`, `src/AudioDecoderParseResult.cpp`), each with its upstream notice and a link to the pinned commit (abseil's Apache 2.0 notice for `EqualsIgnoreCase`, linked at M134's `third_party` pin `d212a714`). The `LogSink` overload sits next to the existing `LogLineRef` overload in `src/LogMessage.cpp` so that it reuses its `SinkSlot` vcall helper. `include/AudioEncoder.hpp` gains the 16-byte `WebRtcAudioEncoderPointerView`; `Api.hpp` gets typed declarations for the eight and `Export.cpp` loses their stubs.

ABI assumptions, all recorded in `docs/dev/debt/changes/feat-webrtc-named-trivial-exports.md`: `absl::string_view` (= `std::__sce_v2::string_view`) and `rtc::ArrayView` are a pointer followed by a size and trivially copyable, so they travel in two registers. This holds for libc++ and for MSVC/Dinkumware-style libraries, the two candidates for `std::__sce_v2`, and matches how the module's existing code already reads views. The SdpAudioFormat constructors reuse the existing libc++-style map model, with its caveat.

Debt count: the stubs left in `Export.cpp` drop from 77 to 69 (61 named, 8 NID-only; 74 to 66 if the RTCConfiguration PR lands first). Only one fragment may change that entry, so the count is edited in #17's `chore-webrtc-name-unknown-exports.md`, as #<upstream of upstream/webrtc-packet-socket> and #18498 did with the fragment pending before them.

Skipped:
- `ParseSigned` (`uWpaQ5UuMwQ`) and `ParseFloatingPoint<float>` (`IEo8FXYcE8c`) return `std::optional` by value. Whether Sony's `std::__sce_v2::optional<long long>` / `optional<float>` is trivially copyable, and so comes back in RAX:RDX (or packed into RAX for `float`) rather than through a hidden result pointer, can't be pinned: no module binary is available to read the return sequence, and `std::__sce_v2` is not plain libc++ (its `std::string` is 40 bytes). The module already assumes a register-passed `optional<int64_t>` elsewhere, but only as an unverified assumption, so these two stay stubs.
- The other `LogSink` overloads (`pMv17ToRoH8`, `Z9NAPHRBMEI`, `DqwPN50HkI4`) build a `std::string` and are left for a follow-up.

### Tested
<!-- OS, title or homebrew, what was checked. "Not tested" is a valid answer. A performance change: the summary lines of main and of this PR from the same machine and scene, with the traces attached, captured as the Performance report issue form describes. -->
Results below were recorded during development; the full build was not rerun after the final rebase.

Ubuntu 24.04 (x86-64, GCC 13.3), Release with `-DBUILD_TESTING=ON`, on top of #17: `ninja -C build -j3` of the 112 `tests/guest_webrtc_*` targets and `ctest --test-dir build -R guest_webrtc -j3`: 136/136 passed in 1.8 s. The six new tests together take 0.33 s:

- `guest_webrtc_audio_encoder_reclaim`: empty view for a filled and a null encoder, encoder bytes unchanged, and RAX:RDX both zero through a `unsigned __int128` call.
- `guest_webrtc_ice_candidate_type`: the four strings (size, bytes, terminating NUL, stable pointer), the RAX/RDX split through a `unsigned __int128` call, and throws for -1, 4, `INT_MIN` and `INT_MAX`.
- `guest_webrtc_equals_ignore_case`: case folding, non-letters 0x40/0x60 and 0x5B/0x7B, Latin-1 0xC4/0xE4, embedded NUL, null empty views, different sizes with unreadable or null data (false, no read), a 1000-byte compare across chunks with a late difference, a call through a four-scalar function pointer, unreadable bytes at a page guard throwing, and errno kept.
- `guest_webrtc_sdp_audio_format_constructors`: inline, heap (`size | 15`) and empty names; a call through a scalar function pointer; a four-node tree with a 4200-byte value cloned and moved (no allocation, source reset, parent relinked); empty maps; null, read-only and overlapping arguments, unreadable names and a malformed map throwing with the format untouched and no leaks; a mid-clone allocation failure that frees everything.
- `guest_webrtc_audio_decoder_parse_result`: the move, then the existing destructor deleting the moved frame; a null frame, a negative priority and a reference that aliases `frame`; null and read-only result or reference throwing with nothing written; errno kept.
- `guest_webrtc_log_sink_string_view`: forwarding of pointer and size to slot 7 through a three-scalar slot function, for any severity and an empty view; a null sink, vtable or slot throwing.

`python3 tools/check_conventions.py` (all checks passed), `python3 tools/debt_fold.py --check`, and `python3 core/libs/tests/test_public_headers.py --audit-only` pass. `python3 tools/progress.py --module libwebrtc`: 326/412 (79.13%) before, 334/412 (81.07%) after.

`tools/pr_overlap.py` could not reach the GitHub API; an offline check of the heads of the 2384 open pull requests (refs fetched 2026-12-01) found 13 that touch `core/libs/prx/libwebrtc`; none implements or renames any of these eight NIDs or names.

Not run on a console or with a title.

### Checklist
<!-- Rules behind each item: https://github.com/boykopovar/AnyPS5/blob/main/CONTRIBUTING.md -->
- [x] Based on current `main`; no other open PR implements the same functions
- [x] One topic per PR; follow-ups go in a new PR
- [x] No comments in code except [technical debt](https://github.com/boykopovar/AnyPS5/blob/main/docs/dev/CONVENTIONS.md) and the licence notice of code adapted from upstream (see AGENTS.md)
- [x] Unimplemented paths throw (`NotImplemented_nid_no_patch`); silent stubs are listed under Silent stubs in their library's [technical debt](https://github.com/boykopovar/AnyPS5/tree/main/docs/dev/debt) file
- [x] No notes, investigation `.md` files or images added to the repository (attach them to this PR)
- [x] New third-party code is a submodule built from source
- [x] Generic behaviour, not specific to one title
- [x] Depends on: #17
- [x] Fixes: none
- [x] Unblocks: none
- [x] GPUs tested: n/a
- [x] AI-assisted: yes

<sub>Written with Claude Opus 5.5 (Claude Code).</sub>

Signed-off-by: Arnav Bule <94260402+GODOSTROYER@users.noreply.github.com>
