# Lab 08 — Report

**Name:** <YOUR NAME>
**Registration:** <SETU-CODE>

Show your working throughout. A correct answer with no derivation earns little credit.

---

## Part 1 — Determination

### 1.1 Truth table

Fill in F from R1–R4, then mark T in each p column where that clause determines F (leave the others blank or write F).

| Row | m | A | B | C | D | F | p<sub>A</sub> | p<sub>B</sub> | p<sub>C</sub> | p<sub>D</sub> |
|:--:|:--:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|
| 1  | 15 | T | T | T | T | T | F | F | F | F |
| 2  | 14 | T | T | T | F | T | F | T | F | F |
| 3  | 13 | T | T | F | T | T | T | T | F | F |
| 4  | 12 | T | T | F | F | T | T | T | F | F |
| 5  | 11 | T | F | T | T | T | T | F | T | T |
| 6  | 10 | T | F | T | F | F | F | T | F | T |
| 7  | 9  | T | F | F | T | F | F | T | T | F |
| 8  | 8  | T | F | F | F | F | F | T | F | F |
| 9  | 7  | F | T | T | T | T | F | T | T | F |
| 10 | 6  | F | T | T | F | T | F | T | T | F |
| 11 | 5  | F | T | F | T | F | T | F | T | F |
| 12 | 4  | F | T | F | F | F | T | F | T | F |
| 13 | 3  | F | F | T | T | F | T | T | F | F |
| 14 | 2  | F | F | T | F | F | F | T | F | F |
| 15 | 1  | F | F | F | T | F | F | F | F | F |
| 16 | 0  | F | F | F | F | F | F | F | F | F |

### 1.2 Determination conditions (XOR method)

For each clause, show every step from p<sub>X</sub> = F<sub>X=true</sub> ⊕ F<sub>X=false</sub> to the simplified result.

**p<sub>A</sub>**

```
p_A = F(A=true) ⊕ F(A=false)
F(A=true)  = B ∨ (C ∧ D)
F(A=false) = B ∧ C
p_A = [B ∨ (C ∧ D)] ⊕ (B ∧ C)
    = (B ∧ ¬C) ∨ (¬B ∧ C ∧ D)
```

**p<sub>B</sub>**

```
p_B = F(B=true) ⊕ F(B=false)
F(B=true)  = A ∨ C
F(B=false) = A ∧ C ∧ D
p_B = (A ∨ C) ⊕ (A ∧ C ∧ D)
    = (A ∨ C) ∧ ¬(A ∧ C ∧ D)
    = (A ∧ ¬C) ∨ (A ∧ ¬D) ∨ (¬A ∧ C) ∨ (C ∧ ¬D)
```

**p<sub>C</sub>**

```
p_C = F(C=true) ⊕ F(C=false)
F(C=true)  = B ∨ (A ∧ D)
F(C=false) = A ∧ B
p_C = [B ∨ (A ∧ D)] ⊕ (A ∧ B)
    = (¬A ∧ B) ∨ (A ∧ ¬B ∧ D)
```

**p<sub>D</sub>**

```
p_D = F(D=true) ⊕ F(D=false)
F(D=true)  = (A ∧ B) ∨ (A ∧ C) ∨ (B ∧ C)
F(D=false) = (A ∧ B) ∨ (B ∧ C)
p_D = [(A ∧ B) ∨ (A ∧ C) ∨ (B ∧ C)] ⊕ [(A ∧ B) ∨ (B ∧ C)]
    = A ∧ ¬B ∧ C
```

### 1.3 Tabulation check

Each pair below consists of two rows that differ **only** in the clause being checked (row numbers shown with minterm `m = 16 − row`):

**Clause A** (pairs `(row, row + 8)`):
* (1, 9) [m15, m7]: F is T → T (no change)
* (2, 10) [m14, m6]: F is T → T (no change)
* (3, 11) [m13, m5]: F is T → F (**changes**)
* (4, 12) [m12, m4]: F is T → F (**changes**)
* (5, 13) [m11, m3]: F is T → F (**changes**)
* (6, 14) [m10, m2]: F is F → F (no change)
* (7, 15) [m9, m1]: F is F → F (no change)
* (8, 16) [m8, m0]: F is F → F (no change)
* Rows where F changes: **{3, 4, 5, 11, 12, 13}** — matches p<sub>A</sub> in the truth table.

