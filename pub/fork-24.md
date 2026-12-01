### What

This branch carries the AudioDeviceBuffer vtable-pointer PR's commit; this PR's own change is the last commit. It touches neighbouring stubs in `Export.cpp` with the libwebrtc naming and follow-up PRs, so whichever lands second rebases and recounts the stub-count entry.

Implements three pending libwebrtc exports from the pinned upstream source ([8d78f5de](https://webrtc.googlesource.com/src/+/8d78f5de6c27b2c793039989ea381f1428fb0100), M134). The member lists were compared with upstream M125 and M137 through the webrtc-sdk mirror, using the upstream parents of its `Update to m125` and `Update to m137` commits so that webrtc-sdk's own patches (`RTCConfiguration::enable_any_address_ports`, `AudioDeviceBuffer::IsPlaying`/`IsRecording`) are excluded. Both classes have the same members at all three revisions; the only differences are `absl::optional` becoming `std::optional` and `MediaConfig::stats_timestamp_with_environment_clock`, which was added after M125 in what had been padding.

- `webrtc::PeerConnectionInterface::RTCConfiguration::RTCConfiguration()` (`= default`) writes every member default of `peer_connection_interface.h` and `media_config.h` into a new 368-byte `WebRtcRtcConfiguration`. The model is built from the existing IceServer, CryptoOptions, 40-byte guest string, IPAddress and optional models, and every offset is pinned with a `static_assert`.
- `webrtc::PeerConnectionInterface::RTCConfiguration::~RTCConfiguration()` (`= default`) destroys the members in reverse order:
  - frees the `vpn_list` storage
  - frees a heap `turn_logging_id`
  - releases each certificate from the last: an atomic `RefCountedNonVirtual` decrement, and on the last reference the existing `RTCCertificate` destructor followed by guest `operator delete`; then frees the storage
  - destroys each IceServer from the last through the existing IceServer destructor, then frees the storage

  Storage is freed with `GuestStringStorage` rules, as in the IceServer model. Before releasing members, the destructor checks the outer vector shapes, `turn_logging_id`, and the readability and alignment of certificate objects. The ten malformed outer-object cases in the new test throw before any release. Nested IceServer contents and certificate identity callbacks are handled by the existing member destructors during teardown.
- `webrtc::AudioDeviceBuffer::AudioDeviceBuffer(TaskQueueFactory*, bool)` follows `audio_device_buffer.cc`:
  - calls the guest `TaskQueueFactory::CreateTaskQueue("AudioDeviceBufferTimer", NORMAL)` through vtable slot 2, with a hidden result pointer
  - initialises `lock_` as `MutexImpl` does (`pthread_mutexattr_init`, `pthread_mutex_init`, `pthread_mutexattr_destroy`)
  - writes every initialiser from `audio_device_buffer.cc`, `buffer.h` and `timestamp_aligner.cc`, including `only_silence_recorded_ = true` and `prev_translated_time_us_ = INT64_MIN`
  - leaves `rec_start_time_` unwritten, as upstream does

This builds on the AudioDeviceBuffer vtable-pointer correction in the PR named on the `Depends on` line. On top of it, this PR:

- adds the full member tail to the model, making the object 336 bytes
- installs a local vtable from the constructor:
  - the complete and deleting destructors are implemented. They delete the task queue through `TaskQueueBase::Delete`, store null, free both sample buffers with guest `operator delete[]` and destroy `lock_`.
  - the six other virtual methods (`SetRecordedBuffer` x2, `SetVQEData`, `DeliverRecordedData`, `RequestPlayoutData`, `GetPlayoutData`) call `NotImplemented_nid_no_patch`.
- drops the "constructor still throws" and "past the modelled prefix" statements from the two existing AudioDeviceBuffer debt entries

The debt fragment records the inferences that are not measured on a console:

- RTCConfiguration:
  - the 368-byte layout and the IceServer container rules
  - byte 1 of `media_config`
  - `enable_any_address_ports` is not modelled
  - vector elements are released from the last
- AudioDeviceBuffer:
  - a build without `RTC_DCHECK_IS_ON` or `AUDIO_DEVICE_PLAYS_SINUS_TONE`
  - the `CreateTaskQueue` result is returned through a hidden pointer
  - `create_detached` is ignored
  - the `RTC_LOG` lines are not emitted
- Both constructors write zeros into padding and into disengaged optional payloads.

### Tested
<!-- OS, title or homebrew, what was checked. "Not tested" is a valid answer. A performance change: the summary lines of main and of this PR from the same machine and scene, with the traces attached, captured as the Performance report issue form describes. -->
Results below were recorded during development; the full build was not rerun after the final rebase.


Linux x86-64, GCC, Release. Built with `-DBUILD_TESTING=ON` and built only the libwebrtc test executables.

- `ctest --test-dir build -R guest_webrtc -j2`: 129/129 passed. The slowest test took 1.6 s.
- New: `guest_webrtc_rtc_configuration` checks:
  - every default at its raw offset in sentinel-filled storage, and that the bytes after the object are untouched
  - destruction of populated servers (heap strings), of certificates at refcount 1 and 2 plus a null entry, of a heap `turn_logging_id` and of `vpn_list`, including the order of the frees and of the identity deletions
  - vectors of 4096 bytes and more, which use the large-allocation rule
  - that ten kinds of malformed input throw before anything is freed
- New: `guest_webrtc_audio_device_buffer_constructor` checks:
  - the factory receives `"AudioDeviceBufferTimer"`, 22 bytes, priority 0
  - every tail default, with `rec_start_time_` left untouched
  - `lock_` is usable, and the existing setters write to the corrected offsets on a constructed object
  - complete and deleting destructors through the vtable, including the freed sample buffers
  - the six virtual methods throw
  - null, unwritable and read-only targets and bad factories throw without calling the factory
- Updated: `guest_webrtc_audio_device_buffer` storage grows to 384 bytes to fit the 336-byte object.
- `python3 tools/progress.py --module libwebrtc`: 321/412 on `main` and on the fix PR, 324/412 with this PR (pending 91 to 88).
- `python3 tools/check_conventions.py`, `python3 tools/debt_fold.py --check` and `python3 tools/pr_overlap.py --branch upstream/webrtc-rtc-configuration` pass.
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
- [x] Depends on: #23
- [x] Fixes: none
- [x] Unblocks: none
- [x] GPUs tested: n/a
- [x] AI-assisted: yes

<sub>Written with Claude Opus 5.5 (Claude Code).</sub>

Signed-off-by: Arnav Bule <94260402+GODOSTROYER@users.noreply.github.com>
