# Naming PS5 NIDs with the `std::__sce_v2` libc++ namespace

The PS5 libc++ inline namespace is `std::__sce_v2`, not `std::__1`, and the namespace carries the ABI tag `__sce_v2`, so functions returning an unmentioned std type mangle with `B8__sce_v2` (e.g. `_ZNK3rtc9IPAddress8ToStringB8__sce_v2Ev`).

Method used for libwebrtc (49 of 57 unknown NIDs named):
- Parse every header of the target library (and its deps) with libclang 18 python bindings, using libc++ headers configured with `cfg/libcxx-sce/__config` (`_LIBCPP_ABI_NAMESPACE __sce_v2` plus `__abi_tag__("__sce_v2")` on that namespace).
- Emit mangled names for every function, ctor (C1/C2), dtor (D0/D1/D2), implicit special member, thunk, vtable, typeinfo and static data member; add explicit template instantiations from `clang -ast-dump=json` of the .cc files that hold them.
- Hash each with `tools/nid_names.py compute_nid` and match against the unknown NIDs.

Scripts here (harvest.py, match.py, rename.py) were written for libwebrtc; adapt paths and include dirs.
