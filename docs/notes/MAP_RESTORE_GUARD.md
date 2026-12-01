# Pending map restoration guard

The agent hides map geometry while a native restore awaits confirmation. Previously, a persisted restore could keep hiding every map indefinitely, including a valid map loaded on a later boot after the native confirmation log had rotated.

Agent V1.39 can mark an old restore `superseded` when all of these hold:

- A map publication is timestamped at least 600 seconds after the restore request and is not in the future.
- Its nonzero ID matches the current native map identity.
- It is available and contains a complete raster with valid dimensions greater than 1 × 1.

Elapsed time alone does not release the guard. Missing, old, ID-zero, incomplete or identity-mismatched maps remain hidden. Clear operations retain their existing behavior.

The original restore metadata is retained, with the observed map ID and completion time. `superseded` is not a successful restore: the agent neither retries commands nor runs restore cleanup on this path. The web reports that distinction. Normal confirmation handling remains available for recent restores.

Validation: `make -C src/robot test-map-reset free-zigma-agent-arm`; `node --check src/web/app.js`. The regression covers stale/future publications, identity mismatch, zero ID, missing availability, malformed raster dimensions, clear operations and the terminal guard state. These checks do not test physical navigation.
