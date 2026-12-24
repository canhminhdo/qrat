# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## What this is

QRAT is a C++20 probabilistic reachability analysis tool for quantum programs. It parses a small imperative quantum while
programming language (`.qw` files), simulates program execution symbolically using decision diagrams via one of two
pluggable backends (MQT Core's floating-point package, or exact-dd's exact-arithmetic package), builds a state
space/transition graph, and can either search that graph directly or export it as a DTMC model to be verified by an
external probabilistic model checker (PRISM or Storm).

## Build

Requires a C++20 compiler, CMake >= 3.24, Flex 2.6.4, and Bison 3.8.2. Dependencies (MQT Core, exact-dd,
googletest) are git submodules under `extern/` — cloned automatically by `cmake/ExternalDependencies.cmake` if
missing (`git submodule update --init --recursive`).

```shell
cmake -S . -B build -D CMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j 8
```

The resulting `qrat` executable is built at `build/src/qrat`.

Useful CMake options (see `cmake/ProjectSettings.cmake`): `BUILD_QRAT_TESTS` (default ON), `BUILD_QRAT_DOC`
(default OFF), `FORMAT_SOURCE_CODE` (default OFF, runs clang-format via `cmake/Format.cmake`), `CLANG_TIDY_ANALYSIS`
(default OFF, via `cmake/ClangTidy.cmake`).

## Test

Tests run the built `qrat` binary against example `.qw` programs and diff stdout against `.expected` files
(see `test/testScript.sh` and `test/test_programs.cpp`, driven by GoogleTest).

```shell
ctest --test-dir build                 # run all tests
ctest --test-dir build -R teleportProg # run a single test by name
ctest --test-dir build --output-on-failure
```

Test fixtures are directories holding `<name>.qw` + `<name>.expected`, in six groups:

