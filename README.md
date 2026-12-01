# libSceNKWebKit NID naming harvest (PR GODOSTROYER/AnyPS5#26)

- unknown.txt: placeholder -> NID (475, from Export.cpp APS5_EXPORT lines with Unknown).
- cxx/: libc++ 18 overlay = /usr/lib/llvm-18/include/c++/v1/__config with cxx/__config.patch applied (abi_tag("__sce_v2") on the inline namespace) + __config_site with _LIBCPP_ABI_NAMESPACE __sce_v2.
- setup.py S REV: header lists (WTF, JSC, WebCore+PAL, WebKit C API; platform dirs excluded by regex), flat include dirs, forwarding dirs.
- gencfg.py SRCROOT OUT: cmakeconfig.h from WebKitFeatures.cmake + OptionsPlayStation.cmake (ENABLE_EXPERIMENTAL_FEATURES off); copied to <rev>-gen/ps.h without pragma.
- harv.py S REV LIST OUT ps 4: libclang 18, -std=c++17 (c++20 for the pin via CXXSTD), -U__linux__ -D__FreeBSD__=12, -DWTF_PLATFORM_PLAYSTATION=1, -include ps.h -include {WebCore|JavaScriptCore}/config.h; missing includes stubbed empty; generated headers NOT generated.
- m.py S files...: ctor C1/C2, dtor D0/D1/D2 variants, _ZThn8.._ZThn1032 and _ZTv0_n8.._n392 thunks for virtuals, class _ZTV/_ZTI/_ZTS and implicit special members.
- hits*.tsv: per revision (c55364d5, 73a35b43, 41412390, 80f77e94 pin). ren.tsv: 113 union; ren2.tsv: 78 renamed; culprits.txt: 35 dropped for open-PR conflicts.
