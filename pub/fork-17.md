### What

Stacked on #15 (`upstream/webrtc-packet-socket`), which names `libwebrtcUnknown20` and `libwebrtcUnknown48` and implements five exports; review and merge that first. This PR's own change is the last commit.

Names 49 of the 57 `libwebrtcUnknownNN` exports that are still bound only by NID (and `libwebrtcUnknown37`, already implemented as a `return 0`), plus the last 11 of the 31 undefined data exports, by matching `tools/nid_names.py` `compute_nid` against mangled names generated from source. A 64-bit NID match confirms each name; nothing is guessed from call sites.

Why earlier searches missed them: the console's standard library is not `std::__1`. Its inline namespace is `std::__sce_v2` (already visible in libc exports such as `_ZNSt8__sce_v26_Winit9_Init_cntE`), and that namespace carries an ABI tag of the same name, so a function that returns a `std` type not named in its parameters gets `B8__sce_v2` after its name (`rtc::IPAddress::ToString()` is `_ZNK3rtc9IPAddress8ToStringB8__sce_v2Ev`). Every std-typed signature in the module, and only those, was among the unknowns. A tagged inline namespace is the pattern of libstdc++'s `std::__cxx11` (`[abi:cxx11]`), not of libc++'s untagged `std::__1`, and the guest `std::string` measured elsewhere in this module is 40 bytes with 15 inline characters, not libc++'s 24, so only the names follow from this, not container layouts.

How the names were generated: every header of the webrtc-sdk tree at the pinned commit `8d78f5de` (M134) and of abseil 20250127 (no inline namespace, `std` string_view/optional) was parsed with libclang 18 against libc++ headers configured with `_LIBCPP_ABI_NAMESPACE __sce_v2` and `__abi_tag__("__sce_v2")` on that namespace. All functions, constructors (C1/C2), destructors (D0/D1/D2), implicit special members, non-virtual and virtual thunks, vtables, typeinfo and static data members were hashed. Explicit template instantiations came from `clang -Xclang -ast-dump=json` of the `.cc` files that hold them. The M125 and M137 release branches of webrtc-sdk were tried for the leftovers.

Changes:
- `Export.cpp` / `include/Api.hpp`: each confirmed `libwebrtcUnknownNN` becomes its mangled `_nid_postfix` name, in place, the way the module declares its other named stubs; all still call `NotImplemented_nid_no_patch(__func__)`.
- `libwebrtcUnknown37` (`Vf6lJz4-bEU`) is `webrtc::AudioEncoder::EnableAudioNetworkAdaptor(const std::string&, RtcEventLog*)`; it keeps its behaviour (returns false, as in upstream `audio_encoder.cc` and the 13.42 body), now with its real signature; `tests/TrivialReturns.cpp` calls it by name.
- Debt: `docs/dev/debt/changes/chore-webrtc-name-unknown-exports.md` changes the unnamed-export count, the 31-data-export entry (all now named, still undefined) and the `Vf6lJz4-bEU` entry. `tools/debt_fold.py` refuses two fragments that change one entry, so the pending changes of those two entries were moved out of `feat-libwebrtc-rnn-vad.md` and `docs-disassembly-constants-measured-1360.md` into this fragment, merged with their text (the PS5 Pro probe of `Vf6lJz4-bEU`), with the count recounted as below. #15's in-place edit of that count in `feat-libwebrtc-rnn-vad.md` is taken over the same way.
- No data export is defined: the module has no pattern for data exports yet.

