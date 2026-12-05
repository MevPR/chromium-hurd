# Status

Chromium 157.0.8103.78 → Debian GNU/Hurd amd64. Last updated: 2026-12-05.

## Milestones

| Milestone | State |
| --- | --- |
| Hurd sysroot from debian-ports (308 packages) | ✅ |
| `gn gen` with `target_os = "hurd"` | ✅ |
| `//base` compiles | ✅ |
| First linked executable (`check_example`): ELF for GNU/Hurd, `ld-x86-64.so.1`, `libc.so.0.3` | ✅ |
| `check_example` runs on Debian GNU/Hurd (QEMU): logging, `CHECK`, stack-trace handler work | ✅ |
| `chrome` compiles and links (ELF for GNU/Hurd) | ✅ |
| `chrome --version` runs on Debian GNU/Hurd | ✅ |
| `chrome --headless --dump-dom` renders a page (browser, renderer, network and GPU processes, Mojo, Blink) | ✅ |
| Clean shutdown (PartitionAlloc TLS during libc thread teardown) | ✅ |
| GPU process with SwiftShader (SwANGLE), WebGL in headless mode | ✅ |
| `base_unittests` builds and runs on the Hurd (9041 tests) | ✅ |
| `base_unittests` pass on the Hurd: 8957 of 8958 run (99.99%) with the [Hurd filter](../overlay/testing/buildbot/filters/hurd.base_unittests.filter), see [test-results](test-results/base_unittests.txt) | ✅ |
| `chrome --no-sandbox` starts with X11 (Xvfb), full browser UI | ✅ |
| https://duckduckgo.com renders correctly over the network | ✅ |
| WebGL in an X11 window via SwANGLE (SwiftShader Vulkan) | ✅ |
| Debian binary package (`scripts/make-deb.py`), installs with apt on unstable | ✅ |
| Prebuilt package published as a [GitHub release](https://github.com/MevPR/chromium-hurd/releases/latest) | ✅ |
| Release build without `dcheck_always_on` (0hurd3) | ✅ |
| Identifies as GNU/Hurd: user agent `X11; GNU/Hurd x86_64`, `navigator.platform` `GNU/Hurd x86_64`, `Sec-CH-UA-Platform` `GNU/Hurd` | ✅ |
| `--disable-gpu` works: PartitionAlloc decommit no longer races other threads (no non-atomic `mmap(MAP_FIXED)`) | ✅ |
| Child processes start reliably: fork no longer copies a held glibc `_hurd_id.lock` ([hurd_fork_id_guard.cc](../overlay/base/process/hurd_fork_id_guard.cc)) | ✅ |
| 50 of 50 cold starts to a painted page on an SMP GNU Mach under parallel load | ✅ |

## Disabled features

| Feature | Reason |
| --- | --- |
| seccomp-bpf / namespace sandbox | Linux kernel only; run with `--no-sandbox` |
| Crashpad (compiled, handler not started) | needs ptrace and `/proc/<pid>/mem` |
| Wayland, GBM, VA-API, V4L2 | not available on the Hurd |
| ALSA, udev, libinput, evdev | not available on the Hurd |
| PipeWire, remoting | not available on the Hurd |
| Widevine | no Hurd CDM |
| inotify-based file watching | no file change notification API on the Hurd |
| netlink network change tracking | network is always reported as online |
| Mojo shared-memory channel upgrade | needs memfd and futex |
| GBM / native pixmaps on X11 | no DRM render nodes |
| cpuinfo CPU detection (XNNPACK) | Linux backend reads sysfs; Hurd backend TODO |

## Known runtime issues

* Dawn (WebGPU) finds no Vulkan driver of its own and logs warnings; WebGPU
  is unavailable.
* `CountResidentBytes` (`mincore`) is not implemented on the Hurd; memory
  dumps lack resident sizes.

## Known runtime risks

* `SOCK_SEQPACKET` support in pflocal (falls back to `SOCK_DGRAM`).
* Peer credentials (`SO_PEERCRED`) are unavailable; code paths that need
  them fail closed.
* V8's WebAssembly trap handler relies on SIGSEGV handling with precise
  `ucontext` contents.
* Under QEMU without KVM, child processes can miss the 15 s IPC connection
  timeout and terminate themselves (seen as "Network service crashed").
  `run-chrome` passes `--ipc-connection-timeout=120`. The GPU watchdog
  likewise kills the GPU process while SwiftShader renders, so `run-chrome`
  also passes `--disable-gpu-watchdog`.
* Debian's libpipe can let pflocal crash under load (`pipe_pair_select`
  links one wait node into two pipes); the X session then dies. Seen on an
  SMP GNU Mach, where a fixed libpipe is needed.
* Without OpenGL, start with `--disable-gpu`; SwiftShader in the GPU
  process is slow and only needed for WebGL.
* Performance under QEMU emulation is too slow for real browsing; real
  hardware or KVM is needed.