- `test/<name>/` — programs run under the default (`mqt`) backend (`teleport`, `loop`, `rus`, `grover`).
- `test/exact/<name>/` — the exact backend, selected by `set backend dw .` in the `.qw` script. `teleport`,
  `loop`, `rus` and `grover` mirror the programs above; `seqmeas` (consecutive measurements on unnormalized
  states) and `unsupported` (the clear-error path for a gate the exact backend can't represent) target
  exact-backend behavior specifically.
- `test/mix/<name>/` — backend switching and control-flow edge cases: `mixed-backend` (switching backends
  mid-script with `set backend mqt|dw .`), and cases that used to crash — `nested-if` (an `if` ending
  another `if`'s branch, three levels deep), `if-in-loop` (an `if` as the last statement of a `while` body),
  `redefine-prog` (`show path` after the searched program is redefined), `empty-prog` (a program with no
  `begin` section), `nested-atomic`, `show-after-prog` (`show prob|amp` after another program is defined or
  fails to parse) and `long-path` (`show path` along 500002 states; its test checks only the exit status) — plus `cfg-demo`, a small program exercising every location kind of the control-flow graph
  (gate, loop, conditional, `skip`, `atomic`) whose ten states were derived by hand, and `repeated-gate`
  (`H[q]; H[q]; H[q];`: one shared statement node at three locations), `basis-order` (`show prob|amp`
  with non-palindromic basis strings under both backends), `qubit-order` (displaying qubit positions from
  the active simulation), and `quantum-logic` (`not`/`and`/`or` as
  orthocomplement/intersection/span under both backends), `span`
  (`span[...]{...}` subspaces: exact coefficients, dependent spanning sets, bit order, non-adjacent qubits, the
  parse-time errors, and the decimal-coefficient error under `dw`), `noncommuting` (`and`/`or` of
  non-commuting subspaces under both backends, covering every RANGE/KERNEL combination, De Morgan and a
  failure of distributivity), `near-dependent` (spanning sets and joins with directions 1e-9 apart, a ket
  of length 1e-12 and a zero ket, under both backends; `mqt` must give the same states as `dw`), and `init-ket`
  (initial values written as one-qubit kets under both backends: coefficients, `mqt` normalization, `dw` keeping
  the ket unnormalized, `init[q]` of an unnormalized initial state, and the parse-time and runtime errors),
  `signed-numbers` (signs in gate parameters, coefficients, ket terms, array sizes and command arguments, which became their
  own token), `gate-coverage` (all gate spellings and the exact subset), `gate-resolution` (controls, aliases,
  diagnostics and recovery), `gate-params` (how a gate prints its parameters in `show path` and runtime errors: constant names,
  shortest decimals without an exponent, one to three parameters), `phase-gate` (the phase gate `P[q](theta)`, `CP`
  and `MCP` next to projectors `P(q, |0>)` sharing the keyword, hand-derived amplitudes, its parse errors, and the
  exact backend rejecting it), `if-then` (`if … then … fi` without `else`: one state fewer than `else skip;`, nested `fi; fi;`
  ending a loop body, inside `atomic`, printed without `else`, under both backends), `break-continue` (`break;`
  and `continue;` as steps: repeat-until-success leaving by `break` (20 states, probability 7/8, exact under
  `dw`), `continue` back to a measurement guard, `break` from an inner loop only, both inside `atomic` and a
  `break` after an `atomic` block, `continue` and `break` in the two branches of one `if` in nested loops, the
  endless-loop check on `continue`, and `run`), `control-errors` (each parse error of `break;`/`continue;`, an
  error inside a loop body or an `atomic` block followed by a program that must still parse correctly, a dead
  statement over several lines reported at its first line, a token that cannot follow `break;` reported as a
  syntax error, an empty `while` body (also with a measurement guard and in `atomic`, reported at the line of
  `do`), and `break` as a keyword), `measure-stm` (`M[q];`: the same states as `if M[q] = 1 then else fi;`, one
  fewer than with `then skip;`, a Bell pair, `M[q[i]]` and its index error, rejected in `atomic`, `run`, under
  both backends), `empty-branch` (empty `then`/`else` with both kinds of guard, in a loop body and inside
  `atomic`, under both backends), and `command-errors` (an error in each command — found before or after its dot — followed by a
  command that works, two errors in a row, and a program whose name is a keyword or missing).
- `test/classical/<name>/` — classical variables: `declare-init` (`bit`, `int` and array declarations, every
  init form, the `classical state:` line in solutions, `show state` and `show path`, under both backends),
  `same-as-quantum` (`test/teleport` with unused classical variables declared around the qubits: identical
  quantum states, state count and probability), `init-errors` (each declaration/init parse error, duplicate names, the 65536-value limit, a classical
  variable where a qubit is required, and a program without qubits), `arith` (every operator, precedence and the
  printed parentheses, `i+1`/`i-1`, truncating `/` and `%`, comparisons as values, short-circuit `and`/`or`,
  computed array indices, the largest `int`; the values of all 20 steps were derived by hand), `measure-assign`
  (`b := M[q]`, `c[i] := M[q]`, `i := M[r]` under both backends), `atomic-classical` (gates and assignments in
  one `atomic` step), `atomic-control` (classical `if`/`while` nested in `atomic`, runtime errors there, and
  loops that never end, reported with the right loop after `set loop check on .`), `atomic-loop-flag` and
  `atomic-loop-flag-error` (the check turned on by `-check-atomic-loop=true`, and an invalid value), `dedup` (equal `(pc, QState)` with different classical
  states stay apart, equal ones merge), `runtime-errors` (each runtime error, inside `atomic` and under
  `psearch`, and `show path` to the failing state), `assign-errors` (each parse error of an assignment),
  `teleport-bits` (`test/teleport` with both outcomes stored in bits and classical `if`s for the corrections:
  the same final states and probability 1, 24 states, under both backends), `rus-counter` (repeat-until-success
  with at most three tries counted in an `int`: 18 states, probability 7/8, exact under `dw`; `show path` along
  the failed path), `unbounded` (a loop that closes on itself, and the same loop with a round counter, whose
  infinite state space a depth bound cuts: `psearch` gives the lower bound 7/8, under both backends),
  `guard-errors` (each parse error of a condition, a measurement inside an assignment or an `atomic` block, the
  runtime errors of a condition, and both kinds of guard in one program whose paths merge), `grouping` (`a/b`
  after `*`, `/`, `%`, and the parentheses printed around `not`) and `pcheck` (run by `test/pcheckScript.sh`
  with a stub for PRISM: the saved models, `pcheck [, d]` and its errors).
- `test/run/<name>/` — the `run` command, under both backends with a fixed seed: `teleport` (bits differ between
  runs, q2 always holds q0's initial state, reseeding repeats a run), `rus`, `frequency` (10000 measured rounds in
  one run, count near the expected 1464), `atomic`, `errors` (state 0 after a runtime error, no run under `dw`) and
  `loop-check` (a loop in `atomic` that never ends stops the run after `set loop check on .`, reported at state 0
  with the right loop under both backends; loops that end give the same final state with the check on and off).
- `test/qarray/<name>/` — qubit arrays, under both backends: `declare-init` (arrays next to scalar qubits, including
  an array `q` with a scalar `q1`, every init form, the qubit order in `show prob|amp`, `random` elements drawn as
  for scalars), `grover` (`test/grover` with its qubits in an array and `while` loops in `atomic`: the same solution,
  probability and 126 states), `dynamic-index` (indices from a loop counter outside `atomic` (11 states derived by
  hand), from a measured value, in `b[i] := M[q[i]]` and `M[q[i]]` guards, and under `run`), `errors` (index out of
  range and a qubit used twice at runtime, also in `atomic`, under `psearch` and `run`, and every parse error of
  qubit arrays), `props` (`P`, `span`, `init[...]` and Bell projectors on elements, non-literal indices rejected)
  and `wide` (intersections, joins, state output and recovery after an oversized span on wide registers).

To add a new regression test, add a `<group>/<name>/` directory under `test/` with a `.qw` program and
`.expected` output, then add a corresponding `TEST(ProgTest, ...)` case in `test/test_programs.cpp` calling
`bash testScript.sh <group>/<name>` (or just `<name>` for a top-level fixture) — any extra arguments after the
path are passed through to the `qrat` binary. Test directories are copied into the build tree at configure
time, so re-run the CMake configure step after adding or editing fixtures.

## Code style

- **Formatting**: enforced by `.clang-format` (LLVM base style, 4-space indent, no tabs, attached braces, no column
  limit, pointer alignment right e.g. `int *x`). Runs automatically at configure time when `FORMAT_SOURCE_CODE` is
  ON (`cmake/Format.cmake`).
- **Static analysis**: `.clang-tidy` checks run against the `qrat` and `Parser` targets when `CLANG_TIDY_ANALYSIS`
  is ON (`cmake/ClangTidy.cmake`).
- **Naming**: `PascalCase` for classes/types, one class per file with a matching filename (`SearchGraph.hpp`/
  `SearchGraph.cpp`); `camelCase` for methods and member variables (no `m_`/trailing-underscore prefix); `ALL_CAPS`
  for enum-style constants (e.g. `Search::Type::ARROW_EXCLAMATION`).
- **Headers**: classic `#ifndef`/`#define` include guards matching the file name (e.g. `SEARCHGRAPH_HPP`), not
  `#pragma once`.
- **File header**: every `.cpp`/`.hpp`/`.h`/`.h.in` file under `src/`, `test/` and `include/` opens with a
  three-line creator comment — `//`, `// Created by CanhDo on YYYY/MM/DD.`, `//` — then a blank line, where the
  date is the file's creation date (see `src/utility/fileReader.cpp`). Always add it when creating a new file.
  The Flex/Bison sources (`src/parser/lexer.l`, `src/parser/parser.y`) are exempt and keep their `/* ... */`
  comments, since a leading `//` line is not safe in a Flex definitions section.
- **Polymorphism**: base classes declare `virtual ~Base()` (usually `= default`); derived overrides use `override`
  (see `SearchGraph`, `Runner`, `StateTransitionGraph`).

## Install / package

```shell
cmake --install build --config Release
cpack -G "ZIP" --config build/CPackConfig.cmake -B package
```

Docker: `docker build --no-cache -t qrat .` builds and packages the tool inside `ubuntu:24.04`.

## Architecture

### Pipeline

1. **Parsing** (`src/parser/lexer.l`, `src/parser/parser.y`, built with Flex/Bison into `lexer.cpp`/`parser.cpp` in
   the build tree) — parses `.qw` source and interactive REPL commands into an AST.
2. **AST** (`src/ast/`, `include/ast/`) — statement/expression node hierarchy (`StmNode`, `ExpNode` base classes;
   `UnitaryStmNode`, `AssignStmNode`, `MeasAssignStmNode`, `CondStmNode`, `WhileStmNode`, `AtomicStmNode`,
   `SkipStmNode`, `BreakStmNode`, `ContinueStmNode`, `MeasExpNode`, `CVarExpNode`, `QVarExpNode`,
   `PropExpNode`, `KetExpNode`, `QubitExpNode`, `CondExpNode`, `BoolExpNode`, `OpExpNode`, `NumExpNode`,
   `ConstExpNode`, `InitExpNode`, `SpanExpNode`, `ProductKetExpNode`, `MathConstExpNode`, `CachedNode`,
   `StmSeq`). A `StmSeq` is a plain
   `std::vector<StmNode *>` in program order; statements carry no link to their successor, and the search does
   not walk the lists (see the control-flow graph below). Equal nodes are represented once through the program's
   `CachedNode`, which stores any `Node` by content (`Node::getHash()`/`isEqual()`): all expressions
   and the statements that can be shared — gates (same name, type, qubits and parameters), assignments
   (`x := e`, `x := M[q]`, `M[q]`), `skip`, `break` and `continue` (`StmNode::isShared()`; where `break` and `continue`
   go is decided by the control-flow graph, per position) — all through the one template `SyntaxProg::makeNode()`. `if`, `while` and `atomic` nodes keep
   the identity defaults of `StmNode`, are created with plain `new`, and are never shared. Ownership follows
   from that: the `CachedNode` owns the shared nodes, and a `StmSeq` owns the non-shared statements it contains
   (`StmSeq::~StmSeq` skips shared ones). A shared node therefore must not hold anything tied to one position.
   A qubit operand (of a gate, `M[..]`, `P(..)`, `span[..]`, `init[..]`) is a `QVarExpNode`: a qubit variable and,
   for an array element, its index expression (null for a scalar). A literal index is stored as one integer node
   (`q[-0]` is `q[0]`), so equal elements are one node and gates on them stay shared.
3. **Interpreter** (`include/core/Interpreter.hpp`, `src/core/Interpreter.cpp`) — the central coordinator invoked
   from the Bison actions in `parser.y`. Owns the current `SyntaxProg`, the active simulation backend
   (`SimulationBase *ddSim`, constructed in `initDDSimulation()` via `SimulationFactory::create()`), and the active
   `SearchGraph`; dispatches `search`/`psearch`/`pcheck`/`show` commands. `initDDSimulation()` wraps the factory
   call in a `try`/`catch`: a backend that rejects the program at construction (see `DwSimulation` below) prints a
   red error and leaves `ddSim` null rather than crashing, and every command that depends on it
   (`execute()`/`executePCheck()`/`initializeSearch()`/`initializePCheck()`) already guards on that.
   `execute()`/`executePCheck()` also catch a `ClassicalError` (`include/core/ClassicalError.hpp`) thrown by a
   classical statement during the search and print it with the state and statement: the command stops without
   solving or exporting a model, and the states built so far stay available to `show path`.
4. **Quantum simulation** — pluggable backend behind the abstract `SimulationBase`
   (`include/dd/SimulationBase.hpp`; concrete backends split into `include/dd/mqt/`/`src/dd/mqt/` and
   `include/dd/exact/`/`src/dd/exact/` — distinct from, but sharing the `dd/exact` path fragment with,
   `extern/exact-dd`'s own `dd::exact` namespace headers): gate application, measurement with probability, refcounting/GC, property
   projectors/tests, and display, all in terms of the backend-neutral state handle `QState` (named for
   "quantum state"; its classical counterpart is `CState`, see Graph search below; the backends never see
   classical variables, so they apply a gate to and measure resolved qubit positions: `applyGate(gate, qubits, v)`
   with the controls then the targets, and `measureWithProb(qubit, v)`; the search evaluates qubit array indices)
   (`include/dd/QState.hpp`, a `std::variant<dd::VectorDD, dd::exact::DwVEdge>`)
   and the probability type `Prob`
   (`include/utility/Prob.hpp`, a double plus optional exact `Dw`; `raw()` returns the plain double and throws if an
   exact value is attached, `approx()` always succeeds via `Dw::toComplexFloat()`, `exactValue()` promotes literal
   0/1 doubles to `Dw::zero()`/`Dw::one()` for the exact solver). `SimulationFactory::create()`
   (`include/dd/SimulationFactory.hpp`, `src/dd/SimulationFactory.cpp`) picks the concrete subclass from
   `Configuration::backend`, set via the in-language `set backend mqt|dw .` command (default `mqt`; re-read by
   `Interpreter::initDDSimulation()` on every `search`/`psearch`/`pcheck`, so a script can switch backends between
   commands; distinct from pcheck's `--backend=PRISM|Storm` runner argument). Two implementations:
   - `DDSimulation` (`include/dd/mqt/DDSimulation.hpp`) — the default, wraps MQT Core's floating-point
     `dd::Package` and supports the full gate set including parametrized rotations.
   - `DwSimulation` (`include/dd/exact/DwSimulation.hpp`) — exact backend on exact-dd's `dd::exact::DwPackage`;
     amplitudes are exact elements of Q[ω]. Clifford+T only — `validateProgram()` rejects parametrized/unsupported
     gates at construction by throwing, which `initDDSimulation()` catches. Post-measurement states stay
     **unnormalized** (1/√p is not exact); `measureWithProb` returns exact conditional probabilities ⟨Pv|Pv⟩/⟨v|v⟩,
     dividing by the input state's squared norm at every measurement so consecutive measurements stay correct.
     Initial values are kept exactly as written, so they may be unnormalized too. `init[q]` projectors relocate
     the stored 1-qubit init state to the property's target qubit by rebuilding |v⟩⟨v|/⟨v|v⟩ from its two exact
     amplitudes. Gate DDs are cached per gate node and qubit positions (`gateCache`), since one node with a
     classical index stands for different gates.
   Qubit positions (`SimulationBase::initQVarMap`, `getQubit(var, element)`): qubit variables sorted by name (the part
   before the first digit, then the number that starts there, a name without one first, then the whole name:
   `q0 < q1 < q10`, `q < q1`), each taking one position, an array `arraySize` consecutive ones in index order.
   Initial one-qubit states (`initStateMap`) are keyed by position; `random` ones are drawn in declaration order,
   an array's in index order.
5. **Control-flow graph** (`include/core/ControlFlowGraph.hpp`, `src/core/ControlFlowGraph.cpp`) — built once per
   program by `SyntaxProg::addStmSeq()` and owned by the `SyntaxProg` (`getCfg()`). It is a
   `std::vector<Location>`; a location is identified by its index in that vector, and that integer is the
   program counter stored in a search state. There is one location per statement (`SKIP`, `UNITARY`, `ASSIGN`,
   `MEASURE` for a measurement assignment or `M[q];`, `ATOMIC`, and for an `if` or `while` `BRANCH` when its guard is
   `M[q] = 0|1` or `CBRANCH` when it is a classical condition) plus one `HALT`;
   the statements of an `atomic` body get locations right after it, whose last one continues at the `ATOMIC`
   location itself, and `procAtomicStm` runs them in one step, so no search state points into them. A location
   belongs to one occurrence of a statement, so a shared statement node gets one location per position. Each
   location holds its successors as indices into the same vector (`next[0]`, `next[measurement outcome]` for
   a `BRANCH`, `next[1]` when the condition holds and `next[0]` otherwise for a `CBRANCH`; a `MEASURE` continues
   at `next[0]` with either outcome) and pointers to the AST nodes it needs (gate, assignment, measured qubit,
   classical condition, source statement for printing). Two
   passes build it, both by position and never by node: `numberLocations()` appends the locations in source
   pre-order, `setNext(list, first, after, breakTo, continueTo)` fills in the successors of the list starting at
   index `first`, where `after` is the location that runs once the whole list has finished (an `if` passes its own
   successor to both branches, a `while` and an `atomic` pass themselves to their body), and `breakTo`/`continueTo`
   are the location after the innermost loop and that loop itself, or -1 outside any loop (a `while` passes its
   own successor and itself to its body, an `if` passes on what it got, an `atomic` passes -1). `break;` and
   `continue;` get a `SKIP` location whose `next[0]` is `breakTo` or `continueTo`, so the search, `atomic` and
   `run` execute them like `skip`.
6. **Graph search** (`include/core/SearchGraph.hpp` and its two subclasses):
   - `StateTransitionGraph` (`search`/`psearch` commands) — explores reachable
     `(program counter, classical state, quantum state)` triples up to a search type (`Search::Type`: `=>1`, `=>*`, `=>+`, `=>!`) and depth/solution bounds; in
     probabilistic mode (`psearch`) it uses Gauss–Seidel interval iteration over the induced Markov chain
     (`reachability::intervalIteration`, MQT backend) or exact Gaussian elimination
     (DW backend). The default `-exact-solver=baseline` calls `exactGaussianElimination()`.
     `-exact-solver=scc` calls `reachability::exactScc` in `src/core/ExactScc.cpp` and processes components
     in Tarjan pop order. It evaluates singleton components directly, uses dense elimination through
     64 states and sparse elimination above that. All solvers call `reachability::qualitativePreprocessing` to identify
     probability-zero and probability-one states before solving for the remaining states. The MQT solver checks
     the interval width at state 0.
   - `StateSpaceGraph` (`pcheck` command) — builds the reachable state space (up to an optional depth bound, which
     records the cut states), tagging states by which named property they satisfy, for export to an external model checker.
   `SearchGraph::makeState()` protects the quantum state of every newly stored state from garbage collection with
   one `incRef`; MQT Core tracks protected DDs in a root set, so nodes carry no reference count to inspect.
   Both share `SearchGraph`'s state deduplication (`stateTab`, hashed and compared by the location index
   `State::pc`, the classical store pointer `CState::node()` and the canonical DD node pointer via
   `QState::node()`; both backends hash-cons, so dedup-up-to-global-scalar carries over) and dispatch on the location's kind in `procState` via
   `procSkipStm`/`procUnitaryStm`/`procAssignStm`/`procMeasureStm`/`procBranchStm`/`procCBranchStm`/
   `procAtomicStm`, reading successors from the control-flow graph. An assignment has one successor with
   probability 1 and a new classical state; a measurement assignment has one successor per outcome of nonzero
   probability, with the outcome stored in its target (outcome 1 first, as for a `BRANCH`); a `CBRANCH` evaluates
   its condition (`classical::holds`) and has one successor with probability 1 and the same classical and
   quantum state, so it measures nothing; `atomic` passes the classical state through its body, and reports a loop
   head reached twice with the same classical values as an endless loop (Brent's cycle check; there only the
   classical values decide the path) when `Configuration::checkAtomicLoops` is on (`set loop check on|off .`, off
   by default, when such a loop runs forever; `EndlessLoopCheck` in `include/core/EndlessLoopCheck.hpp`, one object
   per atomic step, shared with `run`). A state is final when its `pc` is the graph's `halt()` (`SearchGraph::isFinalState`).
   A search state is `State { pc, classical, current }`, in the order `(pc, CState, QState)` everywhere
   (members, constructor, hashing, printing). The classical state holds every classical (`bit`/`int`) variable
   as one `int` slot per scalar and per array element (arrays in consecutive slots, bits hold 0/1; the slot
   of a variable is `VarSymbol::getSlot()`, assigned in declaration order by `SyntaxProg::addVarDecl`).
   `CState` (`include/core/CState.hpp`) is only a handle to an immutable store owned by the search's
   `CStateTable` (`include/core/CStateTable.hpp`), which keeps one copy of each distinct store (`intern()`,
   `set()` for a copy with one slot changed), so equal classical states compare by pointer. Steps that do not
   touch classical values pass the parent's handle on. `buildInitialState()` interns the store of the classical
   init values. A program without classical variables has one empty store, so its states are unchanged.
   A gate or measurement on a qubit array element evaluates its index on the state's classical store
   (`SearchGraph::gateQubits`/`measuredQubit`, used by the search, `atomic` and `run`) and fails with a
   `ClassicalError` when it is out of range or when two operands of a gate are the same qubit.
   `show path`/`show state` and search solutions print a `classical state: b = 1, c = {0, 1, 0}` line before
   the quantum state, only when the program declares classical variables (`SearchGraph::printClassicalState`).
   - `ProgramRun` (`run` command, `include/core/ProgramRun.hpp`) — a third `SearchGraph` subclass for simulation,
     not verification: it runs the program once with its own step loop, follows one drawn outcome per
     measurement, keeps nothing along the way and stores only the final state, as state 0, for the `show`
     commands. An `atomic` body runs under the same endless-loop check as in the search; like any runtime error,
     it stops the run and keeps the state before the failing step as state 0.
7. **Model export & checking** (`src/model/`, `include/model/`) — `DTMC` serializes a `StateSpaceGraph` into a PRISM
   `.pm` model file with labeled properties; `Runner` is the abstract interface for invoking an external model
   checker binary as a subprocess and parsing its result, implemented by `PrismRunner` and `StormRunner`;
   `RunnerFactory` picks the backend from `pcheck` command-line-style arguments (`--backend=PRISM|Storm`,
   `--save-model=true|false`). Each check runs against a closed model in a private directory owned by `DTMC`.
   Explicit saves atomically publish a snapshot in the working directory. The runners use `posix_spawn`
   with separate arguments and require a successful exit and one backend-specific result line.
   Under the exact backend, transition probabilities are exported as 30-digit decimal
   approximations (PRISM syntax cannot express √2) with the larger branch of each row written as the textual
   complement so rows sum to exactly 1; the `.pm` file carries a comment noting the approximation. With a depth
   bound, `label "cut"` marks the cut states, so `F "t"` gives a lower bound and `F ("t" | "cut")` an upper one.

### Quantum while language (`.qw`)

QRAT's input language is a quantum extension of Dijkstra's guarded-command language (in the spirit of Ying's
"quantum while" language), where branching/looping guards are measurement outcomes rather than classical booleans.
Grammar in `src/parser/parser.y`, keywords/tokens in `src/parser/lexer.l`.

**Program structure**

```
prog <Name> is
var <id>, ... : qubit;      // startDecl; also bit, int, bit[n], int[n]
prop <name> := <property>;  // startProp, see below
init
    <var> := <expression>;  // initial value per declared var
begin
    <statements>
end
```

**Variables.** `qubit` variables and fixed-size qubit arrays (`q : qubit[5];`, size ≥ 1) form the quantum state;
`bit` and `int` variables and fixed-size arrays of them (`c : bit[3];`, `n : int[4];`, size ≥ 1) are classical and
live in the classical state (see Graph search). `int` is a C++ `int` (32-bit). Classical types and arrays are
rejected under `const`; a name declared twice, more than `SyntaxProg::maxCSlots` = 65536 classical values, or more
than `SyntaxProg::maxQubits` = 65536 qubits (MQT's qubit type; each qubit also costs about 0.5 MB of MQT's tables)
is a parse error. `SyntaxProg::getQVars()`/`getCVars()` return the two kinds in declaration order, and
`getNqubits()` counts qubits only, one per array element; a classical variable used where a qubit is required
(gate operand, `M[..]`, `P(..)`, `span[..]`, `init[..]`) is a parse error, and a program without qubits is rejected
when the simulation is built (`SimulationFactory::create`). Assignments read and write them, and `if`/`while`
conditions test them (see below).

A qubit array element is written `q[e]`. In a statement (gate operand, `M[..]`) `e` is any `cexp`, evaluated at
each step on the state's classical values, so `while i < 5 do H[q[i]]; i := i + 1; od;` and `i := M[r]; X[q[i]];`
work. In a property (`P(..)`, `span[..]`, `init[..]`) `e` must be an integer literal, since a property is compiled
once and tested on the quantum state alone. Parse errors: an array without an index, an index on a scalar qubit, a
literal index out of range (also with minus signs: `q[-1]`), a non-literal index in a property, and the same qubit
twice in a gate whose operands are all constant (`CX[q0, q0]`, `CX[q[1], q[- -1]]`). Runtime errors, reported like
classical ones: `Index 5 is out of range for q (size 5)` and `Qubit q[1] is used twice` (`CX[q[i], q[j]]` with
`i = j`). Whole-array operands (`MCZ[q]`) and slices are not supported.

**Statements** (`stm` rule; one AST node class per kind, see `src/ast/`):
- `skip;` — no-op (`SkipStmNode`).
- `<GATE>[<qubits>];` or `<GATE>[<qubits>](<params>);` — unitary gate application (`UnitaryStmNode`, built by
  `DDOperation::makeOperation`). The patterns in `src/parser/lexer.l` define the gate names.
  `DDOperation` uses the lexer category to separate the controls (`C…` or `MC…`) from the targets and to
  check parameter counts. It maps `XXminusYY` and `XXplusYY` to MQT's underscored names. The
  parametrized gates take one to three angle parameters (`pi`, `pi2` for π/2, `pi4` for π/4, `tau`, `e`, or a signed numeric
  literal; `pi/2` is a syntax error). Only the values are stored, so a gate prints as `RX[q](pi2);`: the name of a
  constant when a parameter has exactly its value, otherwise the shortest decimal that reads back as the same
  value, without an exponent (`-1/2` prints as `-0.5`), as written by `formatParam()` in
  `src/ast/UnitaryStmNode.cpp`. The phase gate `P[q](theta)` shares the keyword `P` with projectors `P(q, |0>)`:
  the lexer returns `KW_PROJ` carrying the gate's `GateInfo`, and the parser takes it as a gate in `operationWithParams`
  (followed by `[`) or as a projector (followed by `(`); `CP` and `MCP` lex as gates directly. The exact
  backend only accepts the Clifford+T subset of this gate set (see `DwSimulation` above); anything else is
  rejected with a clear error rather than being silently approximated.
- `if <guard> then <stmts> else <stmts> fi;` (`CondStmNode`) and `while <guard> do <stmts> od;`
  (`WhileStmNode`). The `else` part may be left out (`if <guard> then <stmts> fi;`, a `CondStmNode` with an
  empty else list): when the guard fails the program continues after the `if`, with no step of its own, so
  such a path has one state fewer than with `else skip;`; a measurement guard still measures on both
  outcomes. Either branch may be empty (`if M[q] = 1 then else X[r]; fi;`, grammar `optStmList`); a `while`
  body may not, a parse error, since nothing in it could change the guard. The guard (`condExp`) is one of two alternatives:
  - a measurement guard `M[q] = 0|1` (`CondExpNode` + `MeasExpNode`), which measures q and branches on the
    outcome in one step (location `BRANCH`); this measurement-driven guard is what makes the language "quantum
    while", and is what the probabilistic search (`psearch`) solves reachability probabilities over;
  - a classical condition, a `cexp` (`b = 0 and i < 3`, `not b`, or a bit alone: `if c[0] then`), which holds
    when it is nonzero; testing it is a step of its own with probability 1 that changes nothing (location
    `CBRANCH`), and it can fail with a runtime error like an assignment.
  Since `M[q]` is not a classical expression, a guard that combines it with anything else (`M[q] = 1 and b`,
  `not M[q] = 1`, `M[q] != 0`, `M[q]` alone) is a syntax error, and so is the reversed form `1 = M[q]`: keeping
  `signedNumber KW_EQUAL measure` next to `cexp` gives reduce/reduce conflicts (`1 = M[q]` against `1 = i`).
- `x := <cexp>;` or `a[<cexp>] := <cexp>;` — classical assignment (`AssignStmNode`, target `CVarExpNode`), one
  step of its own with probability 1. A bit takes only 0 or 1.
- `x := M[q];` or `a[<cexp>] := M[q];` — measurement assignment (`MeasAssignStmNode`): measures q and stores the
  outcome in a bit, an int or an array element, one successor per possible outcome. `M[q];` measures and keeps
  nothing: a `MeasAssignStmNode` with a null target (`hasTarget()`), which `classical::storeOutcome` skips.
- `break;` and `continue;` (`BreakStmNode`, `ContinueStmNode`) — act on the innermost `while` (no labels): `break`
  continues after the loop, `continue` at the loop itself. Each is a step of its own with probability 1, like `skip`.
- `atomic { <stmts> };` — groups statements into a single transition/state-graph step (`AtomicStmNode`).
  Measurements (measurement assignments and `M[q]` guards) and nested `atomic` statements are rejected inside
  `atomic` blocks, also inside the classical `if`/`while` they may hold (`AtomicStmNode::isValid()`, enforced at
  parse time, using `hasMeasGuard()` of `CondStmNode`/`WhileStmNode`), since a step must be deterministic.

**Expressions:**
- Initial values (`init` assignments, one qubit each; a qubit array takes a brace list with one per element,
  `q := {|0>, random, |+>};`, or one element at a time, `q[2] := |1>;`, stored in `VarSymbol::getQInitValue()`):
  `random` (`KetExpNode`), or a one-qubit ket written as
  in a span (see `span` below), e.g. `q0 := random;`, `q1 := |0>;`, `q2 := (1 + i) . |0> + omega . |1>;`.
  Both backends evaluate the ket with `subspace::initAmplitudes()`; `mqt` scales it to unit length, `dw` keeps
  it exactly as written. A ket on another number of qubits or an unknown coefficient is a parse error; a zero
  ket (and, under `dw`, a decimal coefficient) is rejected when the simulation is built. A qubit without an
  initializer starts in `|0>`.
- Initial values of classical variables: an integer literal for a scalar (`i := -7;`), a brace list with
  exactly one value per element for a whole array (`c := {0, 1, 0};`) or a literal for one element
  (`n[2] := 5;`); a later line overrides an earlier one, and anything not initialized starts at 0. The parser
  stores them in `VarSymbol::getInitValues()`. Bits take 0 or 1; a wrong list length, a constant index out of
  range, a non-integer value, a list given to a scalar or a single number to an array is a parse error.
- Classical expressions (`cexp`: right-hand sides and indices of assignments, and conditions): integer literals, variables,
  array elements `a[e]`, `+ - * / %`, unary `-`, `= != < <= > >=`, `and`, `or`, `not` and parentheses, built
  from `NumExpNode`, `CVarExpNode` and `OpExpNode` (the same node as scalar and property operators). Binding
  from loose to tight: `or < and < not < comparisons < + - < * / % < unary -`, one grammar rule per level
  (`cOr` … `cPrimary`); binary operators are left-associative and comparisons do not chain. Values are `int`s:
  `/` and `%` truncate toward zero, a comparison or connective gives 0 or 1, and `and`/`or` skip their right
  operand once the left one decides. A rational literal `a/b` is `a / b`, grouped as if written apart (`2 * 3/2` is `(2 * 3) / 2`); a decimal, an undefined
  variable, a qubit, an index on a scalar or an array without one is a parse error. Runtime errors
  (`ClassicalError`, in an assignment or a condition): array index out of range, a bit assigned another value
  than 0 or 1, `int` overflow, and division or modulo by zero.
- Numbers: a sign is its own token (`[0-9]+`, so `i+1` and `i-1` are a sum and a difference); `signedNumber`
  accepts `-`/`+` before a number (gate parameters, init values, array sizes, the random seed, search bounds and
  state IDs), and signs may precede any ket term (`|0> + -1 . |1>`) or scalar coefficient (`(+1)`). Integer literals are `int`s (`NumExpNode` keeps an
  `int`); a larger one is a parse error, so the smallest `int` can only be computed (`-2147483647 - 1`).
- Qubit bases for properties: `|0>`, `|1>`, `|+>`, `|->` (`KetExpNode`). Bell states `|phi+>`, `|phi->`, `|psi+>`, `|psi->` are available for use in properties (see below).
  `M[q]` (`MeasExpNode`) is a measurement expression, not a classical one (`cexp` has no `measure`). It is valid
  only alone on the right of `:=` (a measurement assignment) and as the left side of a measurement guard
  `M[q] = 0|1`; anywhere else it is a syntax error.
- Constants can still be declared (`const`/`where`, `ConstExpNode`), but no expression refers to them yet.

**Properties** (named via `prop`, or written inline for `search`/`psearch`/reused by `pcheck`):
- `true` / `false` (`BoolExpNode`).
- `P(q, <basis>)` — projector of qubit `q` onto a basis state, or `init[q]` for its declared initial state
  (`PropExpNode` / `InitExpNode`). The keyword `P` is also the phase gate `P[q](theta)` (see Statements).
- `P(q1, q2, <bellState>)` — two-qubit projector onto a Bell state.
- `span[q1, ..., qk]{<ket>, ...}` — the subspace spanned by the kets on the listed qubits (`SpanExpNode`).
  Both backends allow up to `subspace::maxDenseSupport` (10) listed qubits at any register positions.
  `spanProjector()` checks this limit before computing the matrix dimension or evaluating the kets.
  Kets need not be normalized or independent. A ket is a linear combination (`+`, `-`,
  parentheses, `<coeff> . <ket>`) of product kets `|01+->` (`ProductKetExpNode`; character i is the i-th
  *listed* qubit) and Bell kets. A coefficient is a single number, `i`, `omega` or `sqrt2`
  (`MathConstExpNode`), or a parenthesized `+ - * /` expression of those: `(1 + i) . |1>`. Integer and rational
  literals are exact (`NumType::RATIONAL` keeps numerator/denominator); decimals are rejected under `dw`.
  Width, duplicate and undefined qubits and unknown coefficient names are parse errors. A sign is its own token,
  so `|0> -1 . |1>` is a difference. Each backend's `projSpan()` evaluates the kets, orthogonalizes
  them (`pivotedBasis`: Gram–Schmidt that always continues with the largest remaining residual, exact over
  Q[ω]; under `mqt` the kets are first scaled to unit length, the tolerance is absolute (1e-10) and each basis
  vector is orthogonalized twice) and lifts `Σ|b⟩⟨b|/⟨b|b⟩` to a DD (templates in
  `include/dd/SubspaceAlgebra.hpp`; the local matrix is dense, 4^k entries). The meet/join code below uses
  the same `pivotedBasis`.
- `and`, `or`, `not` follow **quantum logic** (Birkhoff–von Neumann): a property denotes a closed subspace and a
  state satisfies it iff it lies in that subspace. `not` is the orthocomplement, `and` the intersection, `or` the
  span of the union — so `P(q, |0>) or P(q, |1>)` holds in every state, `not P(q, |0>)` means "in span{|1>}"
  (not "anything but |0>"), and distributivity fails. `SimulationBase::compile()` turns each formula once into
  one projector (memoized per hash-consed node): `not A` → `I − P_A`; `and`/`or` → `P_A P_B` /
  `P_A + P_B − P_A P_B`, valid only when the operands commute (disjoint qubits, both diagonal, or `P_A P_B`
  Hermitian). Otherwise (e.g. `P(q, |0>) or P(q, |+>)`) the backend's `projGeneral()` works on the local space
  of the union support (`readLocal()` reads both projectors as dense 2^k × 2^k matrices, `liftLocal()` lifts the
  result back): each operand is stored by the smaller of its range and its orthocomplement (RANGE/KERNEL), the
  meet is computed by Zassenhaus (exact) or the sine method with a one-sided Jacobi SVD (MQT, tolerance 1e-10),
  and a join is the dual meet `(A^⊥ ∧ B^⊥)^⊥`, which only flips the forms (`meetOrJoinLocal()` in
  `include/dd/SubspaceAlgebra.hpp`). For noncommuting intersections and joins, QRAT rejects operands whose
  combined support exceeds `subspace::maxDenseSupport` (10 distinct qubits), regardless of their positions.
  Both backends support positions beyond 63. For example, an intersection involving only `q[0]` and `q[64]`
  uses a two-qubit local matrix. `readLocal()` embeds local indices as full-register bit vectors via `localBasisBits()`, using
  `getValueByPath()` under MQT and `matrixEntry()` under exact-dd. `test()` is then one DD multiply.
  The command echo (`OpExpNode::info()`) prints the parentheses the formula tree needs.

**Commands** (REPL / script-level, drive the `Interpreter`): `load <file> .`, `search [bound{, depth}] in <Prog>
with <arrow> such that <property> .` and `psearch ...` (qualitative vs. probabilistic reachability; `<arrow>` is
one of `=>1 =>* =>+ =>!`, see `Search::Type`), `pcheck [, depth] in <Prog> with "<formula>" <args> .` (export to
PRISM/Storm), `show path/state <id> .`, `show qubit order .` (zero-based positions from the active simulation's
`revQVarMap`, with a warning if no simulation is available), `show prob|amp of basis '<bits>' in state <id> .` (`<bits>` lists the qubits
by position — sorted by name as described under Quantum simulation, an array's elements together in index order.
The first character is position 0 in both backends. The `quantum state:` listing prints its labels
the other way round, last position first), `run in <Prog> .` (one random
execution; prints
only `Final state (state 0)`, which the `show` commands then query), `set show timing on|off
.`, `set random seed <n> .`, `set backend mqt|dw .` (selects the simulation backend for subsequent
commands; `backend` is a reserved keyword), `set loop check on|off .` (reports loops in `atomic` that never end;
`loop` and `check` are reserved; the command-line flag `-check-atomic-loop=true|false` sets the same value before
any file is loaded), `quit .`.

**State output on wide registers.** For registers with at least as many qubits as there are bits in
`std::size_t` (64 on a 64-bit build), QRAT displays up to 1,024 nonzero terms per state and indicates
when more terms exist. Verification uses the full state. Use `show prob` or `show amp` to inspect a
particular basis state, including one omitted from the listing.

Example programs for all supported protocols (teleport, grover, loop, biteleport, entangleswap, networkcoding,
relay, secretsharing, wmgrover) live under `examples/`, each with a `.qw` source; the ones used in CTest also have
a matching `.expected` file under `test/`.

### External dependencies

- **MQT Core** (`extern/mqt-core`, unmodified upstream release 3.12.0) — the default (`mqt`) backend's decision-diagram
  quantum computation backbone; version pinned via `MQT_CORE_VERSION` in `cmake/ExternalDependencies.cmake`.
- **exact-dd** (`extern/exact-dd`, `canhminhdo/exact-dd`) — the exact (`dw`) backend's decision-diagram package;
  linked as `ExactDD` into the `Parser` static library.
- **googletest** (`extern/googletest`) — only built when `BUILD_QRAT_TESTS` is on.

All three are git submodules; if a submodule directory is empty, run `git submodule update --init --recursive`
before configuring (or let `ExternalDependencies.cmake` attempt it automatically when Git is available).

### Build layout note

Almost all real logic (AST, core, dd, model, utility, and the AST-heavy parts of the parser) is compiled into a
static library target named `Parser` (see `src/parser/CMakeLists.txt`), not the `qrat` executable target itself.
`src/CMakeLists.txt` builds the `qrat` executable from just `main.cpp` + `utility/printUtils.cpp` +
`model/{DTMC,PrismRunner,Runner,StormRunner}.cpp` and links against `Parser`. When adding a new `.cpp` file to
`src/ast`, `src/core`, `src/dd`, or `src/utility` (other than `printUtils.cpp`), add it to the `Parser` library
sources list in `src/parser/CMakeLists.txt`, not to `src/CMakeLists.txt`.
