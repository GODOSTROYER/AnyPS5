### What

Implements five pending `libwebrtc` exports on one shared model of WebRTC's sigslot (`rtc_base/third_party/sigslot/sigslot.h`, identical at M125, M134 and M137):

- `rtc::Network::~Network()` (D1): frees `ips_`, `key_`, `description_` and `name_`, then destroys `SignalNetworkPreferenceChanged` and `SignalTypeChanged` (each connection is unlinked and freed, then the slot object's stored `signal_disconnect` is called).
- `rtc::AsyncPacketSocket::~AsyncPacketSocket()` (D2): disposes the `AnyInvocable` packet callback through its manager, destroys the close `CallbackListReceivers` (each `UntypedFunction::delete_` in reverse, then the storage; a send in progress throws where `RTC_CHECK` aborts), destroys the four signals in reverse, then the `has_slots<>` base (its stored `disconnect_all`, then any sender nodes left).
- `rtc::AsyncPacketSocket::NotifyPacketReceived(const ReceivedPacket&)`: calls the callback's invoker with its state, the socket and the packet when one is set.
- `libwebrtcUnknown48` (`01K7H6PnH5g`) renamed to `_ZN3rtc18NetworkManagerBaseC2Ev`, `rtc::NetworkManagerBase::NetworkManagerBase()`: writes the existing 272-byte model (empty signals with host `slot_disconnect` and `slot_duplicate`, `ENUMERATION_ALLOWED`, empty vector and map, unspecified addresses, next id 1) and a host vtable group with the upstream slot order.
- `libwebrtcUnknown20` (`t2C2h5xmnms`) renamed to `_ZN3rtc33CopySocketInformationToPacketInfoEmRKNS_17AsyncPacketSocketEPNS_10PacketInfoE`: stores the size, calls `GetLocalAddress` (vtable slot 2) through a hidden result pointer, stores 20, 40 or 0 bytes of IP overhead and frees the returned hostname.

Both renames were checked with `tools/nid_names.py` `compute_nid`, which gives exactly `01K7H6PnH5g` and `t2C2h5xmnms` for those mangled names. Both are post-M125 signatures (M125 has `NetworkManagerBase(const FieldTrialsView*)` and a four-argument `CopySocketInformationToPacketInfo` with `is_connectionless`), which fits the module's M127 to M134 bracket.

Sources: the webrtc-sdk mirror at the pinned M134 commit `8d78f5de6c27b2c793039989ea381f1428fb0100`, compared with its `m125_release` and `m137_release` branches; abseil's `any_invocable.h` for `HasValue() == (invoker_ != nullptr)` and `dispose == 1`. The new files keep the WebRTC notices (and sigslot's public-domain notice) with links to the pinned commit.

