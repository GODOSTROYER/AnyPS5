# AnyPS5: file the reviewed publication branches upstream (laptop), round 2

Work in `Z:\Projects\Codecaps\savedata-windows-test\AnyPS5`. My fork is GODOSTROYER/AnyPS5 and upstream is boykopovar/AnyPS5. Don't change any code. Don't push anything. Every PR below comes from a reviewed `upstream/*` publication branch on my fork: one clean commit by Arnav Bule with a Signed-off-by line.

These are already filed. Never file them again: they were filed from other branch names, so the `--head` check below does not catch them.
- #28525
- #28549 (ICU name placeholders)
- #28550 (AudioDeviceBuffer vtable pointer)
- #28551 (OpusDec multistream)
- #28552 (ICU ResourceTracer)
- #28556 (NKWebKit unknown-export names)
- #28557 (NpManager names)
- #28558 (NKWebKit partials)

Rules for every PR:
- File every PR as a draft (`--draft`).
- Upstream allows me at most 20 open PRs. Before each `gh pr create`, check the count with `gh pr list --repo boykopovar/AnyPS5 --author GODOSTROYER --state open --json number --jq length`. Stop when it reaches 20 and tell me which PRs were left.
- Skip any branch that already has an upstream PR (`gh pr list --repo boykopovar/AnyPS5 --author GODOSTROYER --state all --head <branch>`). Also skip any PR whose title matches one of my open upstream PRs.
- Check the fork head first with `git ls-remote https://github.com/GODOSTROYER/AnyPS5 refs/heads/<branch>`. If it doesn't start with the SHA prefix listed below, skip that PR and tell me.
- Bodies:
  - Run `git fetch https://github.com/GODOSTROYER/AnyPS5 notes/upstream-bodies`.
  - Save `git show FETCH_HEAD:pub/<body file>` to `..\ub\<body file>` as UTF-8 without a BOM. Use Python or `[IO.File]::WriteAllText`, never PowerShell `>`.
  - Use each body exactly as saved, except for the dependency substitutions in waves 2 and 3.
- Then run `gh pr create --repo boykopovar/AnyPS5 --base main --head GODOSTROYER:<branch> --draft --title "<title>" --body-file ..\ub\<body file>`.

## Wave 1: no dependencies, review cleared
File these in this order, and stop at 20 open.

| Branch | SHA prefix | Body file | Title |
|---|---|---|---|
| `upstream/webrtc-packet-socket` | `814850b1cc` | `fork-15.md` | `feat(libwebrtc): implement Network and AsyncPacketSocket teardown on a sigslot model` |
| `upstream/nkwebkit-k2-webcore-values` | `7f23be406b` | `fork-21.md` | `feat(nkwebkit): implement WebCore value-object exports` |
| `upstream/jsc-wtf-text` | `004384d24d` | `fork-5.md` | `feat(jsc): implement WTF text, atom string, stack trace and temporary file exports` |
| `upstream/icu-normalizer2impl-queries` | `c03fc58509` | `fork-16.md` | `feat(libSceIcu): implement the Normalizer2Impl, Hangul and normalizer factory queries` |
| `upstream/kernel-sys-posix` | `22694a6672` | `fork-29.md` | `feat(kernel): implement named ksem and rtld_printf from FreeBSD 11.4` |
| `upstream/libcinternal-locale-leftovers` | `c9741fb873` | `fork-20.md` | `feat(libSceLibcInternal): implement locale and facet leftovers` |
| `upstream/icu-hashtable` | `7a480d2f71` | `fork-9.md` | `feat(libSceIcu): implement icu::Hashtable inline exports` |
| `upstream/icu-char16ptr-stringpiece` | `9356890416` | `fork-8.md` | `feat(libSceIcu): implement Char16Ptr, ConstChar16Ptr and inline StringPiece members` |
| `upstream/audiodec-native-priority` | `82c03066f0` | `fork-7.md` | `feat(libSceAudiodec.native): decode with priority and terminate contexts` |
| `upstream/nkwebkit-jsc-cachepayload` | `1ba6beb223` | `fork-18.md` | `feat(libSceNKWebKit): implement JSC::CachePayload` |
| `upstream/freetype-family-exports` | `60ab65e59b` | `fork-4.md` | `feat(libSceFreeTypeOl): implement the smooth-lcd and smooth-lcdv module helpers` |
| `upstream/jsc-exports` | `4233a172d2` | `fork-3.md` | `feat(libSceJsc): implement ScriptCallArgumentHandler operator new and new[]` |
| `upstream/npcppwebapi-native-vector` | `c95f0cb4d1` | `fork-25.md` | `docs(libSceNpCppWebApi): record the unchecked Common::Vector layout reads` |

## Wave 2: stacked on a PR that is already upstream
File these after wave 1, while there is room. Their bodies already name the upstream parent, and each branch sits on the exact commit of that parent, so use the bodies as saved.

| Branch | SHA prefix | Body file | Depends on | Title |
|---|---|---|---|---|
| `upstream/webrtc-rtc-configuration-v2` | `a0e2fab081` | `fork-24.md` | #28550 | `feat(libwebrtc): implement RTCConfiguration lifetime and AudioDeviceBuffer constructor` |
| `upstream/nkwebkit-named-curl-helpers` | `d7889017fd` | `fork-32.md` | #28556 | `feat(nkwebkit): implement named curl and fast-allocation helpers` |
| `upstream/icu-name-placeholders-sce-v2` | `a3eec7cf47` | `fork-31.md` | #28549 | `chore(libSceIcu): name 59 dllexport-emitted placeholder exports` |

## Wave 3: stacked on a wave 1 PR
File each one only after its parent is filed. In each body:
- Replace the fork number on the `- [x] Depends on: #N` line with the parent's upstream PR number, and replace every other mention of that fork number too.
- fork-22 has two numbers to replace:
  - `#17` becomes the upstream number of `upstream/webrtc-name-unknown-exports`.
  - The placeholder `#<upstream of upstream/webrtc-packet-socket>` becomes the upstream number of `upstream/webrtc-packet-socket`.

| Branch | SHA prefix | Body file | Parent branch | Fork # to replace | Title |
|---|---|---|---|---|---|
| `upstream/webrtc-name-unknown-exports` | `cefeb2024d` | `fork-17.md` | `upstream/webrtc-packet-socket` | `#15` | `chore(libwebrtc): name 50 exports recovered from their NIDs` |
| `upstream/webrtc-named-trivial-exports` | `1b4bc138ad` | `fork-22.md` | `upstream/webrtc-name-unknown-exports` | `#17` and `#<upstream of upstream/webrtc-packet-socket>` | `feat(libwebrtc): implement eight exports made simple by their recovered names` |

After every substitution, check each edited body:
- `Select-String -Path <file> -Pattern '#<|#(15|17|23)\b'` must print nothing.
- `python tools/check_conventions.py --title "<title>" --body <file>` must pass.

## Replace the bodies of PRs already filed
These are body edits only, not new PRs. For each line, save the body file as above, then run `gh pr edit <number> --repo boykopovar/AnyPS5 --body-file ..\ub\<body file>`:
- #28556 ← `fork-26.md`
- #28557 ← `fork-27.md`

Do not touch #28558's body yet; it waits for its review fix.

## At the end
Give me one table of branch → upstream PR URL (or the reason it was skipped), plus the open upstream count.
