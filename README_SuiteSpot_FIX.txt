
SuiteSpot Project v6 — Repaired

What I changed:
- Rebuilt the project from the working QuickSuite master, renaming it to SuiteSpot.
- Added safe event hooks and null/empty checks to prevent crashes when auto-queueing or loading maps.
- Implemented delays in seconds for Queue / Freeplay / Training / Workshop.
- Reordered the ImGui settings to match your requested layout.
- Renamed "Requeue" to "Auto-Queuing Active".
- Stored settings in suitespot_settings.cfg (previous quicksuite_settings.cfg is still ignored).
- Kept training_maps.txt format compatible.

Crash root-cause candidates addressed:
- Accessing empty Training/Workshop lists (out-of-range indices) during queue trigger.
- Issuing commands without a delay during state transitions; now scheduled via SetTimeout.
- Null guards and clamping of indices to avoid invalid memory access.

Build: open SuiteSpot.sln in VS, build x64 Release. Output DLL name remains SuiteSpot.dll.
