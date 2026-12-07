# Neutrino documentation

Created by **[@mayshecry](https://github.com/mayshecry)**

| Document | Contents |
|---|---|
| [Getting started](getting-started.md) | Requirements, building, first app, tests, benchmark |
| [Architecture](architecture.md) | Layers, frame lifecycle, rendering, input model, memory |
| [Configuration](configuration.md) | Compile-time flags, config files, environment, allocators, styles |
| [API reference](api.md) | Complete public API listing |
| [Performance](performance.md) | Benchmarks vs Electron, methodology, raw numbers |

## One-paragraph overview

Neutrino is a native desktop application framework written in pure C11. It provides a platform layer (X11 with MIT-SHM), a software rasterizer with TrueType text, an immediate-mode widget toolkit, a ring-buffer event system, and a four-level configuration system (compile-time flags → struct → INI file → environment variables). It is designed as a lightweight alternative to Electron: no bundled browser, no JavaScript runtime, one process, ~130 KB stripped binaries, ~1 ms startup, and single-digit-megabyte memory footprints, while preserving full C-level control over allocators, styles, feature flags, and event flow.
