# LeviMC Android distribution

The dual-package workflow produces separate .levipack and .mcmod artifacts from the same ARM64 preload-native library. Choose one; never install both. The catalog requires a safe mod directory name, so .mcmod uses Aurelis-Lyra while the legacy .levipack retains Aurelis Lyra. Back up settings, library and offline music before switching formats; the launcher may treat them as different installations. Do not delete the old config until verified.

The development metadata template `metadata/levimc.toml` targets client/android-arm64 only. The root `lip.toml` for catalog discovery lives in [Aurelis-Lyra](https://github.com/TerserahGw/Aurelis-Lyra), not in this source repository. This is not a Windows or LeviLamina server mod. The provided icon is a 128x128 JPEG thumbnail of the author's artwork. The catalog logo resolves from the matching release tag.

Before Stable:
1. Build both formats, verify the .mcmod imports on LeviLauncher Android and test migration from the legacy package.
2. Ensure metadata/levimc.toml version matches VERSION and the stable v<version> tag.
3. Ensure the stable release workflow publishes both exact filenames (including the .mcmod filename in the distribution metadata).
4. Publish the source Stable tag and original build release only after approval. The distribution repository mirrors the public Stable release, verifies both SHA-256 digests, copies metadata and the icon into its own tag, and publishes both packages. Verify the destination asset URL and catalog listing. See https://levimc.org/tutorials/develop/publish-a-package/ .
5. Test installation and updates through the actual catalog. A successful local ZIP test alone does not establish listing or launcher compatibility.

No Beta release/tag is created by the artifact workflow.

The client game dependency uses the five supported native profile families from the current README, with exact patch identifiers where known. The launcher resolves these against its instance version; exact native binary identity checks still apply. The icon is also declared in the native manifest for local mod lists.

## Offline migration (optional)
Stop Minecraft and the launcher, and back up the old config. Run `python scripts/migrate_mod_config.py OLD_CONFIG NEW_CONFIG` to preview, then append `--apply` to copy missing files. Existing target files are preserved; no source files are deleted. Resolve conflicts manually from your backup. Android permissions may require copying the folders to accessible storage first.

The stable dual workflow validates pushes to work/1.9.3-stable and supports manual dispatch; it requires stable version markers. The release step runs only when explicitly selected. Device compatibility and catalog ingestion are separate tests.

## Repository separation

Development and Beta artifacts remain here. Stable distribution is mirrored by the destination repository's scheduled workflow (or its manual Run workflow button), using its own GitHub Actions token; no cross-repository secret is required. Keep historical source tags and release assets intact for existing download links and corresponding GPL source. For each new Stable, update VERSION and `metadata/levimc.toml` together. The public package ID is `github.com/TerserahGw/Aurelis-Lyra`; the native mod manifest, settings and data paths are unchanged.