**Clause B** (pairs differing by 4 in `m`):
* (1, 5) [m15, m11]: F is T → T (no change)
* (2, 6) [m14, m10]: F is T → F (**changes**)
* (3, 7) [m13, m9]: F is T → F (**changes**)
* (4, 8) [m12, m8]: F is T → F (**changes**)
* (9, 13) [m7, m3]: F is T → F (**changes**)
* (10, 14) [m6, m2]: F is T → F (**changes**)
* (11, 15) [m5, m1]: F is F → F (no change)
* (12, 16) [m4, m0]: F is F → F (no change)
* Rows where F changes: **{2, 3, 4, 6, 7, 8, 9, 10, 13, 14}** — matches p<sub>B</sub> in the truth table.

**Clause C** (pairs differing by 2 in `m`):
* (1, 3) [m15, m13]: F is T → T (no change)
* (2, 4) [m14, m12]: F is T → T (no change)
* (5, 7) [m11, m9]: F is T → F (**changes**)
* (6, 8) [m10, m8]: F is F → F (no change)
* (9, 11) [m7, m5]: F is T → F (**changes**)
* (10, 12) [m6, m4]: F is T → F (**changes**)
* (13, 15) [m3, m1]: F is F → F (no change)
* (14, 16) [m2, m0]: F is F → F (no change)
* Rows where F changes: **{5, 7, 9, 10, 11, 12}** — matches p<sub>C</sub> in the truth table.

**Clause D** (pairs differing by 1 in `m`):
* (1, 2) [m15, m14]: F is T → T (no change)
* (3, 4) [m13, m12]: F is T → T (no change)
* (5, 6) [m11, m10]: F is T → F (**changes**)
* (7, 8) [m9, m8]: F is F → F (no change)
* (9, 10) [m7, m6]: F is T → T (no change)
* (11, 12) [m5, m4]: F is F → F (no change)
* (13, 14) [m3, m2]: F is F → F (no change)
* (15, 16) [m1, m0]: F is F → F (no change)
* Rows where F changes: **{5, 6}** — matches p<sub>D</sub> in the truth table.
* 
### 1.4 GACC, CACC and RACC pairs

| Clause | GACC pairs | CACC pairs | RACC pairs |
|:--:|---|---|---|
| A | {3, 4, 5} × {11, 12, 13} | {3, 4, 5} × {11, 12, 13} | (3, 11), (4, 12), (5, 13) |
| B | {2, 3, 4, 9, 10} × {6, 7, 8, 13, 14} | {2, 3, 4, 9, 10} × {6, 7, 8, 13, 14} | (2, 6), (3, 7), (4, 8), (9, 13), (10, 14) |
| C | {5, 9, 10} × {7, 11, 12} | {5, 9, 10} × {7, 11, 12} | (5, 7), (9, 11), (10, 12) |
| D | {5} × {6} | {5} × {6} | (5, 6) |

### 1.5 Chosen pairs

| Clause | RACC pair (row with X true, row with X false) | Minor clause values |
|:--:|:--:|---|
| A | (5, 13) [m11, m3] | B = F, C = T, D = T |
| B | (2, 6) [m14, m10] | A = T, C = T, D = F |
| C | (5, 7) [m11, m9] | A = T, B = F, D = T |
| D | (5, 6) [m11, m10] | A = T, B = F, C = T |

Resulting set of rows: { 2 (m14), 5 (m11), 6 (m10), 7 (m9), 13 (m3) } — size: 5

---

## Part 2 — Karnaugh maps

### 2.1 Minterms

| Requirement | Minterms |
|---|---|
| R1  A ∧ B | m12, m13, m14, m15 |
| R2  A ∧ C ∧ D | m11, m15 |
| R3  B ∧ C | m6, m7, m14, m15 |
| R4  A ∧ B ∧ C ∧ D | m15 |

Σm(F) = Σm(6, 7, 11, 12, 13, 14, 15)

### 2.2 K-map of F

Mark each group. A screenshot or photo of a hand-drawn map is fine, but fill in the tables below as well.

