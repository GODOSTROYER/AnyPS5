# AnyPS5: file the reviewed publication branches upstream (laptop), round 2

Work in `Z:\Projects\Codecaps\savedata-windows-test\AnyPS5`. My fork is GODOSTROYER/AnyPS5, and upstream is boykopovar/AnyPS5. Don't change any code. Don't push anything. Every PR below comes from a reviewed `upstream/*` publication branch on my fork: one clean commit by Arnav Bule, with a Signed-off-by line.

These PRs are already filed, so never file them again: #28525, #28549, #28550, #28551, #28552, #28556, #28557 and #28558. They were filed from other branch names, so the `--head` check below doesn't catch them.

Upstream allows me 20 open PRs, drafts included. With the 8 above, there is room for 12. The list below is in priority order. File from the top and stop when the open count reaches 20. The rest wait until some of my PRs merge.

Rules for every PR:
- File every PR as a draft (`--draft`).
- Before each `gh pr create`, run `gh pr list --repo boykopovar/AnyPS5 --author GODOSTROYER --state open --json number --jq length`. Stop when it reaches 20, and tell me which PRs were left.
- Skip any branch that already has an upstream PR (`gh pr list --repo boykopovar/AnyPS5 --author GODOSTROYER --state all --head <branch>`). Also skip any PR whose title matches one of my open upstream PRs.
- Check the fork head first with `git ls-remote https://github.com/GODOSTROYER/AnyPS5 refs/heads/<branch>`. If it doesn't start with the SHA prefix listed below, skip that PR and tell me.
- Bodies:
  - Run `git fetch https://github.com/GODOSTROYER/AnyPS5 notes/upstream-bodies`.
  - Save `git show FETCH_HEAD:pub/<body file>` to `..\ub\<body file>` as UTF-8 without a BOM. Use Python or `[IO.File]::WriteAllText`, never PowerShell `>`.
  - Use each body exactly as saved, except for the substitutions in the "Before filing" column.
- After any substitution:
  - `Select-String -Path <file> -Pattern '#<|#(15|17|23)\b'` must print nothing.
  - `python tools/check_conventions.py --title "<title>" --body <file>` must pass.
- Then run `gh pr create --repo boykopovar/AnyPS5 --base main --head GODOSTROYER:<branch> --draft --title "<title>" --body-file ..\ub\<body file>`.

## File in this order
| # | Branch | SHA prefix | Body file | Before filing | Title |
|---|---|---|---|---|---|
| 1 | `upstream/webrtc-packet-socket` | `814850b1cc` | `fork-15.md` | – | `feat(libwebrtc): implement Network and AsyncPacketSocket teardown on a sigslot model` |
| 2 | `upstream/nkwebkit-k2-webcore-values` | `7f23be406b` | `fork-21.md` | – | `feat(nkwebkit): implement WebCore value-object exports` |
| 3 | `upstream/jsc-wtf-text` | `004384d24d` | `fork-5.md` | – | `feat(jsc): implement WTF text, atom string, stack trace and temporary file exports` |
| 4 | `upstream/kernel-sys-posix` | `22694a6672` | `fork-29.md` | – | `feat(kernel): implement named ksem and rtld_printf from FreeBSD 11.4` |
| 5 | `upstream/libcinternal-locale-leftovers` | `c9741fb873` | `fork-20.md` | – | `feat(libSceLibcInternal): implement locale and facet leftovers` |
| 6 | `upstream/icu-normalizer2impl-queries` | `c03fc58509` | `fork-16.md` | – | `feat(libSceIcu): implement the Normalizer2Impl, Hangul and normalizer factory queries` |
| 7 | `upstream/icu-char16ptr-stringpiece` | `9356890416` | `fork-8.md` | – | `feat(libSceIcu): implement Char16Ptr, ConstChar16Ptr and inline StringPiece members` |
| 8 | `upstream/webrtc-name-unknown-exports` | `cefeb2024d` | `fork-17.md` | Needs row 1 filed. Replace every `#15` with row 1's upstream number. | `chore(libwebrtc): name 50 exports recovered from their NIDs` |
| 9 | `upstream/icu-name-placeholders-sce-v2` | `a3eec7cf47` | `fork-31.md` | – (already says #28549) | `chore(libSceIcu): name 59 dllexport-emitted placeholder exports` |
| 10 | `upstream/nkwebkit-named-curl-helpers` | `d7889017fd` | `fork-32.md` | – (already says #28556) | `feat(nkwebkit): implement named curl and fast-allocation helpers` |
| 11 | `upstream/webrtc-rtc-configuration-v2` | `a0e2fab081` | `fork-24.md` | – (already says #28550) | `feat(libwebrtc): implement RTCConfiguration lifetime and AudioDeviceBuffer constructor` |
| 12 | `upstream/webrtc-named-trivial-exports` | `1b4bc138ad` | `fork-22.md` | Needs row 8 filed. Replace every `#17` with row 8's upstream number, and `#<upstream of upstream/webrtc-packet-socket>` with row 1's upstream number. | `feat(libwebrtc): implement eight exports made simple by their recovered names` |
| 13 | `upstream/icu-hashtable` | `7a480d2f71` | `fork-9.md` | – | `feat(libSceIcu): implement icu::Hashtable inline exports` |
| 14 | `upstream/audiodec-native-priority` | `82c03066f0` | `fork-7.md` | – | `feat(libSceAudiodec.native): decode with priority and terminate contexts` |
| 15 | `upstream/nkwebkit-jsc-cachepayload` | `1ba6beb223` | `fork-18.md` | – | `feat(libSceNKWebKit): implement JSC::CachePayload` |
| 16 | `upstream/freetype-family-exports` | `60ab65e59b` | `fork-4.md` | – | `feat(libSceFreeTypeOl): implement the smooth-lcd and smooth-lcdv module helpers` |
| 17 | `upstream/jsc-exports` | `4233a172d2` | `fork-3.md` | – | `feat(libSceJsc): implement ScriptCallArgumentHandler operator new and new[]` |
| 18 | `upstream/npcppwebapi-native-vector` | `c95f0cb4d1` | `fork-25.md` | – | `docs(libSceNpCppWebApi): record the unchecked Common::Vector layout reads` |

If a row's parent was not filed, skip that row and continue with the next.

## Replace the bodies of PRs already filed
These are not new PRs and don't use a slot. For each line, save the body file as above, then run `gh pr edit <number> --repo boykopovar/AnyPS5 --body-file ..\ub\<body file>`:
- #28556 ← `fork-26.md`
- #28557 ← `fork-27.md`

Don't touch #28558's body yet; it waits for its review fix.

## At the end
Give me one table: branch → upstream PR URL, or the reason it was skipped. Add the open upstream count.
