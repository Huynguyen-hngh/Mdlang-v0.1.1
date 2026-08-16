
**Mdlang v0.1.1 - Special Update**

### 1. O(1) Dispatch Table Architecture (Replacing Classic If-Else Algorithms)

* **Eliminating If-Else:** Completely stripped out the long chains of nested `if-else` statements in the Backend during statement execution, drastically reducing execution overhead.
* **Static Mapping Array:** Shifted to a static `std::array<StmtHandler, 6>`, mapping `StmtKind` directly to its corresponding handler function in a single $O(1)$ function lookup.

### 2. Compile-Time Keyword Hashing

* **FNV-1a Hashing:** Utilized the FNV-1a algorithm to evaluate hash codes for keywords (`func`, `if`, `while`, etc.) directly at compile time (`constexpr`).
* **Ultra-Fast Token Recognition:** The Lexer now matches tokens using a single `switch-case` on hash values, bypassing costly runtime string matching.

### 3. Binary Operator Matrix

* **32-Bit Packed Keys:** Replaced nested type-checking logic (e.g., "if left is Type A and right is Type B") by bit-shifting `[Left Type]`, `[Operator]`, and `[Right Type]` into a single `uint32_t` lookup key.
* **O(1) Lookup:** All binary operations (`+`, `-`, `*`, `/`, `==`) are retrieved and dispatched instantly via `std::unordered_map` in constant time.

### 4. Complete Elimination of RTTI (Run-Time Type Information)

* **Static Casting:** Completely eliminated expensive `dynamic_cast` overhead from C++ runtime polymorphism, freeing up unnecessary CPU cycles and memory.
* **Enum Identification:** Embedded explicit `StmtKind` and `ExprKind` fields into base structs, enabling fast, safe `static_cast` operations and paving the way for Zero-Copy Memory optimization.

### 5. Feature & Syntax Upgrades

* **Multi-Variable Input:** The `input` command now officially supports reading multiple comma-separated variables in a single call (e.g., `input(a, b)`).
* **Smart Type Casting:** Introduced `TypeConverter` to automatically detect a variable's declared type and parse terminal string input into its corresponding integer/float representation.
* **Flexible String Concatenation:** Automatically coerces integers and floats into strings when performing addition (`+`) with string operands.

### 6. Bug Fixes

* **Standard Library Synchronization:** Added `<cstdint>` across all files so the C++ compiler recognizes fixed-width integer types (`uint8_t`, `uint32_t`, `uint64_t`), ensuring smooth compilation across all operating systems.
