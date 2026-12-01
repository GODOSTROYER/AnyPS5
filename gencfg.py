import re, sys
src = sys.argv[1]; out = sys.argv[2]
feat = open(src + "/Source/cmake/WebKitFeatures.cmake").read()
ps = open(src + "/Source/cmake/OptionsPlayStation.cmake").read()
vals = {"ENABLE_EXPERIMENTAL_FEATURES": False}
def b(v, env):
    v = v.strip()
    m = re.fullmatch(r"\$\{(\w+)\}", v)
    if m: return env.get(m.group(1), False)
    return v.upper() in ("ON", "TRUE", "1")
for m in re.finditer(r"WEBKIT_OPTION_DEFINE\((\w+)\s+\"[^\"]*\"\s+(PUBLIC|PRIVATE)\s+([^)\s]+)\)", feat):
    vals[m.group(1)] = b(m.group(3), vals)
for m in re.finditer(r"^\s*option\((ENABLE_EXPERIMENTAL_FEATURES)[^)]*\s(ON|OFF)\)", ps, re.M):
    vals[m.group(1)] = b(m.group(2), vals)
for m in re.finditer(r"WEBKIT_OPTION_DEFAULT_PORT_VALUE\((\w+)\s+(PUBLIC|PRIVATE)\s+([^)\s]+)\)", ps):
    vals[m.group(1)] = b(m.group(3), vals)
for m in re.finditer(r"SET_AND_EXPOSE_TO_BUILD\((\w+)\s+([^)\s]+)\)", ps):
    vals[m.group(1)] = b(m.group(2), vals)
for m in re.finditer(r"SET_AND_EXPOSE_TO_BUILD\((\w+)\s+([^)\s]+)\)", feat):
    vals.setdefault(m.group(1), b(m.group(2), vals))
with open(out, "w") as f:
    f.write("#pragma once\n#define BUILDING_WITH_CMAKE 1\n#define HAVE_CONFIG_H 1\n")
    for k, v in sorted(vals.items()):
        if k.startswith(("ENABLE_", "USE_", "HAVE_")):
            f.write(f"#define {k} {1 if v else 0}\n")
print(sum(vals.values()), "on of", len(vals))
