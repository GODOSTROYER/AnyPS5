# libSceIcu

## add Functional

- [icu::Normalizer2Impl static norm16 predicates](../../../core/libs/prx/libSceIcu/Normalizer2ImplStatic.cpp) have no console ABI or behavior verification. `getCCFromNormalYesOrMaybe`, `getCCFromYesOrMaybe`, `isInert`, `isJamoL` and `isJamoVT` take their NIDs from the ICU 68 mangled names and compute only from the `norm16` argument with the `INERT`, `JAMO_L`, `JAMO_VT`, `MIN_NORMAL_MAYBE_YES` and `OFFSET_SHIFT` constants of ICU 68.2 [normalizer2impl.h](https://github.com/unicode-org/icu/blob/84e1f26ea77152936e70d53178a816dbfbf69989/icu4c/source/common/normalizer2impl.h), read no normalization data and so do not depend on the bundled ICU 78 norm16 encoding. `UBool` results are returned as `int8_t`. Closes when: compared with the console.
