# LibISDB portability patch

Base: `b8e4cbbec01a8131982b79374e4f6910f84eff2c` (TVTest's gitlink).
The submodule is intentionally unchanged; its Windows projects never see this patch.
CMake copies the common source into the build tree and applies the numbered patches in order.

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

## 0002-posix-file-errors.patch

Applies after 0001. Adds the required mode argument to POSIX open (0600, subject to umask).
Create opens or creates, New requires a new file, and Truncate without Create requires an existing file,
matching the existing Windows FileStreamWindows creation-disposition logic. Append is independent of creation.
This deliberately fixes the previous POSIX behavior which ignored Create and implicitly created on Truncate.

Read/Write/Flush/GetSize/GetPos/SetPos retain failures in GetLastErrorCode and clear stale errors on success.
Nonzero-length read returning zero sets EOF; a short read, EINTR or EAGAIN does not.
Zero-length I/O on an open stream is a successful no-op. Null/nonzero and counts above SSIZE_MAX are rejected.
Short writes remain short writes for the caller to complete. Interrupted/nonblocking calls return their error to the caller;
there is no hidden retry loop. Close and its void callback contract are unchanged.

Regression coverage: tests/file_io.cpp, tests/portability.cpp, tests/tsinspect.py. The Windows submodule source and projects are unchanged.