`src/NetworkManager.cpp` is not touched (open #28010 edits it); `include/NetworkManager.hpp` now takes its signal struct from the new `include/Sigslot.hpp`. The five stubs leave `Export.cpp`, and its debt entry is recounted from `Export.cpp` after this change: 20 named and 57 NID-only stubs, so `77 exports (57 without a known name, bound by NID)`. That entry is already changed by `docs/dev/debt/changes/feat-libwebrtc-rnn-vad.md`, and `debt_fold.py` refuses a second fragment changing the same entry, so the count is edited there, as #18498 did. Everything new is recorded in `docs/dev/debt/changes/feat-webrtc-packet-socket.md`.

The list and set models assume libc++ (the module's standard library namespace is `std::__sce_v2`), even though the measured guest `std::string` is the 40-byte, capacity-15 layout rather than libc++'s 24-byte one. Whether Sony's fork changed the list and set node layouts is unmeasured, and the debt fragment records this. The WebRTC BSD licence comments in `AsyncPacketSocket.cpp`, `Network.cpp` and `NetworkManagerBase.cpp` are closed with ` */` after the DAMAGE line, as in `SocketAddress.cpp`, so the notices stay verbatim.

Inferred, not measured on a console (all in the debt fragment):

- libc++ `std::list` and `std::set` with inline end nodes: 56-byte signal (list at 16, size at 32, current iterator at 40), 48-byte connection nodes with the slot object at 24, 56-byte `has_slots<>` (`signal_disconnect` at 16, `disconnect_all` at 24, sender set at 32, 40-byte sender nodes).
- `AsyncPacketSocket` is 352 bytes: signals from 56, the close receivers at 280 after an empty `RTC_NO_UNIQUE_ADDRESS` `SequenceChecker` (a build without `RTC_DCHECK_IS_ON`), 64-byte receivers with a 48-byte `UntypedFunction` at 16, and the `AnyInvocable` at 320.
- `GetLocalAddress` is vtable slot 2 (after the two destructor entries of `has_slots_interface`), called with the result pointer first.
- `NetworkManagerBase`'s vtables are a host group with null RTTI, not the undefined data export `nUaORqH85DQ`; its destructor, `GetNetworks` and `GetAnyAddressNetworks` entries throw through `NotImplemented_nid_no_patch`. A derived constructor replaces both vtable pointers before any of them can be reached. The `IPAddress` members' vtable word stays 0, as `SocketAddress` already does.
- The destructors do not make the vtable-pointer stores of the C++ destructor chain, and `Network` does not dispatch the `InterfaceAddress` elements' virtual destructors (a vector element is exactly an `InterfaceAddress`, whose implicit destructor does nothing).
- `slot_duplicate` onto the same target throws where upstream loops forever.
- Both destructors preflight the vector and string shapes, signal links and counts, and required callback pointers exercised by the negative tests before teardown. Those tested invalid cases throw before any free or guest call. Invalid nested receiver or sender data, or a guest callback failure, can still fail during teardown. A close-callback send in progress throws before the packet callback is disposed, where upstream disposes it and then aborts in `RTC_CHECK`.

### Tested
<!-- OS, title or homebrew, what was checked. "Not tested" is a valid answer. A performance change: the summary lines of main and of this PR from the same machine and scene, with the traces attached, captured as the Performance report issue form describes. -->
Runtime results below were recorded during development. The filing review did not rerun the full build.


Ubuntu 24.04, Linux 6.18, GCC 13.3, CMake 3.28, Release build with `-DBUILD_TESTING=ON`: `ctest --test-dir build -R guest_webrtc -j2`: 130/130 passed in 2.4 s (the slowest, `guest_webrtc_thread`, 1.5 s).

A review compiled the real M134 `sigslot.h` against libc++ ABI v1 headers and confirmed every pinned offset (56-byte signal with the list at 16, its size at 32 and the current iterator at 40; 48-byte connection nodes with the slot object at 24; 56-byte `has_slots<>` with `signal_disconnect` at 16, `disconnect_all` at 24 and the sender set at 32); the probe programs (`probe.cc`, `probe2.cc`) can be shared on request. After the licence-comment fix the three new tests were rebuilt and pass (`ctest --test-dir build -R '^guest_webrtc_(network|network_manager_base|async_packet_socket)$'`: 3/3), and `check_conventions.py` and `debt_fold.py --check` pass.

New host tests, each well under a second:

- `guest_webrtc_network`: reverse member order (ips storage, large and heap strings, then the preference signal and the type signal front to back, each node freed before its `signal_disconnect`), an empty network, and malformed vectors and strings, a null slot object, a wrong count, a broken back link and a slot object without `signal_disconnect`, each throwing before anything is freed.
- `guest_webrtc_network_manager_base`: every member against a 0xA5-filled image with the tail bytes untouched, the existing exports on the result, both vtables (offset to top, the three existing exports, `__cxa_pure_virtual` in the two pure slots, no-op `Initialize`, `DumpNetworks` and `set_vpn_list`, throwing destructor and list entries), and the host `slot_disconnect` and `slot_duplicate` on game-style connections (all matching nodes erased, the current iterator advanced, duplicates appended with the old emitter and method, duplicating onto the same target throws).
- `guest_webrtc_async_packet_socket`: the destructor's full call and free order across the callback manager, receivers, four signals, `disconnect_all` and the sender tree; the sender set left empty after its nodes are freed; a `disconnect_all` that empties the set itself; a send in progress, a null manager, malformed receivers, a missing `disconnect_all` and a wrong signal count, each throwing before any call or free; `NotifyPacketReceived` with and without a callback; `CopySocketInformationToPacketInfo` for IPv4, IPv6, unspecified and unknown families with inline, heap and large hostnames, touching only the two fields, and a malformed hostname throwing before the overhead is stored.

`python3 tools/check_conventions.py`, `python3 tools/debt_fold.py --check`, `python3 core/libs/tests/test_public_headers.py --audit-only` and `python3 tools/pr_overlap.py --branch feat/webrtc-packet-socket` pass. The overlap run covered all 2,395 open upstream PRs with upstream `main` at 4a7fd1c405: exit 0, no overlap. `python3 tools/progress.py --module libwebrtc` goes from 321/412 to 326/412 (pending 91 to 86). No title was run.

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
