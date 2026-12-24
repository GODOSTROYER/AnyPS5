# libSceHttp2

## add Functional

- [libSceHttp2 connection sockets](../../../core/libs/prx/libSceHttp2/Transport.cpp) - each connection sets `TCP_NODELAY`, so small HTTP/2 frames and TLS records do not wait for the peer's delayed ACK. This follows the client in nghttp2's [tutorial](https://github.com/nghttp2/nghttp2/blob/85e300c79fb6dbcfa9c1013215c8710c1c2cd3d2/doc/sources/tutorial-client.rst). A host refusal of the option is ignored, because the connection works without it. Whether the console sets the option on its own sockets is unmeasured. Closes when: measured on a PS5