Count: the entry reads "every function export of `libwebrtc.sprx` from the firmware 13.60 export table that the next section does not implement ... every export throws through `NotImplemented_nid_no_patch`", so it counts the whole-function stubs, which all live in `Export.cpp`. After #15 and this PR, `Export.cpp` has 69 named stubs (`NotImplemented_nid_no_patch(__func__)`) and 8 NID-only ones, so the entry is `77 exports (8 without a known name, bound by NID)`. If the RTCConfiguration PR (upstream/webrtc-rtc-configuration) lands first, it removes three more named stubs, so the entry becomes `74 exports (8 without a known name, bound by NID)`; the two PRs touch neighbouring stubs in `Export.cpp`, so whichever lands second rebases and recounts. #15 alone said 77 (57). The count 115 was the one `feat-libwebrtc-rnn-vad.md` (#18498) wrote from a stale "60 named stubs", while main already had 23 named and 59 NID-only stubs (82); #15 removes 3 named and 2 NID-only stubs (77), and this PR moves 49 from NID-only to named (69 + 8). `tools/progress.py --module libwebrtc` agrees: 412 function exports in the table, 86 not done, of which 77 are these stubs and 9 are partial implementations in `src/` that throw for some inputs and already have their own entries (`Thread::Quit`, `Stop` and `D2`, `KeyParams` C1, `VideoFrame` D1, `VideoFrame::Builder` D1, `AudioFrameOperations::Mute`, `SdpVideoFormat::IsCodecInList`, `VideoDecoderFactory::QueryCodecSupport`). The rnn-vad fragment's change still lands: its target `193 exports (59 without a known name, bound by NID)` is unchanged, and the new count includes its removals. After the move only this fragment changes that entry, and `debt_fold.py --check` passes.

