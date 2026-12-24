### What
<!-- New tool or workflow change? Say who uses it and for what task. Give one example with the input, steps and result in Tested. -->
AvPlayer drops the audio that comes before the first video frame, both when a movie starts and each time it loops.

- An MP4 whose video track starts 0.5 s after its audio loses the first 427 ms of sound on every pass.
- A WebM movie loses its first Opus packet: 960 samples (20 ms) on the first pass and 648 on later ones.
- An MP4 with both tracks at 0 and no B-frames, or an audio-only `.m4a`, keeps its length, but the first AAC frame decodes wrongly because its priming packet is skipped.

Cause: `seek()` always seeks on FFmpeg's default stream, which is the video. The demuxer lands on the first video keyframe and skips the audio packets before it.

Fix: when the target is not after the first video frame and the audio does not start later than the video, seek to the first audio packet of the enabled track. The existing trimming removes audio before a jump target. If the container has no audio index, or that seek fails, the old seek runs as before. Later targets still use the old seek, so video starts on a keyframe.

Audio is also reopened, not flushed, when playback restarts at the first audio packet. FFmpeg's Opus decoder skips the codec delay only when freshly opened, so without this each later pass would begin with 312 extra samples. This already happened on `main` in a WebM file whose audio starts after its video. If reopening fails, the player reports an error in the same way as for a failed stream change.

No title is known to be affected. It needs a movie with one of the layouts above.

The debt fragment records two gaps that remain: about 20 ms of audio missing after a WebM jump that lands on a video keyframe, and MPEG program streams.

### Tested
Ubuntu 24.04, GCC 13.3, Release build with the project's FFmpeg 7.1.1. Not run: Windows, macOS, a console, a title.

New test `guest_avplayer_leading_audio` checks exact sample counts and values, first audio and video timestamps and video frame counts. It covers pass 0 and later passes for WebM/Opus, an MP4 with video 0.5 s late, a WebM with late video, a WebM with late audio, and starts and jumps before the first video frame.

```
cmake --build build --target guest_avplayer_tests
ctest --test-dir build -R avplayer
```

- `main`: the new test fails with `late video pass 0 audio starts at 427 instead of 0`. The other 12 AvPlayer tests pass.
- This change: all 13 pass. The new test passed 25 times in a row and once with ASan and UBSan on libSceAvPlayer and the test (leak check off).
- Undoing each part makes the new test fail: the seek, the reopen on a loop, the reopen on a jump, and the reopen when audio starts after video.

I also played generated files and compared the sound with `ffmpeg` output of the same file. Samples missing from the start (pass 0 / pass 1):

| File | `main` | This change |
| --- | --- | --- |
| MP4, video 0.5 s late | 20480 / 20480 | 0 / 0 |
| WebM, video 0.5 s late | 24960 / 24648 | 0 / 0 |
| WebM, both at 0 | 960 / 648 | 0 / 0 |
| MKV, H.264 + AAC | 1024 / 1024 | 0 / 0 |

With this change both passes were identical to `ffmpeg` for these, and for MP4 without B-frames, fragmented MP4, Opus in MP4, WebM without cues and audio-only `.m4a`. Video timestamps did not change, so the offset between sound and picture is the same. Jumps to 1000 and 2345 ms gave the same audio position as `main`. The first three files gave the same result over HTTP with range requests.

Merged locally with `main` at `d4408d3655`, which adds the PS4 video row change (cc62549cd1c) to the same file: no conflicts, and all 13 AvPlayer tests pass.

`tools/pr_overlap.py --branch`, 24 Dec 2026, on `e43c8731a8` with `main` at `8208ad24b5`, 865 open PRs: no line conflicts and no shared exports. It could not compare #9834 and #29618, which conflict with `main` themselves. I checked both by hand: #9834 changes only the CMake file here, #29618 adds a Vulkan H.264 decoder and does not touch seeking, looping or audio, and neither gets a new conflict from this change.

### Checklist
<!-- Rules behind each item: https://github.com/boykopovar/AnyPS5/blob/main/CONTRIBUTING.md -->
- [x] Based on current `main`; no other open PR implements the same functions
- [x] One topic per PR; follow-ups go in a new PR
- [x] No comments in code except [technical debt](https://github.com/boykopovar/AnyPS5/blob/main/docs/dev/CONVENTIONS.md) and the licence notice of code adapted from upstream (see AGENTS.md)
- [x] Unimplemented paths throw (`NotImplemented_nid_no_patch`); silent stubs are listed under Silent stubs in their library's [technical debt](https://github.com/boykopovar/AnyPS5/tree/main/docs/dev/debt) file
- [x] No notes, investigation `.md` files or images added to the repository (attach them to this PR)
- [x] New third-party code is a submodule built from source
- [x] Generic behaviour, not specific to one title
- [x] Depends on: none <!-- #PR, or none -->
- [x] Fixes: none <!-- issue it closes as Fixes #N, or none -->
- [x] Unblocks: none <!-- title ID and Game bring-up discussion, e.g. PPSA01325 #3232, or none -->
- [x] GPUs tested: n/a <!-- for AGC, shader recompiler or VideoOut changes: vendor, model, driver and OS of each GPU the GPU tests ran on; otherwise n/a -->
- [x] AI-assisted: yes <!-- yes / no -->

<sub>Written with Claude Opus 5.6 (Claude Code).</sub>

Signed-off-by: Arnav Bule <94260402+GODOSTROYER@users.noreply.github.com>
