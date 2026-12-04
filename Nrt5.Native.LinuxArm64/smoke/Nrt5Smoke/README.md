# Nrt5Smoke (linux-arm64)

Table-driven Jetson smoke. Needs `nrt_sample/` (1.6 GB, device only,
never committed). Default location: this folder. Override:
`dotnet run --project . -- --data /path/to/nrt_sample`.

Commands: `--list` prints tracks without native calls. Full run prints
`key=value` lines, `track=<name> pass|fail` rows, `result=ok|fail`.
Exit `0` pass, `4` fail, `2` usage.
