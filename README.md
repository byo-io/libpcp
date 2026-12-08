# libpcp

[![CI](https://github.com/byo-io/libpcp/actions/workflows/ci.yml/badge.svg)](https://github.com/byo-io/libpcp/actions/workflows/ci.yml)

A client library for the Port Control Protocol ([RFC 6887]), written in C23.

PCP lets a host ask its router or firewall to open a port for incoming
traffic, much like NAT-PMP or UPnP. This library implements the client side:
it builds requests, retransmits them, renews leases and tells the application
when a mapping is up or gone.

[RFC 6887]: https://www.rfc-editor.org/rfc/rfc6887

## Sans-IO

The library never touches the network or the clock. The application owns the
socket, the time and the source of randomness, and the library is a state
machine in between:

- the application hands it received datagrams and the current time
- the library tells it what to send and how long it can sleep

That keeps the library small and deterministic. It works with any event loop
or socket API, and the tests can drive it through hours of retransmissions and
renewals without waiting for anything.

## Features

- MAP and PEER mappings, with the THIRD_PARTY, FILTER and DESCRIPTION (RFC 7220) options
- Retransmissions with exponential backoff and jitter
- Suggesting an external address and port, or just an address family
- Lease renewals, keeping the same external address when possible
- Detecting server restarts, including unsolicited ANNOUNCE messages
- Failing mappings with `PCP_RESULT_UNSUPP_VERSION` when the server doesn't
  speak PCP version 2, e.g. a router that only speaks NAT-PMP, so the
  application can fall back
- Deleting mappings when the application releases them
- No allocations after a mapping is created, a custom allocator can be
  plugged in

## Usage

The application calls `pcp_session_poll` until it returns
`PCP_EVENT_TIMEOUT`, handles the events in between and then waits for a
datagram or the deadline:

```c
uint8_t buffer[PCP_PACKET_MAX_SIZE];
pcp_session_t *session = pcp_session_begin((pcp_config_t){
    .local = local_address, // our address as the server sees it
    .rng = {.fill = random_bytes},
    .buffer = {.size = sizeof(buffer), .data = buffer},
});

auto const handle =
    pcp_session_map_request(session, 3600, PCP_PROTOCOL_UDP, 12345,
                            // any external port, on an IPv4 address
                            (pcp_socket_address_t){.ip = pcp_ip_address_any_v4},
                            0, nullptr);

while (running) {
  pcp_event_t event;
  do {
    event = pcp_session_poll(session, now_ms());
    switch (event.type) {
    case PCP_EVENT_SEND:
      send(socket, event.send.data, event.send.size, 0);
      break;
    case PCP_EVENT_MAPPED:
      // reachable at event.mapped.external
      break;
    case PCP_EVENT_UNMAPPED:
    case PCP_EVENT_FAILED:
    case PCP_EVENT_TIMEOUT:
      break;
    }
  } while (event.type != PCP_EVENT_TIMEOUT);

  // wait for a datagram or until event.timeout.deadline, and hand any datagram
  // to pcp_session_on_datagram(session, now_ms(), size, data)
}

pcp_session_end(session);
```

### Threading

The library has no locks and assumes it's called as though it were
single-threaded. A session can be used from any thread, but the application has
to make sure no two calls on the same session run at the same time, including
calls made from the allocator or RNG callbacks. Separate sessions share no
state and can be used from different threads freely.

`example/` has a complete client using a UDP socket and `select`, including
releasing its mapping on Ctrl-C.

## Building

libpcp needs a C23 compiler and CMake 3.23 or newer to build, or CMake 3.28
with the tests. CI builds with GCC 14 and Clang 20. Its headers only need C11,
so projects using it can stay on an older standard.

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build
```

The tests download [Unity] and run with AddressSanitizer. Without network
access, `-DFETCHCONTENT_TRY_FIND_PACKAGE_MODE=ALWAYS` uses an installed Unity
instead, and `-DPCP_TEST_SANITIZERS=OFF` turns ASan off where it isn't
available.

[Unity]: https://github.com/ThrowTheSwitch/Unity

The wire format is generated from `lib/pcp/pcp.pkt` by [pktc], along with a
libFuzzer harness for it. To build and run the harness (clang only):

```sh
cmake -S . -B build -DCMAKE_C_COMPILER=clang -DPCP_BUILD_FUZZER=ON
cmake --build build
./build/test/pcp_fuzz -max_total_time=60
```

[pktc]: https://github.com/davidlwesten/pktc

The example client takes the server's address:

```sh
./build/example/pcpc 192.168.1.1:5351
```

### Installing

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr/local
cmake --build build
cmake --install build
```

This installs the headers under `byo/pcp/`, the library as `libbyo-pcp`, a
CMake package and a pkg-config file, `byo-pcp.pc`. Set `BUILD_SHARED_LIBS=ON`
for a shared library.

The pkg-config file has the prefix from configuring, so set it there rather
than with `cmake --install --prefix`.

### Using it from CMake

An installed libpcp is found with `find_package`:

```cmake
find_package(byo-pcp 1.0 REQUIRED)

target_link_libraries(your_target PRIVATE byo::pcp)
```

Or it can be built along with your project using FetchContent:

```cmake
include(FetchContent)
FetchContent_Declare(
  byo-pcp
  GIT_REPOSITORY https://github.com/byo-io/libpcp.git
  GIT_TAG v1.0.0
)
FetchContent_MakeAvailable(byo-pcp)

target_link_libraries(your_target PRIVATE byo::pcp)
```

The tests, the example and the install rules are only part of the build when
libpcp is the top-level project. On its own, they can be turned off with the
usual `BUILD_TESTING`, `PCP_BUILD_EXAMPLE` and `PCP_INSTALL`.

### Using it with pkg-config

```sh
cc main.c $(pkg-config --cflags --libs byo-pcp)
```

## License

MIT, see [LICENSE](LICENSE).
