# relinker

## add Functional

- [Referenced data tables](../../../core/relinker/relinker/src/analysis/ReferencedDataTables.cpp) - in images without `PT_SCE_DYNLIBDATA`, bytes outside the unwind functions that no scan accepts are taken as data from a `LEA` target when every path from there ends at an invalid instruction, without a return, jump, call, system call or interrupt, up to the next address that a branch, RIP-relative operand, relocation, dynamic symbol or unwind function names. Code without an unwind entry after such a table that only a self-relative offset names is not scanned or converted, unless it holds a system call with a constant number, which is refused. A table with a path that reaches a return, jump or call before an invalid instruction still fails the relink, as does the rest of one that code refers to inside, and an image whose table ends do not settle in eight passes. No title is known to hold such a table.
