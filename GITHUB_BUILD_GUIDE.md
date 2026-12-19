# Build this mod with GitHub Actions (no PC build environment needed)

This workflow runs the source project's documented build on a GitHub-hosted Ubuntu runner. Your Android phone is only used to upload the source and download the result.

## One-time setup

1. Sign in to GitHub in your browser and create a **new repository**. A private repository is fine.
2. Download and extract this source ZIP on your phone, or use a ZIP/file manager that can upload the files while preserving folders.
3. Upload the **contents** of the `MHGU_Iai_LS_Guild_Style_Source` folder to the repository root. The `.github/workflows/build.yml` file must be present at that exact path in the repository. If your phone's file picker hides dot-folders, use GitHub's web upload only if it preserves `.github`; otherwise use GitHub's web editor to create `.github/workflows/build.yml` and paste the workflow from this folder.
4. Open the repository's **Actions** tab, select **Build MHGU Iai LS Guild Style**, and tap **Run workflow**. A push to `main` or `master` also starts a build automatically.

## Get the compiled mod

When the run finishes successfully, open that workflow run, scroll to **Artifacts**, and download `MHGU_Iai_LS_Guild_Style_CustomBuild.zip`. It downloads as the mod ZIP itself, with no extra zip around it, so you do not need to extract anything first. Its folder is named `MHGU_Iai_LS_Guild_Style`; put that folder in `mods`. A second artifact, `mhw_ls_rebuild.nro`, is the compiled plugin by itself.

## What the workflow does

- Installs the pinned Rust nightly, `cargo-mhgu-forge` 1.5.0, and xPack ARM GNU toolchain 15.2.1-1.1. These, and the downloaded player package, are cached, so later runs are faster. A newer push cancels an older running build.
- Downloads the exact matching `v1.3_Recomp.zip` release package.
- Runs `prepare.py` to verify the original plugin hash and regenerate the attachment-data header.
- Builds the plugin with the release build flags documented in `build.ps1` and `BUILD.txt`, plus `ML_GU_PURE=1` (Guild Style only) and `ML_GU_FX_LOG=0` (logging off). Set `ML_GU_FX_LOG` to `1` in `build.yml` only for a debug build that writes effect logs.
- Runs the relocation checker and `repack.py` before publishing the output artifact.

The workflow is a prepared configuration, not a build result: it has not yet been run against your GitHub repository. If Actions reports an error, share the failed step's log so the workflow can be corrected.