| AB \ CD | 00 | 01 | 11 | 10 |
|:--:|:--:|:--:|:--:|:--:|
| **00** | 0 | 0 | 0 | 0 |
| **01** | 0 | 0 | **1** *(G2)* | **1** *(G2)* |
| **11** | **1** *(G1)* | **1** *(G1)* | **1** *(G1, G2, G3)* | **1** *(G1, G2)* |
| **10** | 0 | 0 | **1** *(G3)* | 0 |

| Group | Minterms | Implicant | Essential? |
|---|---|---|---|
| G1 (4-cell row AB=11) | m12, m13, m14, m15 | A ∧ B | Yes (uniquely covers m12, m13) |
| G2 (4-cell block B=1, C=1) | m6, m7, m14, m15 | B ∧ C | Yes (uniquely covers m6, m7) |
| G3 (2-cell col CD=11, A=1) | m11, m15 | A ∧ C ∧ D | Yes (uniquely covers m11) |

Minimal DNF: F = (A ∧ B) ∨ (B ∧ C) ∨ (A ∧ C ∧ D)

### 2.3 What disappeared

Which requirement was removed by minimisation, and why does removing it not change the behaviour? Can any remaining term be dropped?

Requirement **R4 (`A ∧ B ∧ C ∧ D`)** was removed by minimisation. It only covers minterm `m15` (row 1: T T T T), which is already covered by all three remaining requirements (R1, R2, and R3). Algebraically, `(A ∧ B) ∨ (A ∧ B ∧ C ∧ D) = A ∧ B` by absorption, so dropping R4 does not change the predicate's behaviour for any of the 16 input combinations.
**None** of the remaining three terms can be dropped because each is an essential prime implicant:
* Dropping `A ∧ B` leaves `m12` (row 4) and `m13` (row 3) uncovered.
* Dropping `B ∧ C` leaves `m6` (row 10) and `m7` (row 9) uncovered.
* Dropping `A ∧ C ∧ D` leaves `m11` (row 5) uncovered.

### 2.4 K-map of F̄

Σm(F̄) = Σm(0, 1, 2, 3, 4, 5, 8, 9, 10)

| AB \ CD | 00 | 01 | 11 | 10 |
|:--:|:--:|:--:|:--:|:--:|
| **00** | **1** *(H1, H2, H3, H4)* | **1** *(H1, H2, H3)* | **1** *(H1)* | **1** *(H1, H4)* |
| **01** | **1** *(H2)* | **1** *(H2)* | 0 | 0 |
| **11** | 0 | 0 | 0 | 0 |
| **10** | **1** *(H3, H4)* | **1** *(H3)* | 0 | **1** *(H4)* |

Groups of F̄ (all four are 4-cell essential prime implicants):
* H1 = {m0, m1, m2, m3} → `¬A ∧ ¬B` (uniquely covers m3)
* H2 = {m0, m1, m4, m5} → `¬A ∧ ¬C` (uniquely covers m4, m5)
* H3 = {m0, m1, m8, m9} → `¬B ∧ ¬C` (uniquely covers m9)
* H4 = {m0, m2, m8, m10} → `¬B ∧ ¬D` (uniquely covers m10)

Minimal DNF: F̄ = (¬A ∧ ¬B) ∨ (¬A ∧ ¬C) ∨ (¬B ∧ ¬C) ∨ (¬B ∧ ¬D)

### 2.5 Unique true points

| Expression | Implicant | Unique true points (minterm and row) |
|---|---|---|
| F | A ∧ B | m12 (row 4), m13 (row 3) |
| F | B ∧ C | m6 (row 10), m7 (row 9) |
| F | A ∧ C ∧ D | m11 (row 5) |
| F̄ | ¬A ∧ ¬B | m3 (row 13) |
| F̄ | ¬A ∧ ¬C | m4 (row 12), m5 (row 11) |
| F̄ | ¬B ∧ ¬C | m9 (row 7) |
| F̄ | ¬B ∧ ¬D | m10 (row 6) |

### 2.6 Near false points

