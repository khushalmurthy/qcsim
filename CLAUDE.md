# qcsim
C++20 quantum circuit simulator: OpenQASM -> IR -> passes -> CPU/CUDA backends, benchmarked vs cuStateVec.

## Commands
- Build: `cmake --preset debug && cmake --build --preset debug`
- ASan build: `cmake --preset asan && cmake --build --preset asan`
- C++ tests: `ctest --preset debug`
- Python tests: `cd tests/py && uv run pytest -q` (needs the debug build, or set `QCSIM_RUN`)

## Rules
- Qubit 0 = least significant bit of the index (Qiskit order).
- Index math uses size_t, never int.
- Correctness: fidelity vs Qiskit > 1 - 1e-10.
- Comment the key idea behind core logic, not every line.
- Ask before adding dependencies.
- One branch per task, PR into main. Never commit to main.
- No Co-Authored-By or "Generated with Claude Code" in commits or PRs.
