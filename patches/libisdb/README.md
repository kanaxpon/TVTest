# LibISDB portability patch

Base: `b8e4cbbec01a8131982b79374e4f6910f84eff2c` (TVTest's gitlink).
The submodule is intentionally unchanged; its Windows projects never see this patch.
CMake copies the common source into the build tree and applies the patch there.

Changes:
1. Detect Darwin on both Apple Silicon and Intel.
2. Resolve Darwin's `off_t`/`lseek` aliases within their namespace.
3. Treat any nonnegative lseek result as success, preserve EOF on failure and retain errno.
4. Read C++20 char8_t literals through char (permitted byte representation access),
   preserving the existing byte-string API and UTF-8 without disabling char8_t globally.

The patch contains LF lines; upstream is CRLF. `git apply --ignore-space-change`
allows that context difference. `--unsafe-paths` permits the explicit absolute build-directory
prefix; only this repository-controlled patch is applied, never downloaded/untrusted patches.
Run configure from the source directory so Git does not silently skip paths relative to an ignored build directory.
Reconfiguring copies the original files before applying the patch again. Source and patch changes trigger reconfiguration.

To refresh after updating the submodule, compare the three files, regenerate the diff, then
run Debug/Release, upstream tests, portability tests and sanitizers. Do not edit generated files as a permanent fix.
