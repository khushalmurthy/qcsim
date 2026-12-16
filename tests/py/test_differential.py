"""Differential test: qcsim_run vs Qiskit Statevector on seeded random circuits.

Both use little-endian qubit ordering (qubit 0 = least significant bit of the
basis index), so amplitudes compare directly with no reordering.
"""

import subprocess

import numpy as np
import pytest
from qiskit import QuantumCircuit
from qiskit.quantum_info import Statevector

NUM_CIRCUITS = 100
FIDELITY_TOL = 1e-10

ONE_QUBIT = ["h", "x", "y", "z", "s", "sdg", "t", "tdg"]
ROTATIONS = ["rx", "ry", "rz"]
TWO_QUBIT = ["cx", "cy", "cz"]


def random_circuit(seed: int) -> tuple[QuantumCircuit, str]:
    """Builds the same random circuit as a Qiskit circuit and as qcsim_run input."""
    rng = np.random.default_rng(seed)
    n = int(rng.integers(1, 7))
    depth = int(rng.integers(1, 41))
    qc = QuantumCircuit(n)
    lines = [f"qubits {n}"]

    kinds = ["1q", "rot", "u3"] + (["2q"] if n >= 2 else [])
    for _ in range(depth):
        kind = kinds[int(rng.integers(len(kinds)))]
        if kind == "1q":
            name = ONE_QUBIT[int(rng.integers(len(ONE_QUBIT)))]
            q = int(rng.integers(n))
            getattr(qc, name)(q)
            lines.append(f"{name} {q}")
        elif kind == "rot":
            name = ROTATIONS[int(rng.integers(len(ROTATIONS)))]
            theta = float(rng.uniform(-np.pi, np.pi))
            q = int(rng.integers(n))
            getattr(qc, name)(theta, q)
            lines.append(f"{name} {theta!r} {q}")
        elif kind == "u3":
            theta, phi, lam = (float(x) for x in rng.uniform(-np.pi, np.pi, size=3))
            q = int(rng.integers(n))
            qc.u(theta, phi, lam, q)
            lines.append(f"u3 {theta!r} {phi!r} {lam!r} {q}")
        else:
            name = TWO_QUBIT[int(rng.integers(len(TWO_QUBIT)))]
            c, t = (int(x) for x in rng.choice(n, size=2, replace=False))
            getattr(qc, name)(c, t)
            lines.append(f"{name} {c} {t}")

    return qc, "\n".join(lines) + "\n"


def run_qcsim(binary, text: str) -> np.ndarray:
    proc = subprocess.run(
        [str(binary)], input=text, capture_output=True, text=True, timeout=60
    )
    if proc.returncode != 0:
        pytest.fail(f"qcsim_run exited {proc.returncode}: {proc.stderr.strip()}")
    rows = [line.split() for line in proc.stdout.splitlines() if line.strip()]
    return np.array([complex(float(re), float(im)) for re, im in rows])


@pytest.mark.parametrize("seed", range(NUM_CIRCUITS))
def test_matches_qiskit(qcsim_run, seed):
    qc, text = random_circuit(seed)
    expected = Statevector(qc).data
    got = run_qcsim(qcsim_run, text)

    assert got.shape == expected.shape, f"circuit:\n{text}"
    fidelity = abs(np.vdot(expected, got)) ** 2
    assert fidelity > 1 - FIDELITY_TOL, f"fidelity={fidelity!r}\ncircuit:\n{text}"
