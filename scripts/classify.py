import re
def core(d):
    d = re.sub(r"^(non-virtual thunk to |virtual thunk to |vtable for |typeinfo for |typeinfo name for |guard variable for )", "", d)
    d = re.sub(r"^(void|int|bool|unsigned \w+|signed char|short|long|char|\w+ \w+)\s+(?=\w+::)", "", d)
    return d
DL_SIMPLE = r"DisplayList::(BeginTransparencyLayer|ClearRect|DrawDotsForDocumentMarker|DrawEllipse|DrawFocusRingRects|DrawLine|DrawLinesForText|DrawRect|EndTransparencyLayer|FillCompositedRect|FillEllipse|FillRect|FillRectWithColor|FillRectWithRoundedHole|FillRoundedRect|StrokeEllipse|StrokeRect)::"
DL_REF = r"DisplayList::(ClipOutToPath|ClipPath|DrawFocusRingPath|DrawPath|FillPath|StrokePath|DrawImage|DrawTiledImage|DrawTiledScaledImage|DrawPattern|FillRectWithGradient|PutImageData|SetState)::"
RULES = [
 ("G01 TransformOperation family", "A", r"^WebCore::\w*TransformOperation::"),
 ("G02 FilterOperation family", "A", r"^WebCore::(\w*FilterOperation::|operator<<\(WTF::TextStream&, WebCore::FilterOperations? const&\))"),
 ("G03a DisplayList value items (ctor/dtor)", "A", r"^WebCore::" + DL_SIMPLE),
 ("G03b DisplayList items holding Path/Image/Gradient/State", "B", r"^WebCore::" + DL_REF),
 ("G03c DisplayList recorder/replayer/drawing context", "C", r"^WebCore::DisplayList::"),
 ("G04 ISO BMFF boxes + WebVTT cue", "A", r"^WebCore::ISO\w+::"),
 ("G05 WTF PrintStream/printInternal/dump", "A", r"^(WTF::printInternal|WTF::PrintStream::|WTF::StringPrintStream::|WTF::dumpCharacter|WTF::BitVector::dump|WTF::MetaAllocatorHandle::dump|WTF::Thread::dump|WebCore::PlatformTimeRanges::dump|WTF::setDataFile)"),
 ("G06 WTF strings/atoms/number formatting", "A", r"^WTF::(String::|AtomString::|AtomStringImpl::|AtomStringTable::|StringImpl::|ExternalStringImpl::|SymbolImpl::|PrivateSymbolImpl::|SymbolRegistry::|StringView::|URL::|URLHelpers::|GregorianDateTime::)"),
 ("G07 JSON writer + Inspector frontend events", "B", r"^(WTF::JSONImpl::|WTF::MediaTime::toJSON|Inspector::\w+FrontendDispatcher::|Inspector::ConsoleMessage::(addToFrontend|updateRepeatCountInConsole))"),
 ("G08 Geometry/color/CSS value leftovers", "A", r"^WebCore::(TransformationMatrix::|FloatRect::|findIntersection|makeMapBetweenRects|Length::|Color::|StyleColor::|serializationFor|operator<<\(WTF::TextStream&, WebCore::(Color|TimingFunction|EventRegion|StickyPositionViewportConstraints|ImageData|FilterEffect) |GraphicsLayerTransform::|HitTestLocation::|EventRegion::|cssValueKeywordID|Animation::|KeyframeValueList::|CSSParser::|CSSParserContext::|strictCSSParserContext)"),
 ("G09 HTTP/resource value records", "A", r"^WebCore::(ResourceResponseBase::|ResourceResponse::|ResourceRequestBase::|AuthenticationChallenge(Base)?::|computeFreshnessLifetimeForHTTPFamily|updateResponseHeadersAfterRevalidation|updateRedirectChainStatus|collectVaryingRequestHeaders|verifyVaryingRequestHeaders|validateCrossOriginResourcePolicy|updateRequestForAccessControl|SecurityOrigin::|UserContentURLPattern::)"),
 ("G10 Buffer/data records (SharedBuffer, Pasteboard data, HistoryItem, FileHandle, MIME cache)", "B", r"^WebCore::(SharedBuffer::|SharedBufferDataView::|PasteboardCustomData::|PasteboardImage::|PasteboardWriterData::|HistoryItem::|FileHandle::|FormData::|StorageMap::|MIMETypeCache::|MIMETypeRegistry::|commonMediaTypes)|^JSC::CachePayload::"),
 ("G11 Text encoding + ICU break/collation", "B", r"^(WebCore::(TextEncoding::|UTF8Encoding|WindowsLatin1Encoding|newTextCodec|decodeURLEscapeSequences|TextResourceDecoder::)|WTF::(Collator::|NonSharedCharacterBreakIterator::|wordBreakIterator|sentenceBreakIterator|createIterator|isWordTextBreak|TextBreakIteratorCache::))"),
 ("G12 WTF/bmalloc/PAL runtime (threads, run loop, allocators, memory pressure, FS)", "C", r"^(WTF::|bmalloc::|PAL::|Gigacage::)"),
 ("G13 JSC engine", "C", r"^(JSC::|OpaqueJS|Deprecated::)"),
 ("G14 Inspector agents/backends/injected script/remote inspector", "C", r"^Inspector::"),
 ("G15 WebCore JS bindings", "C", r"^WebCore::(JS\w+::|toJS|throw\w*Error|forward\w+Backing|\w*BackingMap|\w*BackingSet|setToBackingMap|cacheDOMStructure|getCachedDOMStructure|createWrapper|getOutOfLineCachedWrapper|reportException|propagateExceptionSlowPath|rejectPromise\w*|callerGlobalObject|identifierTo\w+|valueTo\w+String|execStateFromPage|mainThreadNormalWorld|commonVMSlow|pluginScriptObject|DOMWrapperWorld::|ScriptController::|SerializedScriptValue::|WindowProxy::|DOMGuardedObject::|PerGlobalObjectWrapperWorld|GCController::|JSDOM)"),
 ("G17 Graphics/compositing/fonts", "C", r"^(WebCore::(CoordinatedGraphicsLayer|TextureMapper\w*|GraphicsLayer\w*|GraphicsContext\w*|ImageBuffer\w*|Image::|BitmapImage|Path::|Path2D::|Gradient::|Pattern::|GLContext|Font\w*::|ComplexTextController|StringTruncator|CoordinatedBackingStore|BackingStoreBackendCairoImpl|nativeImageSize|NativeImage|PlatformDisplay|DisplayRefreshMonitor|Nicosia|SkiaImage|CairoOperation|Cairo|TextIndicator|snapshot\w+|createDragImage\w*|DragImage|ShareableBitmap|PageOverlay\w*)|Nicosia::|void WTF::(ref|deref)IfNotNull<_cairo)"),
 ("G18 Media", "C", r"^WebCore::(MediaPlayer\w*|HTMLMediaElement|HTMLVideoElement|HTMLAudioElement|SourceBuffer\w*|MediaSample\w*|\w*SampleMap::|PlatformMediaSession\w*|NowPlayingManager|MediaElementSession|AudioTrack\w*|VideoTrack\w*|TextTrack\w*|InbandTextTrack\w*|MediaSource\w*|MediaStrategy|MediaResourceLoader|MediaControls\w*|AudioSession|MediaSession\w*|CDM\w*|LegacyCDM\w*|TrackPrivateBase|MediaDescription|MediaEngine\w*|SleepDisabler|sleepDisablerClient)"),
 ("G19 Network/storage/session/loader infra", "C", r"^WebCore::(NetworkStorageSession|CookieJar|CredentialStorage|BlobRegistry\w*|blobRegistry|ResourceHandle\w*|ResourceLoader\w*|MemoryCache|ApplicationCache\w*|Database\w*|Storage\w*|SocketProvider|LibWebRTCProvider|NetworkSendQueue|WebSocket\w*|FileReaderLoader|resolveDNS|CachedResource\w*|SubresourceLoader|LoaderStrategy|PlatformStrategies|ResourceLoadStatistics|ResourceLoadObserver|NetworkStateNotifier|CookieStorage|SQLite\w*|IDB\w*|ThreadableLoader|DocumentThreadableLoader|BlobData\w*|FileSystem|AsyncFileStream|ContentSecurityPolicy\w*|signedPublicKeyAndChallengeString|getDefaultWebCryptoMasterKey|ProtectionSpace\w*|Credential\w*|LoggedInStatus|MessagePort\w*|PluginInfoProvider|PluginData|VisitedLinkStore|UserContent\w*|CacheStorage\w*|ServiceWorker\w*|Worker\w*|CrossOrigin\w*|PageGroup)"),
]
def classify(r):
    if r['cls'] == 'unknown' or r['raw'].startswith('libSceNKWebKitUnknown'):
        return ("G21 Unknown NIDs", "C")
    if r['cls'] == 'c':
        return ("G20 WebKit/JSC C API (WK*, JS*)", "C")
    d = core(r['dem'])
    for name, cls, pat in RULES:
        if re.search(pat, d):
            return (name, cls)
    if d.startswith("WebCore::"):
        return ("G16 DOM/editing/page/frame/loader/render/events", "C")
    return ("G16 DOM/editing/page/frame/loader/render/events", "C")
