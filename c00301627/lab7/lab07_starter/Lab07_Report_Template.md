# Lab 07 — Report

**Name:** <Ostap Boychuk>
*StudentID:** <  c00301627  >

## Build and run

```
cmake -S . -B build
cmake --build build --target lab07_tests
./build/lab07_tests --gtest_color=yes
```

## My CACC rows

Fill in the pairs you added:

| Major | Row 1 (major = T) | Row 2 (major = F) |
|-------|-------------------|-------------------|
| G     |A=T, B=F, C=T, G=T, D=T -> P=true|A=T,B=F,C=T,G=F,D=T → P=false|
| D     |A=T, B=F, C=T, G=T, D=T -> P=true|A=T,B=F,C=T,G=T,D=F → P=false|

## Report (150–250 words)

Explain, in your own words, why the disjunction `(A ∨ B)` needs two determining pairs — one for A and one for B — instead of one shared pair. What value must the *minor* take to make the major "matter"?

The predicate is P = (A or B) and C and G and D. For CACC, a major clause must be able to changed P by itself while the other clauses stays fixed. A and B sit inside an OR, so they cannot share one one determinig pair.
If B is already true, the A or B is true no matter what A is. Flipping A does not change P, so A does not detenmine P. To make A matter, the minor B must be false. them A or B equals A and flipping A flips that whole part of P with C, G, D held true.

The same idea applies to B, if A is already true, flipping B does nothing. So to make B matter, the minoe A must be false. That is why A and B each need their own pair. For an OR, the other operand must be false so the major is the one that deides whether the OR is true or false.

## Screenshots

* `screenshots/vscode.png`
* `screenshots/terminal.png`
