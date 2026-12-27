# Logging

The optional [ApplicationLogger](../Lib/Diagnostics/ApplicationLogger.h) captures Qt messages and standard C++ streams when the host calls `install()`. It also installs a termination handler. Coordinate ownership with any existing application logger. Keep the logger alive for the entire capture period.

## Locate a record

On desktop, inspect `logFilePath()` after installation. The logger prefers a Logs directory under the application's local data directory, with OurPaint-Logs under the temporary directory as a fallback. Log sessions have distinct time, process and unique identifiers. Host version information comes from QCoreApplication.

A record carries a severity and category. Use the object's stable name for context. A `LogContextScope` restores the previous context on exit. On WebAssembly inspect standard error.

## Retention and privacy

Each desktop session rotates its 5 MiB log with one backup. Retention keeps the newest ten completed sessions per directory and leaves live or unverifiable sessions alone. Avoid logging project contents, command text, credentials or sensitive paths. Inspect a captured log before sharing it. Hosts with stricter retention or redaction requirements can keep their existing logger.

Run `ctest --test-dir build -R application_logger_sessions --output-on-failure` to exercise the session logic.
