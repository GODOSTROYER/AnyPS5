import os, sys, re
S, rev = sys.argv[1], sys.argv[2]
root = f"{S}/{rev}/Source"
W = f"{S}/work/{rev}-gen"
EXCL = re.compile(r"/(mac|ios|cocoa|gtk|win|glib|gstreamer|cg|ca|avfoundation|direct2d|haiku|atk|atspi|objc|soup|wpe|mediafoundation|coreimage|watchos|appletv|spi|cf|ns|darwin|android|fuchsia|qt|vr|testing|wc|wincairo|libwebrtc|gbm|wayland|x11|cocoa|remote|fileapi/cocoa|ios_family|uikit|adwaita|gamepad/mac|cv|coreml|opengl/ios|angle)(/|$)", re.I)
def headers(base, sub):
    out = []
    for dp, dn, fn in os.walk(os.path.join(base, sub)):
        rel = os.path.relpath(dp, base)
        if EXCL.search("/" + rel + "/"):
            dn[:] = []; continue
        for f in fn:
            if f.endswith(".h"):
                out.append(os.path.join(dp, f))
    return sorted(out)
jsc = headers(root, "JavaScriptCore")
wc = [h for h in headers(root, "WebCore") if "/PAL/" not in h]
pal = headers(root, "WebCore/PAL")
wk = headers(root, "WebKit")
def flat(name, hs):
    d = f"{W}/{name}"
    os.makedirs(d, exist_ok=True)
    for h in hs:
        t = os.path.join(d, os.path.basename(h))
        if not os.path.lexists(t):
            os.symlink(h, t)
    return d
flat("flatWC", wc); flat("flatJSC", jsc)
flat("fwd/JavaScriptCore", jsc); flat("fwd/WebCore", wc); flat("fwd/WebKit", wk)
os.makedirs(f"{W}/stubs", exist_ok=True)
def dump(name, hs):
    with open(f"{W}/{name}.list", "w") as f:
        for h in hs:
            f.write(h + "\n")
dump("jsc", jsc); dump("wc", wc + pal); dump("wtf", headers(root, "WTF")); dump("wk", wk)
print(len(jsc), len(wc), len(pal), len(wk))
