# AnyPS5: file the reviewed publication branches upstream (laptop)

Work in `Z:\Projects\Codecaps\savedata-windows-test\AnyPS5`. My fork is GODOSTROYER/AnyPS5 and upstream is boykopovar/AnyPS5. Don't change any code. Don't push anything. Every PR below comes from a reviewed `upstream/*` publication branch on my fork: one clean commit by Arnav Bule with a Signed-off-by line.

Rules for every PR:
- File every PR as a draft (`--draft`).
- Upstream allows me at most 20 open PRs. Before each `gh pr create`, check the count with `gh pr list --repo boykopovar/AnyPS5 --author GODOSTROYER --state open --json number --jq length`. Stop when it reaches 20 and tell me which PRs were left.
- Skip any branch that already has an upstream PR (`gh pr list --repo boykopovar/AnyPS5 --author GODOSTROYER --state all --head <branch>`).
- Check the fork head first with `git ls-remote https://github.com/GODOSTROYER/AnyPS5 refs/heads/<branch>`. If it doesn't start with the SHA prefix listed below, skip that PR and tell me.
- Bodies: run `git fetch https://github.com/GODOSTROYER/AnyPS5 notes/upstream-bodies`, then save `git show FETCH_HEAD:pub/<body file>` to `..\ub\<body file>` as UTF-8 without a BOM. Use Python or `[IO.File]::WriteAllText`, never PowerShell `>`. Use each body exactly as saved, except for the dependency substitution in wave 2.
- Then run `gh pr create --repo boykopovar/AnyPS5 --base main --head GODOSTROYER:<branch> --draft --title "<title>" --body-file ..\ub\<body file>`.

## Wave 1: no dependencies, review cleared
| Branch | SHA prefix | Body file | Title |
|---|---|---|---|
| `upstream/webrtc-audio-device-buffer-vptr` | `a9ceac5be2` | `fork-23.md` | `fix(libwebrtc): account for the AudioDeviceBuffer vtable pointer` |
| `upstream/webrtc-packet-socket` | `814850b1cc` | `fork-15.md` | `feat(libwebrtc): implement Network and AsyncPacketSocket teardown on a sigslot model` |
| `upstream/icu-normalizer2impl-queries` | `c03fc58509` | `fork-16.md` | `feat(libSceIcu): implement the Normalizer2Impl, Hangul and normalizer factory queries` |
| `upstream/icu-hashtable` | `7a480d2f71` | `fork-9.md` | `feat(libSceIcu): implement icu::Hashtable inline exports` |
| `upstream/icu-char16ptr-stringpiece` | `9356890416` | `fork-8.md` | `feat(libSceIcu): implement Char16Ptr, ConstChar16Ptr and inline StringPiece members` |
| `upstream/icu-resource-tracer-uprv-free` | `8405d3c489` | `fork-14.md` | `feat(libSceIcu): implement ResourceTracer, uprv_free and utrie_swap` |
| `upstream/icu-name-placeholders` | `5489b97525` | `fork-13.md` | `chore(libSceIcu): name 154 placeholder exports` |
| `upstream/freetype-family-exports` | `60ab65e59b` | `fork-4.md` | `feat(libSceFreeTypeOl): implement the smooth-lcd and smooth-lcdv module helpers` |
| `upstream/jsc-exports` | `4233a172d2` | `fork-3.md` | `feat(libSceJsc): implement ScriptCallArgumentHandler operator new and new[]` |
| `upstream/opusdec-multistream` | `186bf0fdaf` | `fork-6.md` | `feat(libSceOpusDec): name multistream exports and initialize contexts` |
| `upstream/audiodec-native-priority` | `82c03066f0` | `fork-7.md` | `feat(libSceAudiodec.native): decode with priority and terminate contexts` |

## Wave 1b: no dependencies, file only after I confirm their review
The reviewer is still checking this one. Don't file it until I say it's cleared.

| Branch | SHA prefix | Body file | Title |
|---|---|---|---|
| `upstream/jsc-wtf-text` | `004384d24d` | `fork-5.md` | `feat(jsc): implement WTF text, atom string, stack trace and temporary file exports` |

## Wave 2: stacked, after their parent exists upstream
The review has cleared all three. File `upstream/webrtc-rtc-configuration` after `upstream/webrtc-audio-device-buffer-vptr`, and `upstream/webrtc-name-unknown-exports` then `upstream/webrtc-named-trivial-exports` after `upstream/webrtc-packet-socket`.
In each body, replace the fork number on the `- [x] Depends on: #N` line with the parent's upstream PR number. Also replace any other mention of that fork number in the body. The fork-22 body has two fork numbers to replace: `#17` with the upstream number of `upstream/webrtc-name-unknown-exports`, and the placeholder `#<upstream of upstream/webrtc-packet-socket>` with the upstream number of `upstream/webrtc-packet-socket` (the `#15` row below is the parent of fork-17, not of fork-22).

| Branch | SHA prefix | Body file | Parent branch | Fork # to replace (all in the body) | Title |
|---|---|---|---|---|---|
| `upstream/webrtc-rtc-configuration` | `b5e0ac69c8` | `fork-24.md` | `upstream/webrtc-audio-device-buffer-vptr` | `#23` | `feat(libwebrtc): implement RTCConfiguration lifetime and AudioDeviceBuffer constructor` |
| `upstream/webrtc-name-unknown-exports` | `cefeb2024d` | `fork-17.md` | `upstream/webrtc-packet-socket` | `#15` | `chore(libwebrtc): name 50 exports recovered from their NIDs` |
| `upstream/webrtc-named-trivial-exports` | `1b4bc138ad` | `fork-22.md` | `upstream/webrtc-name-unknown-exports` | `#17` (upstream number of `upstream/webrtc-name-unknown-exports`) and `#<upstream of upstream/webrtc-packet-socket>` (upstream number of `upstream/webrtc-packet-socket`) | `feat(libwebrtc): implement eight exports made simple by their recovered names` |

After the substitution, check that no placeholder or fork number is left: `Select-String -Path <file> -Pattern '#<|#(15|17|23)\b'` must print nothing. Then run `python tools/check_conventions.py --title "<title>" --body <file>` on each edited wave 2 body before filing. It must pass.

## Optional: two upstream issues
Run `git fetch https://github.com/GODOSTROYER/AnyPS5 notes/upstream-issues`, then file each file's content with `gh issue create --repo boykopovar/AnyPS5 --title "<title>" --body-file <file>`:
- `issue-1-ios-base-layout.md`: "libc: GuestLocale::IosBase models a 0x40 ios_base; the unversioned facets need the 0x48 Dinkumware layout".
- `issue-2-xstdio-engine.md`: "libSceLibcInternal: reading needed for the Dinkumware formatted-I/O engine (_Printf, _Scanf, _Putfld, _Getfld; _Pft/_Sft layouts)".

## At the end
Give me one table of branch → upstream PR URL (or the reason it was skipped), plus the open upstream count.
