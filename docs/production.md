# Production builds

Loadingzone builds the HTML5 player once from C++ and reuses the same web code for Electron. The native D3D12 target stays in the test matrix. The previous Mac preview launcher and its testing-browser dependency are confined to review builds.

## Review a candidate

Use the [sprint checks](sprints/loadingzone.md) on a clean checkout with the game assets hydrated. Use Node 24, the locked pnpm, Python 3, zip tools and FFmpeg with libmp3lame. CI pins its FFmpeg distribution in .github/scripts/ffmpeg.txt. The environment variable `FFMPEG` may point at that executable.

```sh
pnpm install --frozen-lockfile
pnpm --dir extern/raysynapse install --frozen-lockfile
pnpm check
cmake --preset cpu && cmake --build --preset cpu && ctest --preset cpu
cmake --preset web && cmake --build --preset web && ctest --preset web
pnpm release:web
pnpm release:verify
pnpm release:desktop
pnpm release:launch
```

Verify the embedded player on a machine with WebGPU. The test extracts the ZIP into a temporary directory, hashes the files, decodes every MP3, starts a run inside a different-origin iframe and pauses. On CPU runners `--media` ends after the decode checks. On desktop, `--shell` tests the packaged host without requiring a graphics device. This checks the local origin, storage, isolation and WebAssembly. It cannot certify a GPU or driver.

On macOS also run `pnpm exec playwright install webkit firefox`, `pnpm release:verify --webkit --media` and `pnpm release:verify --firefox --media`. CI repeats these checks on the Mac runner. The nine MP3 effect banks carry the mono waveform in both channels to preserve gapless decoding on WebKit. The game still copies only one channel per cue. WAV builds use the original mono files.

## Local delivery on macOS

After the native Mac test, run the following on the same revision. The packager verifies upstream runtime hashes, assembles the official x64 desktop archives and checks their embedded content against the browser payload. Windows icons use the portable resource editor. The Mac bundle includes Intel and Apple Silicon slices. The Mac ZIP preserves framework links. The Linux ZIP retains executable bits.

```sh
pnpm release:desktop win32
pnpm release:desktop linux
pnpm release:collect
```

Collection requires a clean revision and successful Mac and browser play reports. It copies exactly four ZIPs and two verification files into the Git-ignored local builds directory. It refuses to overwrite an existing ZIP. Store older kits separately. No publish, tag, signing-service request, account change or storefront action is automatic. The Mac candidate uses an ad hoc signature. Check Developer ID signing and notarization before general distribution. Check the unsigned Windows build on a clean Windows install and the Linux sandbox under a regular account.

## CI and versioning

The CI workflow runs for pull requests, main, manual dispatch and v1 tags. The web job passes only the compiler output to Windows, macOS and Linux. Each runner restores the approved assets, assembles the production content and boots its own packaged host. Receipts are written to job summaries. The four upload ZIPs stay local. A tag must agree with package.json and CMake. Pre-1.0 milestone tags retain their isolated snapshot workflow. A v1 tag never publishes a milestone or a commercial player through that workflow.

Keep the previous verified files, receipts and tag together. If a regression reaches a store, restore the previous verified ZIPs in their existing slots and recheck the embed, sound, saves, download permissions and three host launches before announcing recovery. Never reset a player's progress as a recovery step.
