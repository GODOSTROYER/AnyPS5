### What

`webrtc::AudioDeviceBuffer` is polymorphic. It declares `virtual ~AudioDeviceBuffer()` and virtual `SetRecordedBuffer`, `SetVQEData`, `DeliverRecordedData`, `RequestPlayoutData` and `GetPlayoutData`, and has no polymorphic base, so under the Itanium C++ ABI its object starts with a vtable pointer. The model on `main` (`core/libs/prx/libwebrtc/include/AudioDeviceBuffer.hpp`) put `main_thread_checker_` at offset 0, so every member was 8 bytes early.

Because of this, the sample-rate and channel setters, `RegisterAudioCallback`, and the four start/stop exports wrote over the wrong members of a real object:
- `RegisterAudioCallback` wrote the callback into `task_queue_`.
- `SetRecordingSampleRate` wrote into the low half of `audio_transport_cb_`.
- `StartPlayout` wrote into `play_channels_`.

This PR adds the vtable pointer at 0 and moves every member 8 bytes later:

| member | before | after |
|---|---|---|
| `lock_` | 8 | 16 |
| `task_queue_` | 16 | 24 |
| `audio_transport_cb_` | 24 | 32 |
| sample rates | 32, 36 | 40, 44 |
| channel counts | 40, 48 | 48, 56 |
| `playing_`, `recording_` | 56, 57 | 64, 65 |

The export code uses field names and is unchanged. The test and the two pending debt entries are updated to the corrected offsets. `main_thread_checker_` stays the empty checker of a build without `RTC_DCHECK_IS_ON`, as the existing entry assumes.

Evidence that the class is polymorphic at every revision checked. M93 to M114 are webrtc-sdk release branches. M125 and M137 are the upstream parents of webrtc-sdk's `Update to m125` and `Update to m137` commits, so webrtc-sdk's own patches are excluded. M134 is the pinned commit.

| revision | `virtual ~AudioDeviceBuffer()` | all `virtual` declarations (lines) |
|---|---|---|
| M93 (`9ea05f16`) | [L81](https://github.com/webrtc-sdk/webrtc/blob/9ea05f163f315b74facf9cf98f4f68f793e286e5/modules/audio_device/audio_device_buffer.h#L81) | 81, 100, 102, 103, 106, 107 |
| M104 (`e9b4d8ae`) | [L82](https://github.com/webrtc-sdk/webrtc/blob/e9b4d8ae11755c791d7658cb8b88d671f718aa8c/modules/audio_device/audio_device_buffer.h#L82) | 82, 102, 105, 108, 109, 112, 113 |
| M114 (`dac8015c`) | [L82](https://github.com/webrtc-sdk/webrtc/blob/dac8015ce039c8658706b222746808f01968256b/modules/audio_device/audio_device_buffer.h#L82) | 82, 102, 105, 109, 110, 113, 114 |
| M125 upstream (`8505a983`) | [L87](https://github.com/webrtc-sdk/webrtc/blob/8505a9838ea91c66c96c173d30cd66f9dbcc7548/modules/audio_device/audio_device_buffer.h#L87) | 87, 107, 110, 114, 115, 118, 119 |
| M134 pinned (`8d78f5de`) | [L87](https://webrtc.googlesource.com/src/+/8d78f5de6c27b2c793039989ea381f1428fb0100/modules/audio_device/audio_device_buffer.h#87) | 87, 107, 110, 114, 115, 118, 119 |
| M137 upstream (`cec4daea`) | [L87](https://github.com/webrtc-sdk/webrtc/blob/cec4daea7ed5da94fc38d790bd12694c86865447/modules/audio_device/audio_device_buffer.h#L87) | 87, 107, 110, 114, 115, 118, 119 |

At every revision the first members are `main_thread_checker_`, `lock_`, the task queue and `audio_transport_cb_`. The task queue is an 8-byte `rtc::TaskQueue` at M93 to M114 and an 8-byte `std::unique_ptr<TaskQueueBase, TaskQueueDeleter>` from M125. The layout is still not compared with the console.

### Tested
<!-- OS, title or homebrew, what was checked. "Not tested" is a valid answer. A performance change: the summary lines of main and of this PR from the same machine and scene, with the traces attached, captured as the Performance report issue form describes. -->
Results below were recorded during development; the full build was not rerun after the final rebase.


Linux x86-64, GCC, Release. Built with `-DBUILD_TESTING=ON` and built only the libwebrtc test executables.

- `ctest --test-dir build -R guest_webrtc -j2`: 127/127 passed.
- `guest_webrtc_audio_device_buffer` now checks that each setter and each start/stop export changes only its own field at the corrected offset, and leaves every other byte, including the vtable pointer, untouched.
- `python3 tools/progress.py --module libwebrtc` is unchanged at 321/412, because this corrects exports that are already implemented.
- `python3 tools/check_conventions.py`, `python3 tools/debt_fold.py --check` and `python3 tools/pr_overlap.py --branch upstream/webrtc-audio-device-buffer-vptr` pass. The overlap run covered all 2,395 open upstream PRs with upstream `main` at 4a7fd1c405: no overlap with any open pull request.
- No title or homebrew was run.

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
