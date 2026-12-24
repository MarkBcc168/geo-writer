# Prover stress test

Build with `make`, then run `python3 tests/stress.py` from the repository root. Each seed runs separately with all coincidence types enabled. Counts are groups with at least one unproved relation, before deduplication across seeds. The baseline is commit `55a3920` with its own rules. Both runs used GCC 14 and libstdc++. Random sampling can differ across standard libraries.

| Input | +8 points, seeds 1–30, before → after | +12 points, seeds 31–60, before → after |
| --- | ---: | ---: |
| Triangle | 231 → 4 | 502 → 33 |
| Triangle with B,C symmetry | 371 → 0 | 880 → 85 |
| Triangle with only midpoints, point reflections and parallelograms | 102 → 0 | 419 → 0 |
| Cyclic quadrilateral | 140 → 0 | 252 → 23 |
| Total | 844 → 4 | 2053 → 141 |

The table above counts groups before report simplification. Running the same inputs with representative selection on GCC 14 gives one displayed representative for +8 and 46 for +12 (13 triangle, 26 symmetric, 0 affine, 7 cyclic). The reduction from 145 groups to 47 comes from grouping equivalent statements. The underlying proof search is unchanged.

A single missing fact may account for many groups. For example, all four remaining groups in the first batch come from the same configuration. The second batch was also used to refine rules. These counts measure regression coverage, not the probability of proving a new problem. Sample-based branch choices and prime-field elimination are heuristic. The test does not certify completeness or soundness.

## How some misses were resolved

- **Affine directions.** In the affine-only seed 2 run, use A as origin and write B and C as b and c. In the notation of the regression in `tests/run.sh`, substitution gives Q=2b−2c, R=3c−2b, S=3c−b and W=b+c/2. Hence R−Q=5c−4b and W−S=−(R−Q)/2. Reducing vectors to a common one-dimensional span proves the result without needing a midpoint chain.
- **Reflected directions.** For triangle seed 7 let M be the midpoint of AB, D the point reflection of C in A and T the fourth vertex of the isosceles trapezoid CABT, constructed by `T=trapezoid(C,A,B)`. In coordinates with C at the origin, A=(1,0), B=(u,v), the vectors CM and TD have components ((1+u)/2,v/2) and (1+u,−v). Recognizing the same scale with one sign reversed proves the required angle equality.
- **Bisectors.** For symmetric seed 11 let I be the incenter of ABC, J and K the incenters of BIA and CIA. The adjacent angles BAI and IAC agree. Their internal halves JAI and IAK therefore add to BAI. This explains why the prover compares the parent angles before choosing the branch for the two bisectors.
- **Matched triangles.** For symmetric seed 28, reflect B and C in the external bisector at A to obtain U and V. The indirect similarity fixing A and taking B to C takes U to V. It also takes the midpoints of AU, AV to each other, the projections of U,V on AB,AC to each other, and the corresponding A-excenters to each other. Joining two indirect AA similarities on a common side recovers the missing angle between the projection and excenter segments.

## Three remaining examples

Run each linked file in proof mode as supplied. The derivations below check one missed goal per configuration for generic, nondegenerate inputs. They use coordinate identities outside the current linear engines. They do not establish that a shorter synthetic proof is impossible.

### [Arc and point reflection](../examples/unproved/arc.geo) — triangle seed 10, +8

I is the incenter, D the second intersection of the external bisector at B with the circumcircle, and X the reflection of A in I. The prover misses $\angle CID=\angle CXA$.

Put $A=-1$, $C=1$ in the complex plane with B above the real axis. The arc midpoint D has coordinate $id$ where $d=\cot(B/2)$. Write $I=z=x+iy$. Since $\angle AIC=90^\circ+B/2$, taking its cotangent gives $d(1-|z|^2)=2y$. Now $X=2z+1$, so the angle equality is equivalent to the following quotient being real.

$$
\frac{(D-I)(C-X)}{(C-I)(A-X)}
=\frac{z(z-id)}{z^2-1}.
$$

After multiplication by the conjugate denominator the imaginary part of the numerator is $x[d(1-|z|^2)-2y]=0$.

### [Incenter and altitude](../examples/unproved/altitude.geo) — triangle seed 43, +12

Let I be the incenter, F the foot of B on AC, H the orthocenter of ICA and T the fourth vertex of the isosceles trapezoid ACHT. The prover misses the collinearity of I,F,T.

Put $A=(0,0)$, $C=(1,0)$ and $I=(x,y)$. The two altitudes give $H=(x,x(1-x)/y)$, so $T=(1-x,x(1-x)/y)$. The x-intercept of IT is

$$
\frac{(1-x)(x^2-y^2)}{x(1-x)-y^2}.
$$

It equals the abscissa of B. Indeed the slopes of AB and CB are $2xy/(x^2-y^2)$ and $-2(1-x)y/((1-x)^2-y^2)$ by angle doubling. Intersect these two lines to obtain the same expression.

### [Foot and two centers](../examples/unproved/orthocenter.geo) — triangle seed 34, +12

Let F be the foot of C on AB, O the circumcenter of ABC, and H the orthocenter of CBO. The prover misses $\angle CFH=\angle OFA$.

Take B as origin and AB horizontal. Write $C=(u,v)$, $F=(u,0)$ and $N=(-v,u)$ for a vector perpendicular to C. The perpendicular bisector of BC contains O. The altitude from O is perpendicular to BC and contains H, so $O=C/2+kN$ and $H=C/2+lN$. From $(H-C)\cdot O=0$ we get $kl=1/4$. The product of the horizontal components of FO and FH minus the product of their vertical components is $(u^2-v^2)(1/4-kl)=0$. Thus their directions add to 90 degrees modulo 180, as claimed.