| Export | NID | Name |
|---|---|---|
| `libwebrtcUnknown02` | `tb7+sc1+V88` | `webrtc::Call::Create(CallConfig)` |
| `libwebrtcUnknown03` | `DdAZMMuUzBg` | `absl::EqualsIgnoreCase(absl::string_view, absl::string_view)` |
| `libwebrtcUnknown04` | `RVMa2ePsZR8` | `cricket::MediaTypeToString(MediaType)` |
| `libwebrtcUnknown05` | `Sr1wSrhjO3E` | `cricket::Candidate::ToStringInternal(bool)` |
| `libwebrtcUnknown06` | `qFYB-adjVIM` | `rtc::IPAddress::ToString()` |
| `libwebrtcUnknown07` | `AEjxDisAkPE` | `webrtc::RTCStatsReport::ToJson()` |
| `libwebrtcUnknown08` | `ftP-2ZTa94E` | `webrtc::CreateSessionDescription(SdpType, const std::string &)` |
| `libwebrtcUnknown09` | `uWpaQ5UuMwQ` | `rtc::string_to_number_internal::ParseSigned(absl::string_view, int)` |
| `libwebrtcUnknown10` | `BRiFWS8-Khk` | `cricket::Codec::GetParam(const std::string &, std::string *)` |
| `libwebrtcUnknown11` | `s+XzpKPY7JA` | `rtc::tokenize(absl::string_view, char, std::vector<std::string> *)` |
| `libwebrtcUnknown12` | `IEo8FXYcE8c` | `rtc::string_to_number_internal::ParseFloatingPoint<float>(absl::string_view)` |
| `libwebrtcUnknown13` | `U373Sdo7lsw` | `webrtc::RtpExtension::RtpExtension(absl::string_view, int)` |
| `libwebrtcUnknown14` | `R+hhR9jq4sU` | `webrtc::VideoFrameBuffer::storage_representation()` |
| `libwebrtcUnknown15` | `pMv17ToRoH8` | `rtc::LogSink::OnLogMessage(const std::string &, LoggingSeverity, const char *)` |
| `libwebrtcUnknown16` | `Z9NAPHRBMEI` | `rtc::LogSink::OnLogMessage(absl::string_view, LoggingSeverity, const char *)` |
| `libwebrtcUnknown17` | `SsXGM-KrjHo` | `rtc::LogSink::OnLogMessage(absl::string_view, LoggingSeverity)` |
| `libwebrtcUnknown18` | `DqwPN50HkI4` | `rtc::LogSink::OnLogMessage(absl::string_view)` |
| `libwebrtcUnknown19` | `z-b1v5cik7s` | `rtc::SocketAddress::ToSensitiveString()` |
| `libwebrtcUnknown21` | `GGzOuMbXsGw` | `rtc::ReceivedPacket::ReceivedPacket(rtc::ArrayView<const uint8_t>, const SocketAddress &, std::optional<webrtc::Timestamp>, EcnMarking, DecryptionInfo)` |
| `libwebrtcUnknown22` | `0Uh0ycY9nog` | `webrtc::H264ProfileLevelIdToString(const H264ProfileLevelId &)` |
| `libwebrtcUnknown23` | `EhpYIe91V44` | `webrtc::SdpVideoFormat::SdpVideoFormat(const std::string &, const CodecParameterMap &, const absl::InlinedVector<ScalabilityMode, kScalabilityModeCount> &)` |
| `libwebrtcUnknown24` | `P+3Zbh6lqCo` | `webrtc::VideoBitrateAllocation::ToString()` |
| `libwebrtcUnknown25` | `oPJkGGMqNaw` | `rtc::PlatformThread::SpawnJoinable(std::function<void ()>, absl::string_view, ThreadAttributes)` |
| `libwebrtcUnknown26` | `SGDTMkzQm78` | `webrtc::IceCandidateTypeToString(IceCandidateType)` |
| `libwebrtcUnknown27` | `pH5oyjlfrL0` | `webrtc::field_trial::FindFullName(absl::string_view)` |
| `libwebrtcUnknown28` | `QI9yvWEMEbs` | `rtc::CreateDefaultSocketServer()` |
| `libwebrtcUnknown29` | `uBpjHIuzumQ` | `rtc::Thread::SetName(absl::string_view, const void *)` |
| `libwebrtcUnknown30` | `TmP5kmKawgA` | `rtc::Thread::Thread(std::unique_ptr<SocketServer>)` (C2) |
| `libwebrtcUnknown31` | `ogpyBO3hYSY` | `rtc::Thread::Thread(std::unique_ptr<SocketServer>, bool)` (C2) |
| `libwebrtcUnknown32` | `Y18cti5zQig` | `rtc::Thread::Create()` |
| `libwebrtcUnknown34` | `PEV9t77ljzc` | `webrtc::rtcp::CompoundPacket::Append(std::unique_ptr<RtcpPacket>)` |
| `libwebrtcUnknown35` | `vzyzE1cN1b8` | `webrtc::AudioDecoder::ParseResult::ParseResult(uint32_t, int, std::unique_ptr<EncodedAudioFrame>)` |
| `libwebrtcUnknown36` | `qli1Cjz9UIo` | `webrtc::AudioEncoder::ReclaimContainedEncoders()` |
| `libwebrtcUnknown37` | `Vf6lJz4-bEU` | `webrtc::AudioEncoder::EnableAudioNetworkAdaptor(const std::string &, RtcEventLog *)` |
| `libwebrtcUnknown38` | `qGXgWFIHHgk` | `webrtc::SdpAudioFormat::SdpAudioFormat(absl::string_view, int, size_t)` |
| `libwebrtcUnknown39` | `VfqMb0eRCr0` | `webrtc::SdpAudioFormat::SdpAudioFormat(absl::string_view, int, size_t, const CodecParameterMap &)` |
| `libwebrtcUnknown40` | `OnkJ4kSZYkk` | `webrtc::SdpAudioFormat::SdpAudioFormat(absl::string_view, int, size_t, CodecParameterMap &&)` |
| `libwebrtcUnknown41` | `3hzqH2yWvjU` | `webrtc::FileWrapper::OpenWriteOnly(absl::string_view, int *)` |
| `libwebrtcUnknown42` | `QbtLnp-i47c` | `webrtc::WavReader::WavReader(absl::string_view)` |
| `libwebrtcUnknown46` | `OGFO5SAL9Sg` | `rtc::Network::ToString()` |
| `libwebrtcUnknown47` | `0FWPqLUBGmw` | `rtc::MakeNetworkKey(absl::string_view, const IPAddress &, int)` |
| `libwebrtcUnknown49` | `CwWvzQchcdk` | `rtc::NetworkManagerBase::GetAnyAddressNetworks()` |
| `libwebrtcUnknown50` | `GUP93yoyxE0` | `rtc::NetworkManagerBase::GetNetworks()` |
| `libwebrtcUnknown51` | `57abazv-Yts` | `rtc::NetworkManagerBase::MergeNetworkList(std::vector<std::unique_ptr<Network>>, bool *, NetworkManager::Stats *)` |
| `libwebrtcUnknown52` | `QPwI2zGqqxI` | `rtc::Network::Network(absl::string_view, absl::string_view, const IPAddress &, int, AdapterType)` |
| `libwebrtcUnknown53` | `X8ypYWKrUXE` | `rtc::AsyncTcpListenSocket::AsyncTcpListenSocket(std::unique_ptr<Socket>)` |
| `libwebrtcUnknown54` | `EoYFZeImOJo` | `rtc::RTCCertificateGenerator::GenerateCertificate(const KeyParams &, const std::optional<uint64_t> &)` |
| `libwebrtcUnknown56` | `ratmuLethas` | `webrtc::GetFormatParameter(const SdpAudioFormat &, absl::string_view)` |
| `libwebrtcUnknown57` | `Jq-CaqgT024` | `webrtc::ControllerManagerImpl::Create(absl::string_view, size_t, rtc::ArrayView<const int>, int, size_t, int, int, bool, bool)` |
| `libwebrtcUnknown58` | `HLZgnt-VWOg` | `webrtc::AudioNetworkAdaptorImpl::AudioNetworkAdaptorImpl(const Config &, std::unique_ptr<ControllerManager>, std::unique_ptr<DebugDumpWriter>)` |

