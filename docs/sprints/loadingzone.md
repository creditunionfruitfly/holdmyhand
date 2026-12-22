# Loadingzone · 1.0.0 RC1

Build an offline desktop edition and an embeddable copy of the same Journey. Keep all launch work, footage and storefront data inside the ignored local `itch/` directory. This checkpoint creates candidates only. The production version supersedes the pre-release milestones. The existing v0 playtest snapshots keep their own URLs.

## Size study

Measured on the 15f67cd web build with FFmpeg 9.0, libmp3lame and Node 24.24.0. The raw site is 1,520,678,101 bytes. Its 117 PCM files account for 579,307,854 bytes. MP3 alone cannot fit the [itch.io extracted limits](https://itch.io/docs/creators/html5). Keep the existing on-demand DEFLATE transport for art. Level 9 takes 408,232,738 bytes for all approved non-audio assets, before JavaScript, WebAssembly and licenses.

| MP3 VBR setting | All clips, beds and stems in bytes |
| --- | ---: |
| V0 | 89,803,380 |
| V1 | 77,325,588 |
| V2 | 66,555,972 |

Choose V1. V0 plus the complete site exceeds the decimal 500 MB budget. V1 retained the original sample counts and channels in Chromium and Firefox 162. The recording probe found no shift at the sampled transients. Preserve the seek header and test every decoded buffer against the arrangement. Never shorten a stem to fit. Keep the original WAVs and the Pages and native build paths intact.

## Review plan

- Master checks version agreement, allowlisted contents, path lengths, extracted bytes and SHA-256 receipts. Inspect all four ZIPs. Never publish a paid archive to a public release.
- Engine packages the standalone web entry point and a sandboxed Electron host. Verify the extracted browser copy under a nested iframe and launch the signed Mac bundle directly. Exercise Windows and Linux on their native hosts in CI.
- Audio checks start alignment, decoded duration and channel count. Retain the original score clock and cue offsets.
- Gameplay checks the existing seeded replay, input and earned Journey starts. The reported same-tab Firefox unlock issue stays open for investigation after launch by owner direction.
- Rendering, character and environment retain the approved art and use the existing cinematic mode for review captures.

Use `ctest --preset cpu`, `ctest --preset web`, `pnpm check`, `pnpm release:web` and `pnpm release:verify`. Windows remains a CI build with a separate GPU check. Review candidates before any tag or external publication.
