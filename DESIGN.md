# qcsim design notes

## Qubit ordering

Qubit `k` is bit `k` of the amplitude index. Qubit 0 is the least significant bit.
This is the same little-endian convention Qiskit uses.

For an n-qubit state, `amplitudes()[i]` is the amplitude of the basis state whose
qubit `k` has value `(i >> k) & 1`.

Example with 3 qubits: index `6 = 0b110` is the basis state with
qubit 0 = 0, qubit 1 = 1, qubit 2 = 1. In ket notation, written most significant
qubit first (as Qiskit prints it), this is `|110⟩`.

Consequences:

- Applying X to qubit 0 of `|000⟩` gives index 1.
- Applying X to qubit 2 of `|000⟩` gives index 4.
- Amplitudes compare directly with `qiskit.quantum_info.Statevector(qc).data`,
  with no reordering.

## Matrix layout

`Mat2` is `std::array<std::complex<double>, 4>`, row-major:
`{m00, m01, m10, m11}`, where `m_rc` maps input basis state `c` to output `r`.

`apply_controlled_1q(control, target, u)` applies `u` to `target` only on the
basis states where `control` is 1.

## Gate conventions

`rx`, `ry`, `rz` are `exp(-i θ P / 2)` for P in {X, Y, Z}. `u3(θ, φ, λ)` follows
Qiskit's `UGate`:

```
[[cos(θ/2),          -e^{iλ} sin(θ/2)      ],
 [e^{iφ} sin(θ/2),    e^{i(φ+λ)} cos(θ/2)  ]]
```

## Temporary circuit format (`tools/qcsim_run`)

One instruction per line. The first non-comment line is `qubits N`. After that,
each line is a gate name, then its parameters, then its qubit indices:

```
qubits 3
h 0
cx 0 1
rz 0.785 2
u3 0.1 0.2 0.3 1
```

Supported gates: `h x y z s sdg t tdg rx ry rz u3 cx cy cz`. Output is one
`re im` line per amplitude, index 0 first. This format will be replaced by an
OpenQASM front end.

## Layout

- `include/qcsim/` public headers
- `src/cpu/` CPU backend (OpenMP optional)
- `src/cuda/` CUDA backend, built only with `QCSIM_ENABLE_CUDA=ON` (empty for now)
- `tests/cpp/` GoogleTest suite
- `tests/py/` differential tests against Qiskit
