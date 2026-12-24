# libSceAvPlayer

## add Functional

- [Audio after a seek](../../../core/libs/prx/libSceAvPlayer/src/Source.cpp) - a seek to a time after the first video frame follows the video stream. In WebM it drops the audio block that straddles the video keyframe, so when the target is on or just after that keyframe about 20 ms of audio is missing. MPEG program streams have no audio index and always seek by the video stream, so audio stored before the first video packet may be lost at the start and on each loop; that case was read from FFmpeg's code and not measured.
