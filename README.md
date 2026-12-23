# QRAT: A Probabilistic Reachability Analysis Tool for Quantum Programs
This repository presents a probabilistic reachability analysis tool called `QRAT` for quantum programs. The tool is written in C++ using alternative backends [MQT Core](https://github.com/cda-tum/mqt-core) and [exact-dd](https://github.com/canhminhdo/exact-dd) to simulate quantum computation.

## Simulation backends
QRAT supports two alternative backends for simulating quantum computation, selected with the `set backend` command:

- `set backend mqt .` (default) - MQT Core's floating-point decision diagram package. Supports the full gate set, including parametrized rotations.
- `set backend dw .` - the exact decision diagram package from [exact-dd](https://github.com/canhminhdo/exact-dd), whose amplitudes are exact elements of Q[ω] (ω = e^{iπ/4}). Only the Clifford+T gate set is supported (`I, X, Y, Z, H, S, Sdg, T, Tdg, V, Vdg, SX, SXdg, SWAP, iSWAP, iSWAPdg, DCX` and their controlled variants).

## Gate names and controls

Gate names are case sensitive. Prefix a gate with `C` for one control or `MC` for one or more
controls. List the controls first, then the target qubit or pair of targets. For example,
`CV[c, a];` applies `V` to `a` when `c` is 1. In `MCRXX[c, d, a, b](pi4);`, both `c` and `d`
control the rotation on `a` and `b`.

| Targets | Parameters | Base gates accepted by MQT |
|---|---|---|
| 1 | 0 | `I`, `X`, `Y`, `Z`, `H`, `S`, `Sdg`, `T`, `Tdg`, `V`, `Vdg`, `SX`, `SXdg` |
| 1 | 1 | `P`, `RX`, `RY`, `RZ` |
| 1 | 2 | `U2` |
| 1 | 3 | `U3` |
| 2 | 0 | `SWAP`, `iSWAP`, `iSWAPdg`, `Peres`, `Peresdg`, `DCX`, `ECR` |
| 2 | 1 | `RXX`, `RYY`, `RZZ`, `RZX` |
| 2 | 2 | `XXminusYY`, `XXplusYY` |

## Qubit order in basis queries

QRAT assigns positions by sorting qubit variable names. It compares the prefix before the first
digit, then the first number numerically, then the full name to break ties. For example, `q`
precedes `q2`, which precedes `q10`. Array elements occupy consecutive positions in index order.

Both backends read `show prob` and `show amp` basis strings from position 0 upwards. The printed
quantum state lists the highest position first. For example, with `var b, a : qubit;` and
`X[b];` applied to the all-zero state, the listing shows `10`. The matching query is
`show prob of basis '01' in state 1 .` because the query lists `a` first. In a `span` property,
ket bits follow the qubits in the order given inside the brackets.

## Reading a probabilistic search result

On both backends, `psearch` first identifies states that reach a target with probability 0 or 1
in the explored graph. If this determines the initial state's probability, QRAT returns it immediately.
Otherwise, the `dw` backend uses exact Gaussian elimination on the remaining states.

The MQT backend updates lower and upper bounds for the remaining states using Gauss–Seidel sweeps.
Once the initial state's interval is at most `1e-9` wide, QRAT prints its midpoint as `Result`.
With timing enabled, it also prints the bounds and sweep count. If the bounds stop improving
or 100,000 sweeps are insufficient, QRAT prints a warning and the remaining interval without a point estimate.

The MQT bounds cover the normalized transition weights stored in the explored graph and exclude
simulation error. Both backends exclude paths omitted by a depth or solution limit. For example, a search that
stops after finding one of two equally likely successful outcomes counts only that outcome's
probability of 0.5.

## Checking a model with PRISM or Storm

Set `PRISM_PATH` or `STORM_PATH` to the directory containing the corresponding executable.
Use a single-quoted formula and double quotes around labels. For a program named `CHECK`
with a property named `done`, either command checks eventual reachability.

```text
pcheck in CHECK with 'P=? [ F "done" ]' --backend=PRISM .
pcheck in CHECK with 'P=? [ F "done" ]' --backend=Storm --save-model=true .
```

Each check uses a private model. By default QRAT removes it when the command finishes and
leaves existing saved models untouched. With `--save-model=true`, QRAT also saves a complete
snapshot as `<Program>.pm` in the current directory before starting the checker. A successful
export atomically replaces an existing regular file. QRAT refuses to replace a symbolic link or
directory. The snapshot remains available if the checker fails.

QRAT expects one result per command. A failed checker, a missing result or multiple result lines
produce an error. The interpreter can then process the next command.

## Dependencies
- [MQT Core](https://github.com/cda-tum/mqt-core) - The Backbone of the Munich Quantum Toolkit
- [exact-dd](https://github.com/canhminhdo/exact-dd) - Exact decision diagram package for quantum computation
- [C++ Compilier](https://clang.llvm.org) - Supporting C++17
- [CMake](https://cmake.org) - A minimum version of 3.19
- [google/googletest](https://github.com/google/googletest) - A testing framework for C++ (only used in tests)
- [Flex](https://github.com/westes/flex) - A version of 2.6.4
- [Bison](https://www.gnu.org/software/bison/) - A version of 3.8.2

## Installation
`QRAT` can be installed on your system using several ways as follows:

### 1. Downloading from executable files
QRAT executable files are available for macOS and Linux at the following link.
```
https://github.com/canhminhdo/qrat/releases/tag/v2.0
```

### 2. Running QRAT from Docker

The `qrat` program is available from the command line in the Docker container.

```shell
$ docker build --no-cache -t qrat .
$ docker run --rm -it qrat
```

### 3. Building from source
`QRAT` can be installed on your system after building it from the source.
```shell
$ git clone --recurse-submodules https://github.com/canhminhdo/qrat
$ cd qrat
$ cmake -S . -B build -D CMAKE_BUILD_TYPE=Release # configure the project to be built with `Release` mode
$ cmake --build build --config Release -j 8 # building the project with `Release` mode and 8 workers in parallel
$ ctest --test-dir build # testing the project with some test cases
$ cmake --install build --config Release # install the project with `Release` mode in the `install` folder
$ cpack -G "ZIP" --config build/CPackConfig.cmake -B package # package the project to be distributed in the `package` directory
```

## Getting Started
We can use QRAT to verify the correctness of Quantum Teleportation easily as follows.

- Go to the `examples/teleport` folder
```
$ cd examples/teleport
```

- Check the `teleport.qw` program file whose content is as follows
```
prog TELEPORT is
var q0, q1, q2 : qubit;
init
    q0 := random;
    q1 := |0>;
    q2 := |0>;
begin
    H[q1];
    CX[q1, q2];
    CX[q0, q1];
    H[q0];
    if M[q1] = 1 then X[q2]; else skip; fi;
    if M[q0] = 1 then Z[q2]; else skip; fi;
end

// for qualitative reachability analysis
search in TELEPORT with =>! such that P(q2, init[q0]) .

// for quantitative reachability analysis
psearch in TELEPORT with =>! such that P(q2, init[q0]) .
```

- Feed the `teleport.qw` program file into `QRAT` to verify its correctness.
```shell
qrat teleport.qw
```

## Acknowledgements
This research was partially supported by the JAIST Research Grant for Fundamental Research, by JSPS KAKENHI Grant Numbers JP23K28060, JP23K19959, JP24K20757, and JP24KK0185.
