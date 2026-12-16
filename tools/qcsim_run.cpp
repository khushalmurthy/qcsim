// Temporary circuit runner. Replaced by the OpenQASM front end later.
//
// Reads a circuit from stdin:
//   qubits N
//   h 0
//   cx 0 1
//   rz 0.785 2
//   u3 0.1 0.2 0.3 1
// Parameters come before qubit indices. Blank lines and lines starting with
// '#' are ignored. Prints one "re im" line per amplitude, index 0 first.

#include <cstdio>
#include <exception>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "qcsim/gates.hpp"
#include "qcsim/statevector.hpp"

namespace {

struct GateSpec {
  int num_params;
  int num_qubits;
};

GateSpec spec_for(const std::string& name) {
  if (name == "h" || name == "x" || name == "y" || name == "z" || name == "s" || name == "sdg" ||
      name == "t" || name == "tdg")
    return {0, 1};
  if (name == "rx" || name == "ry" || name == "rz") return {1, 1};
  if (name == "u3") return {3, 1};
  if (name == "cx" || name == "cy" || name == "cz") return {0, 2};
  throw std::runtime_error("unknown gate: " + name);
}

qcsim::Mat2 matrix_for(const std::string& name, const std::vector<double>& p) {
  using namespace qcsim::gates;
  if (name == "h") return H;
  if (name == "x" || name == "cx") return X;
  if (name == "y" || name == "cy") return Y;
  if (name == "z" || name == "cz") return Z;
  if (name == "s") return S;
  if (name == "sdg") return Sdg;
  if (name == "t") return T;
  if (name == "tdg") return Tdg;
  if (name == "rx") return rx(p[0]);
  if (name == "ry") return ry(p[0]);
  if (name == "rz") return rz(p[0]);
  if (name == "u3") return u3(p[0], p[1], p[2]);
  throw std::runtime_error("unknown gate: " + name);
}

}  // namespace

int main() {
  try {
    std::string line;
    int line_no = 0;
    int n = -1;

    while (std::getline(std::cin, line)) {
      ++line_no;
      std::istringstream ss(line);
      std::string word;
      if (!(ss >> word) || word[0] == '#') continue;
      if (word != "qubits" || !(ss >> n) || n < 1)
        throw std::runtime_error("line " + std::to_string(line_no) + ": expected 'qubits N'");
      break;
    }
    if (n < 1) throw std::runtime_error("empty input: expected 'qubits N'");

    qcsim::StateVector sv(n);

    while (std::getline(std::cin, line)) {
      ++line_no;
      std::istringstream ss(line);
      std::string name;
      if (!(ss >> name) || name[0] == '#') continue;

      const GateSpec spec = spec_for(name);
      std::vector<double> params(spec.num_params);
      std::vector<int> qubits(spec.num_qubits);
      for (auto& p : params)
        if (!(ss >> p))
          throw std::runtime_error("line " + std::to_string(line_no) + ": missing parameter");
      for (auto& q : qubits)
        if (!(ss >> q) || q < 0 || q >= n)
          throw std::runtime_error("line " + std::to_string(line_no) + ": bad qubit index");

      const qcsim::Mat2 u = matrix_for(name, params);
      if (spec.num_qubits == 1)
        sv.apply_1q(qubits[0], u);
      else
        sv.apply_controlled_1q(qubits[0], qubits[1], u);
    }

    for (const auto& a : sv.amplitudes()) std::printf("%.17g %.17g\n", a.real(), a.imag());
    return 0;
  } catch (const std::exception& e) {
    std::cerr << "qcsim_run: " << e.what() << '\n';
    return 1;
  }
}
