import sys, re

MAP = sys.argv[1]
EXPORT = sys.argv[2]
API = sys.argv[3]

mapping = {}
for line in open(MAP):
    unknown, nid, mangled, _ = line.rstrip("\n").split("\t")
    mapping[unknown] = (nid, mangled)

src = open(EXPORT).read()
api = open(API).read()

for unknown, (nid, mangled) in mapping.items():
    if unknown == "libwebrtcUnknown37":
        continue
    block = (f'APS5_EXPORT("{nid}", {unknown});\n'
             f'int APS5_VABI {unknown}(void) {{\n'
             f'    NotImplemented_nid_no_patch("{nid}");\n'
             f'    return 0;\n'
             f'}}\n')
    assert src.count(block) == 1, unknown
    src = src.replace(block,
                      f'int APS5_VABI {mangled}_nid_postfix(void) {{\n'
                      f'    NotImplemented_nid_no_patch(__func__);\n'
                      f'    return 0;\n'
                      f'}}\n')
    decl = f"int APS5_VABI {unknown}(void);\n"
    assert api.count(decl) == 1, unknown
    api = api.replace(decl, f"int APS5_VABI {mangled}_nid_postfix(void);\n")

nid, mangled = mapping["libwebrtcUnknown37"]
block = (f'APS5_EXPORT("{nid}", libwebrtcUnknown37);\n'
         f'int APS5_VABI libwebrtcUnknown37(void) {{\n'
         f'    return 0;\n'
         f'}}\n')
assert src.count(block) == 1
src = src.replace(block, f'bool APS5_VABI {mangled}_nid_postfix(WebRtcAudioEncoder*, const void*, void*) {{\n'
                         f'    return false;\n'
                         f'}}\n')
decl = "int APS5_VABI libwebrtcUnknown37(void);\n"
assert api.count(decl) == 1
api = api.replace(decl, f"bool APS5_VABI {mangled}_nid_postfix(WebRtcAudioEncoder* encoder, const void* configString, void* eventLog);\n")

open(EXPORT, "w").write(src)
open(API, "w").write(api)
print("renamed", len(mapping))