Data exports named here (vtables): `+qcl2IzxTzg` `webrtc::I420BufferInterface`, `-ix-knPYqWA` `webrtc::AudioDecoder`, `67nsSkXmJ7E` `webrtc::AudioEncoder`, `7I2xDnqfDV4` `webrtc::VideoDecoder`, `Q+xnDp4KI-s` `webrtc::AudioDeviceGeneric`, `aOOjLmup+u4` `webrtc::VideoEncoder`, `g5USRJNh3bU` `webrtc::VideoFrameBuffer`, `o6LS+08kOUs` `rtc::LogSink`, `oslHzys1vV0` `webrtc::VideoDecoderFactory`, `uxkudCJIYJA` `webrtc::AudioSourceInterface`, `whHm70jlRXw` `webrtc::AudioDecoder::EncodedAudioFrame`. The other 20 were named earlier from LiveKit's prebuilt symbol tables and are reconfirmed by the header harvest.

Still unnamed: no declaration in the M125, M134 or M137 headers matches (with or without `NDEBUG` and the H.264, H.265 and SCTP feature macros), nor any mangled name in the ASTs of 452 M134 `.cc` files (`api`, `audio`, `call`, `common_audio`, `media`, `modules/audio_*`, `p2p`, part of `pc`, `rtc_base`), which include their template instantiations: `libwebrtcUnknown00` `kSchJ+SgltQ`, `01` `Bq9Waszdevs`, `33` `IBOheohLw3g`, `43` `lQyI5UWffS8`, `44` `GMnT0UEJDZY`, `45` `sGIEeW5HLOg`, `55` `7OP9jmeBYaM`, `59` `e9ZbbX3j1iM`.

### Tested
<!-- OS, title or homebrew, what was checked. "Not tested" is a valid answer. A performance change: the summary lines of main and of this PR from the same machine and scene, with the traces attached, captured as the Performance report issue form describes. -->
Results below were recorded during development; the full build was not rerun after the final rebase.

Ubuntu 24.04 (x86-64, GCC 13.3), on top of #15: `cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON`, then `ninja -C build -j3` of the 106 `tests/guest_webrtc_*` targets and `ctest --test-dir build -R guest_webrtc -j3`: 130/130 passed in 1.7 s, including #15's `guest_webrtc_network`, `guest_webrtc_network_manager_base` and `guest_webrtc_async_packet_socket`, and `guest_webrtc_trivial_returns`, which now calls `EnableAudioNetworkAdaptor` by its name and checks that it returns false and leaves the encoder bytes alone.

`python3 tools/check_conventions.py`: all checks passed. `python3 tools/debt_fold.py --check`: passes. All 52 named former unknowns (the 50 here and #15's two) satisfy `compute_nid(name) == NID`.

`python3 tools/pr_overlap.py --branch upstream/webrtc-name-unknown-exports` could not reach the GitHub API; an offline comparison of the heads of the 2384 open pull requests (refs fetched 2026-12-01) against their merge bases with main found 13 that touch `core/libs/prx/libwebrtc`; none renames or implements any of these NIDs or names. One textual overlap: #18503 deletes the `rtcp::Pli` C1 stub right below the renamed `libwebrtcUnknown34` in `Export.cpp`, a conflict for whichever lands second. No other open PR touches the three debt entries.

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
- [x] Depends on: #15
- [x] Fixes: none
- [x] Unblocks: none
- [x] GPUs tested: n/a
- [x] AI-assisted: yes

<sub>Written with Claude Opus 5.5 (Claude Code).</sub>

Signed-off-by: Arnav Bule <94260402+GODOSTROYER@users.noreply.github.com>
