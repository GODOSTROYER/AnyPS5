# libSceAppContent

## add Functional

- [sceAppContentDownloadDataGetAvailableSpaceKb during file changes](../../../core/libs/prx/libSceAppContent/Export.cpp) (libSceAppContent) - a file or folder that another thread removes or replaces while the usage is added up counts as 0 KB; what the console reports during such a change is unmeasured. Other host errors throw. On Windows that may include access denied for a file whose deletion is still pending; not reproduced.
