# Blood compiler for bionic (Android / Termux)

Native `aarch64-unknown-linux-android28` build of the [Blood](https://github.com/anomalyco/blood)
compiler, produced on GitHub Actions with Android NDK r29 (no local RAM pressure).
`bionic-shim.c` supplies four glibc-only symbols (`memfd_create`, `copy_file_range`,
`getloadavg`, `dlinfo`) that Blood's compiler references but bionic API 28 lacks.

## Build

Trigger **Actions → Build Blood compiler for bionic (android-arm64) → Run workflow**.
The workflow downloads the SHA-verified Blood v0.0.28 `linux-x86_64` seed compiler and
Android NDK r29, compiles the shim, stages the v0.0.28 source, cross-compiles
`blood.drive.main` and `bdev.main` for `android-arm64`, and uploads `blood-bionic.tar.gz`
as an artifact and as a GitHub release.

## Install on Termux

```sh
curl -fL -o blood-bionic.tar.gz \
  https://github.com/Kash-KLM-001/blood-bionic-build/releases/latest/download/blood-bionic.tar.gz
tar xzf blood-bionic.tar.gz
cp -a blood-bionic "$PREFIX/local/blood-bionic"
ln -sf "$PREFIX/local/blood-bionic/blood-wrapper" "$PREFIX/bin/blood"
blood --version
```

`blood-wrapper` sets `BLOOD_NATIVE_TARGET=android-arm64`, `BLOOD_STD_STORE`, and
`BLOOD_LIBLLVM=$PREFIX/lib/libLLVM.so` (Termux's LLVM 21 shared library).
Pass `ANDROID_NDK_HOME` when linking C dependencies.