| Implicant of F | Literal flipped | Near false points (minterm and row) |
|---|---|---|
| A ∧ B | A | m4 (row 12), m5 (row 11) |
| A ∧ B | B | m8 (row 8), m9 (row 7), m10 (row 6) *(m8 and m9 pair with UTPs m12 and m13)* |
| B ∧ C | B | m2 (row 14), m3 (row 13), m10 (row 6) *(m2 and m3 pair with UTPs m6 and m7)* |
| B ∧ C | C | m4 (row 12), m5 (row 11) |
| A ∧ C ∧ D | A | m3 (row 13) |
| A ∧ C ∧ D | C | m9 (row 7) |
| A ∧ C ∧ D | D | m10 (row 6) |

### 2.7 CUTPNFP set

For `A ∧ C ∧ D`, the UTP `m11` and NFPs `m3, m9, m10` are forced. Choosing `m13` (row 3) for `A ∧ B` and `m7` (row 9) for `B ∧ C` reuses `m3`, `m9`, and `m5` to achieve the minimum possible set size of 7:

| Implicant | Literal | Unique true point | Near false point |
|---|---|---|---|
| A ∧ B | A | m13 (row 3) | m5 (row 11) |
| A ∧ B | B | m13 (row 3) | m9 (row 7) |
| B ∧ C | B | m7 (row 9) | m3 (row 13) |
| B ∧ C | C | m7 (row 9) | m5 (row 11) |
| A ∧ C ∧ D | A | m11 (row 5) | m3 (row 13) |
| A ∧ C ∧ D | C | m11 (row 5) | m9 (row 7) |
| A ∧ C ∧ D | D | m11 (row 5) | m10 (row 6) |

Resulting set: { 3 (m13), 5 (m11), 6 (m10), 7 (m9), 9 (m7), 11 (m5), 13 (m3) } — size: 7

---

## Part 3 — Test suites

| Test row label | Suite | Row | m | A B C D | Expected F | Came from |
|---|---|:--:|:--:|:--:|:--:|---|
| Row2_m14_T_T_T_F | Determination | 2 | 14 | T T T F | T | RACC pair for B: (2, 6) |
| Row5_m11_T_F_T_T | Determination | 5 | 11 | T F T T | T | RACC pairs for A: (5, 13), C: (5, 7), D: (5, 6) |
| Row6_m10_T_F_T_F | Determination | 6 | 10 | T F T F | F | RACC pairs for B: (2, 6), D: (5, 6) |
| Row7_m9_T_F_F_T | Determination | 7 | 9 | T F F T | F | RACC pair for C: (5, 7) |
| Row13_m3_F_F_T_T | Determination | 13 | 3 | F F T T | F | RACC pair for A: (5, 13) |
| Row3_m13_T_T_F_T | DNF | 3 | 13 | T T F T | T | UTP of A ∧ B (pairs with m5, m9) |
| Row5_m11_T_F_T_T | DNF | 5 | 11 | T F T T | T | UTP of A ∧ C ∧ D (pairs with m3, m9, m10) |
| Row6_m10_T_F_T_F | DNF | 6 | 10 | T F T F | F | NFP of (A ∧ C ∧ D, D) |
| Row7_m9_T_F_F_T | DNF | 7 | 9 | T F F T | F | NFP of (A ∧ B, B) and (A ∧ C ∧ D, C) |
| Row9_m7_F_T_T_T | DNF | 9 | 7 | F T T T | T | UTP of B ∧ C (pairs with m3, m5) |
| Row11_m5_F_T_F_T | DNF | 11 | 5 | F T F T | F | NFP of (A ∧ B, A) and (B ∧ C, C) |
| Row13_m3_F_F_T_T | DNF | 13 | 3 | F F T T | F | NFP of (B ∧ C, B) and (A ∧ C ∧ D, A) |

Number of tests: Determination = 5 , DNF = 7 , all passing? Yes *(confirm after you run `ctest`)*

---

## Part 4 — Automation

* Command used to run your script:
* What your oracle is, and why it is independent of the C++ code:
* Summary of the run against the starter (how many conditions failed):
* Summary of the final run:

Paste the table your script printed for the final run here.

---

## Part 5 — Comparison of the two methods (300–500 words)

Which conditions does each suite use that the other does not? What kind of fault in `evaluateSmokePurge()` could pass every test in the Determination suite but fail the DNF suite? Give a concrete faulty expression and show, using your conditions table, which row exposes it. Which suite would you keep if you could only keep one, and why?

---

## Screenshots

* `screenshots/vscode.png`
* `screenshots/terminal.png`
