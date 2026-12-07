# Performance

Created by **[@mayshecry](https://github.com/mayshecry)**

## Headline comparison vs Electron

Measured on the same machine (Debian, gcc 14.2 -O2, Xvfb/X11, 2 cores). Electron figures are representative values from published comparisons of blank/typical Electron apps (see sources below).

| Metric | Electron (typical) | Neutrino (measured) | Ratio |
|---|---|---|---|
| Application binary on disk | 150–300 MB | **130 KB** stripped | ~1000–2000× smaller |
| Cold startup to first frame | 1000–3000 ms | **1.5–2.0 ms** | ~500–2000× faster |
| Idle resident memory | 80–120 MB | **3.5–10 MB** | ~10–30× less |
| Framework code size (text) | Chromium ~several MB of code paths | **~118 KB** of code in the binary | — |
| Processes spawned | 4–15 (main, GPU, renderers, utility) | **1** | — |
| Runtime dependencies | Chromium + V8 + Node.js bundled | **libX11 + libXext + libm** | — |
| Garbage collector pauses | yes (V8 major GC) | **none** (manual/arena alloc) | — |

Electron baseline sources:

- Blank Electron app: 80–120 MB RAM, 1–3 s cold boot, 50–80 MB download expanding past 150 MB on disk ([ghaznix.com comparison](https://ghaznix.com/blogs/electron-vs-native-performance/))
- Packaged Electron apps occupy 150–300 MB on disk; Slack ~350–500 MB idle, Discord >400 MB ([OSViews teardown](https://www.osviews.com/chromium-trench-coat-hidden-performance-tax-electron-applications/))
- Native baseline: 10–15 MB RAM, <5 MB binaries, 100–300 ms launches (same source)
- 1Password 8 (Electron) measured at 326 MB vs 134 MB for the native predecessor across processes ([1Password community measurement](https://zyvop.com/from-64mb-to-16gb-how-software-got-so-hungry-nxk75))

Neutrino numbers are produced by `bench/bench_neutrino` and `/proc` on this machine; reproduce with `make bench && xvfb-run -a ./build/bench/bench_neutrino --frames 180`.

## Raw benchmark output

```
neutrino 0.1.0 benchmark
=============================================

[1] micro benchmarks (offscreen, no window)
  canvas raster ops                      21.855 ms/frame  (1280x720, 30 iters)
  live allocations                      4738400 B
  text rasterization                     1.738 ms/frame  (80 strings/frame)
  immediate-mode UI build                2.008 ms/frame  (~100 widgets)
  event queue push/pop                    11.4 ns/op  (200000 pushes)

[2] full application pipeline (X11 window)
  create -> first frame                   1.750 ms
  frames measured                           178 frames
  avg frame time                          0.746 ms  (1340 fps uncapped)
  max frame time                          1.203 ms
  process resident memory                  10.3 MB (VmRSS)

[3] allocator stats
  allocations                                51
  frees                                      51
  peak live bytes                       4740248 B
  final live bytes                           0 B
```

Additional measurements:

| Probe | Result |
|---|---|
| `nv_app_create` alone (no run loop) | **0.98 ms** |
| Idle RSS of running hello window | **3.5 MB** VmRSS |
| Stripped `hello` binary | **129,792 bytes** |
| Static library `libneutrino.a` | **~940 KB** (debug symbols; `.o` text total ~118 KB) |

## What the micro-benchmarks mean

### Canvas raster ops — 21.9 ms/frame @ 1280×720

Stress test: full clear + 200 SDF rounded rects + 100 anti-aliased lines + 20 text runs, *every frame*, offscreen. This is deliberately heavier than a normal UI frame. Real dashboard frames measure **0.75 ms** end-to-end because they draw a fraction of this load.

The SDF path buys anti-aliased corners and lines at a predictable per-pixel cost with no precomputed geometry.

### Text rasterization — 1.7 ms/frame (80 strings)

Glyph atlas is populated lazily; after warmup, drawing is a textured blit per glyph. 80 strings per frame at this cost means text is not a bottleneck for normal UIs.

### Immediate-mode UI build — 2.0 ms/frame (~100 widgets)

Building, hit-testing, and drawing ~100 widgets (buttons, checkboxes, sliders, labels, text field) in one frame. At 60 fps the budget is 16.7 ms; UI consumes ~12% of it, leaving headroom for application logic.

### Event queue — 11.4 ns/op

Push/pop on a fixed ring buffer. One million events cost ~11 ms — input handling is effectively free relative to rendering.

### Full pipeline — 0.746 ms/frame

Includes event poll, UI frame, software rasterization, X11/XShm present, and clock pacing removed (uncapped mode). At this rate the framework could drive a 1000+ Hz UI loop; default pacing caps at `target_fps`.

### Startup — 1.75 ms to first frame

Electron must boot Chromium, V8, and Node before painting. Neutrino opens a display connection, creates a window, allocates a framebuffer, loads a font, and paints. No interpreter, no JIT, no GPU process handshake.

### Memory — 3.5–10 MB RSS

A running window with active rendering sits at 3.5 MB idle. The 10 MB figure during the benchmark includes the stress-test canvases (a 1280×720 BGRA buffer alone is 3.5 MB, plus a 1024×1024 glyph atlas). Framework peak *allocations* (tracked separately from RSS) stay under 5 MB, with alloc/free balanced — no leaks across the run.

## Why it is fast

1. **No browser engine** — the single biggest cost of Electron is bundling Chromium. Neutrino's entire binary is smaller than Chromium's logo file.
2. **Zero-copy present** — the UI draws directly into the X11 shared-memory segment; there is no intermediate copy before `XShmPutImage`.
3. **Immediate mode, no allocations in the widget path** — layout is a cursor; hit-testing is a hash compare; no signal connections or DOM-style bookkeeping.
4. **Software rasterizer with opaque fast paths** — solid fills bypass blending; alpha is only paid where needed.
5. **Lazy glyph rasterization** — glyphs are rasterized once into an atlas and reused; text measurement is cached per glyph.
6. **Monotonic-clock frame pacing** — sleep-based pacing releases the CPU for the remainder of the frame instead of busy-waiting.
7. **Single process, single thread** — no IPC, no renderer/main marshalling, no compositor jank across process boundaries.
8. **Arena + size-tracked allocator** — transient data is bump-allocated and reset; everything else is counted for leak detection.

## Reproducing

```bash
make clean && make
make test
make bench
xvfb-run -a ./build/bench/bench_neutrino --frames 180
```

For idle RSS:

```bash
xvfb-run -a bash -c './build/examples/hello & sleep 0.5; grep VmRSS /proc/$!/status; kill $!'
```

For binary size:

```bash
strip build/examples/hello && ls -l build/examples/hello
```

## Honest limits

- Software rendering scales with resolution and fill rate; very large 4K canvases with heavy SDF work will cost more than a GPU compositor. Electron/Chromium will win on GPU-accelerated effects and complex CSS.
- Text shaping is basic (no complex-script shaping like HarfBuzz); fine for Latin UIs, not a typesetting system.
- Single-window focus in the examples (multi-window slots exist in config).
- X11 today; Wayland would need a new platform backend (the layer is isolated for exactly this).
