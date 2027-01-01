# Developing geo-writer

## Design and scope

Geo-writer samples configurations to help Olympiad authors find interesting problems. The typical workload is 50–100 extra points per trial. The design favors diverse random trials over exhaustive enumeration such as [GeoGen](https://github.com/PatrikBak/GeoGen). See [the user guide](README.md) for the input grammar, complete construction and setting tables, examples and report markers.

Keep the program lightweight and C++20 compatible. Proof search filters routine claims by alternating directed angles, affine vectors, orthogonal projections and editable geometry rules until no new information appears. It introduces no auxiliary points. General polynomial elimination, trigonometry, inversion and unrestricted projective searches are outside this design. Proof traces retain the premises of each step. Numerical sampling and field arithmetic make the system heuristic.

## Contribution guidelines for humans and AI agents

- Start from the current branch and inspect local changes. Keep unrelated edits intact. Use C++20 and the existing browser modules. Keep geometry in C++ so the CLI and WebAssembly run the same calculations.
- Reproduce a failure with a small seeded input before changing inference. Test both directions of a claimed equivalence, false or degenerate inputs, and restricted scopes where relevant. Keep a regression case independent of generated IDs when possible.
- Treat sampled relations as search candidates. Provide the geometric premises and a trace for a deduction. Document any sampled branch guard. Never admit a new point just to close a proof.
- Use canonical IDs internally. Keep report labels, formatted math and copied text separate. When changing the graph format, support existing saved reports and test the reader and writer together.
- Prefer a small rule with selective joins. For a new scan, state its cost, cache immutable candidates, and benchmark dense and asymmetric scenes. Keep search order deterministic. Use private random streams for diagnostics and generalization tests.
- Run `make test` before submitting. For web changes, rebuild with `make web` and run `node tests/web.mjs`. Serve `web/` on port 8123 and run `python3 tests/browser.py` with Playwright and Chrome installed. Keep generated binaries out of commits. Report any tests you could not run.
- Update the user reference when settings, syntax or results change. Keep implementation details, rule formats and cost tables here.

## Pipeline

1. `src/options.cpp` reads settings before the construction and preserves input line numbers. `src/scene.cpp` parses nested expressions and evaluates a triangle, triangle with a side point, cyclic quadrilateral or general quadrilateral across five samples. Keep symmetry swaps involutive. The source of truth for types is the output-first signature table. Intersections involving circles require a known common point. Reject degenerate samples and intern coincident objects before forming angles.
2. In generation mode draw operands with relative weights $c^{-d}$, default $c=3$. Normalize by the largest weight in the eligible pool to avoid underflow of all weights. Use the stored construction depth during sampling. Each trial has an independent seed. Proof mode skips extension and cleanup.
3. `src/simplify.cpp` tries base-triangle centers and fourth vertices, then alternates [pattern rewrites](#writing-simplification-rules) and numerical searches until stable. The numerical pass looks up plausible targets on the first sample and requires agreement on all five. The graph is topologically reordered and replayed before committing. Remap names, twins and goals. The trial catalog interns definitions by operation and global argument IDs, including helpers in the input prefix.
4. Detect candidates, run the prover on the full configuration or the requested dependency closures, then reduce groups by proved relations. Reuse collinear arms, aggregate whole circles and lines, and group parallel families with their perpendicular partners. Keep one term per proved class and enough anchors to recover proved incidences. Fully proved groups remain optional. Representative selection examines up to 512 combinations before using a greedy fallback. Prefer eligible cyclic fours, respecting symmetric-only filtering. Compute point counts and unused labels from the selected dependencies. Intern definitions across trials and emit only those needed for displayed results.

When the browser starts sending new engine settings, bump the revision on the `app.js` script in `web/index.html`. The worker passes that revision to the Emscripten loader and WebAssembly file so browsers fetch a matching pair. Run `make web` before serving the site or copying it to a host.

## Parametric scenes

The legacy root prefix remains contiguous. In a scene starting with a free point, the first declaration occupies one root slot under the `general` header. Additional variables use `point` nodes with zero or one parent. Never intern two variables by their parent list. Parameter slots in a web report follow graph order and store a coordinate pair, a signed line distance or a circle angle. The second coordinate is padding for a slider.

`src/symmetry.cpp` enumerates disjoint assignments in increasing order of constructed partners. It rejects missing variable support, evaluates only ancestors needed to test partial constraints, and replays survivors on four additional samples. Manual selection repeats validation at each trial. Only independent images need assignments. Constructed images follow by substitution. The reverse equation for a constructed partner must be checked explicitly. The website calls the same search via bridge action 3.

## Simplifier internals

`src/rewrite.cpp` indexes typed expression trees by outer operation once per run. Each rule matches only ancestors of a candidate. The matcher and report catalog share operand normalization. The matcher tries valid permutations with a variable binding per branch. Highly symmetric nested patterns can produce many bindings. Keep patterns short and bind repeated objects early.

Instantiate a replacement with `Scene::add` to reuse its domain checks and five-sample object identity. Roll back appended helpers on failure. Only point operations increase depth. Reject any new dependency reaching the target, including through zero-depth helpers. Compare distinct ancestors with a graph walk because new helpers may still have higher IDs. After shallower ancestors stabilize, fixed-depth updates must strictly improve a finite lexicographic rank. Update the operation costs in `cost` and the cost table below together.

`make stress-cleanup` builds a standalone test for 120 scenes with 100 or 200 added points and alternating symmetry. It rebuilds each diagram independently and compares point coordinates, depths and reference order. Timing covers cleanup including the internal replay, excluding generation, the independent test replay and proof search.

For each eligible line or circumcircle, gather incident points across the five samples. `chooseAnchors` visits pairs or triples by increasing maximum depth, compares the normal rewrite rank, checks each candidate against all stored shapes and rejects cycles. Enumeration stops when the next depth exceeds the best found. For m incident points this takes at most O(m²) pair or O(m³) triple proposals, with linear storage before ranking. Keep the parameterized input prefix in order. For curves appended by tangency discovery, reuse certified members from the full prover. With local proof scopes, choose anchors numerically first so they determine the proof scope.

## Detection and proof search

The detector hashes doubled directions one pivot at a time. Inversion about the pivot turns a circumcircle into a line with the same direction as its tangent at that pivot. Mixed search uses quadratic scratch space and targets cubic work plus a quadratic pass per scene curve or sampled target, explicit curve pairs and candidate processing. Large buckets, direct fallback, geometric interning, proof search and reporting add costs. Deep mode can be much more expensive. Run `make test-tangency BENCH=1` for the independent scan comparison and `node tests/tangency-benchmark.mjs` after `make web` for full reports.

The angle index folds conjugate directions into the upper semicircle and uses the monotone key `x/(1+abs(y))`. Keys shortlist candidates. All five samples must match. For spiral similarities, group angle terms by endpoint and screen the second angle once per scope. Retry the symbolic certificates as the angle basis grows.

Each rule predicate has an exact tuple hash and argument-position buckets. The matcher starts with the smallest bucket of a bound argument. A pending fact enters the exact index before the join runs, so an exact match must precede the cursor. Only completed facts enter the positional buckets.

At a common point P, the tangent direction of (PAC) is PA + PC − AC modulo 180°. For circles (PAC) and (PBD), separately certified secants PAB and PCD cancel the first two directions. `chordContact` can therefore infer either tangency or parallel chords without expanding the combined angle certificate. A contact must still have proved membership on both circles. A sampled center or contact cannot supply a missing premise. The converse perpendicular-bisector locus, incircle side incidences and inscribed-angle checks recover alternate descriptions.

### Tangent direction equivalence

Keep marked tangencies separate in the batch-local equivalence index. After each proof closure, translate its `touching` and `tangent` facts to exact catalog IDs. For each marked point, union the two curves in a size-weighted disjoint set. A line represents its own direction. Do not union unmarked contacts, even if Feuerbach establishes tangency, and never use sampled curve numbers as proof witnesses.

At serialization, find a certified common point of each candidate and key the family by that point, the unordered pair of final direction roots and the proof status. A later trial can therefore join earlier statements. An unresolved goal never supplies a union. The first member in the existing report order represents the family. CLI definitions are collected only for visible members. Each tagged tangency alternative owns its annotations, including subsequent curve records. The browser also accepts legacy bare alternatives. Apply the full filter to individual formulations before choosing a matching representative.

### Curve identity and proof scope

`Report::registerObjects` evaluates new expressions on the first trial’s five drawings. Invalid replays and their dependents keep private identities. In `src/collate.cpp`, the first center coordinate or distance from the origin shortlists curves. Full shape agreement in all five drawings assigns a report-local number. A direction term is an implicit line with two point IDs. Named curves have singleton keys. Preserve the perpendicular split and proof status in the deduplication key. Never pass these matches into a prover.

Collect each term once per scope. Pool sampled points by curve number, but store certificates against the exact description. Emit extra definitions without changing primary dependencies, metrics or generalization replay. Both serializers use `writeEntries`. The optional indented `curve:` records follow the claim and its alternatives. The browser parser keeps their additional dependencies in `context`. Test different definitions in separate scenes with `tests/collate.cpp`.

`web/problem.js` counts uses within one formulation. Keep its LaTeX source independent of MathJax output. Encode manual labels through the subscript parser, insert the result as text and copy from the source. Add wording for new tools here and a fixture in `tests/problem.mjs`.

## Generalization replay

For a generated circumcircle, diameter or center-point circle, try each defining boundary point independently. For a retained pair, draw the new center on the perpendicular bisector. Skip pairs subsumed by a successful single-point relaxation. A center-point circle can also keep its center and vary its radius. Replay checks the marked point of each second intersection, tangent and antipode. Input circles and incircles remain fixed.

Point replacements keep an independent locus or let the point move freely. The trial caches incident curves per target. For a generated line, retain either a point or a direction. A two-point line contributes both endpoints, a bisector can rotate about the midpoint or translate normally to the segment, and a parallel or perpendicular can keep its anchor or direction. Tangents and angle bisectors can rotate about their defining point. Input lines remain fixed.

`sampleLine` draws a new direction through a retained point or a random anchor for a fixed direction in each sample. Replay only the changed descendants in topological order and check the entire representative, including every term, the perpendicular split and any right-angle constraint. Reject invalid intersections. Type B filtering stops on the first successful relaxation. The web reader recognizes replacement expressions separately from the input grammar.

## Code map

- `src/geometry.cpp` defines tool signatures and coordinate formulas. Add a signature and evaluator here, construction premises in `src/facts.cpp`, and specialized operand selection in `src/scene.cpp` if needed.
- `src/detect.cpp` hashes segments, directions, triples of points defining circles and directed angles. The expected enumeration cost and worst-case storage for ordinary configurations are cubic in the point count. First-sample hash collisions trigger comparisons on up to five samples. Dense degeneracies and hash collisions can cost more. Proof search and reporting have separate costs.
- `src/linear.hpp` implements sparse elimination over the prime field of order 1,000,000,007. Angle queries require small signed coefficients on the original equations and an even residual multiple of 90 degrees. Euclidean elimination keeps direction pivots integral so a stronger relation can replace a doubled one. This rejects ordinary illicit halving but can miss valid proofs. Affine equations have no coefficient limit.
- `src/projection.cpp` transfers affine equations to two coordinate systems along proved directions and their normals. Equal projections can yield additional directions or incidence, and the two components together can prove vector relations, equal lengths and scaled reflections.
- `src/bisectors.cpp` compares known bisectors. It merges ray names only after verifying a direction certificate and uses five samples to distinguish the two possible branches.
- `src/congruence.cpp` checks ASA, SAS and the extended sine rule. For a candidate AB = CD, try a common vertex X and a shared chord AX. If A lies on (CDX), equal absolute sines of ABX and ACX establish equal circumradii of (ABX) and (CDX). Equal absolute sines of AXB and CXD then give equal chords. The angle solver checks both signs, and the cyclicity test requires a proof unless A is an endpoint of CD. No center needs to be constructed.
- `src/prover.cpp`, `src/scan.cpp` and `src/facts.cpp` alternate deductions to a fixed point without adding auxiliary points. Read [the rule guide](#writing-inference-rules) to extend the inference corpus.
- `src/equivalence.cpp` hashes reduced direction equations across angle, direction, collinear and cyclic statements. It accounts for sign and right-angle parity and checks the original equations against the coefficient bound before merging. For lengths it compares affine displacements up to endpoint reversal and one common scale. Matching is conservative. Different proof scopes, different bases for large systems, or equivalences requiring extra inference rules can leave separate statements.
- `src/report.cpp` groups proof results and computes the author-facing labels. Add new markers in `special`.
- `src/generalize.cpp` checks only selected representatives before cross-trial deduplication. The initial prefix after cleanup determines type A. Test a free point first, then independent incident curves for fixed points. Reuse maximal lines and circles and verify implicit loci across all samples. Exclude transitive descendants, including helpers. `src/relax.cpp` freezes independent values, resamples one point on a private random stream and replays changed ancestors of the statement with the normal construction checks. Test all terms, including the perpendicular split and right-angle condition. Filter a group before committing its signature or definitions.

For development checks, run `make clean && make -j4 CPPFLAGS=-DGEO_CHECK && make test`. This checks derived angle and vector rows, line incidence and equal lengths against sample coordinates. Build normally again after `make clean`.

### Test and benchmark commands

| Command | Coverage |
| --- | --- |
| `make test` | Linear algebra, proof traces, antipodes, generation, ordering and representative selection |
| `make stress-cleanup` | Rebuild 120 simplified diagrams and verify parent order, depth and coordinates |
| `make stress` | 240 small seeded configurations. See [counts and remaining examples](tests/stress.md) |
| `make benchmark` | One complete generation run per size with seed 1 and 100, 150 or 200 additional points on a generic triangle |

The last two commands require Python 3. Benchmark times include detection, proof search and report generation. Compare builds on the same machine with the same compiler, enabled tools and rules. For a fixed scene, the prover reuses numerical right-angle candidates and skips unchanged projection frames. It uses finite-field evaluations to reject incompatible projected components early. Every surviving match still needs a proof using the full equations.

## Bash resistance

For explicit point declarations the score adds one per parameter unit above the six units of a generic triangle, counting only dependencies of the statement. A free point costs two units and a point on a line costs one. A circle parameter costs two including an allowance for the rational parametrization. A slider inherits the algebraic depth of its curve. These weights are heuristic. Existing configurations without point declarations retain the previous formula.

For each axis, start with depth zero at the given points. Each construction inherits its largest parent depth and adds one for a nonlinear operation. These operations are line intersections, feet, line reflections, isosceles trapezoids, second intersections, and circumcenters, orthocenters or circumcircles of non-original triangles. Axis-aligned feet, reflections and line-circle intersections add nothing. The same discount applies to trapezoids based on the axis and circle pairs with both centers on it.

The baseline score is `2G + 2D + N + H + 3R + V`. Explicit parameter scenes add `max(0, P - 6)` with P the total dependency weights from the README. Each shorthand root contributes two except the dependent fourth vertex in a side or cyclic configuration, which contributes one. Frame enumeration considers the first nine independent points without explicit curve parents, retaining the side exception.

- **G** sums the depths of every point occurrence in the conclusion, including repeats.
- **D** is the maximum depth and **N** counts nonlinear operations after discounts.
- **H** counts original circumcenters, orthocenters and circumcircles, plus all incenters, excenters, incircles, angle bisectors and arc midpoints. **R** is 1 if any of the latter five types occur and 0 otherwise.
- **V** is 2 for angle groups, 1 for equal lengths and 0 otherwise.

Shared dependencies count once. The estimator uses construction types and dependencies only. Nested radicals and long equality chains were outside the calibration sample.


## Rule coverage and performance

The rule files are the executable inventory. Check both implications and converse hypotheses when extending them. Numerical checks can select a valid branch of a proved disjunction.

| File | Main deductions |
| --- | --- |
| `affine.rules` | Midpoint incidence and equality, midlines, hypotenuse and isosceles projections, parallelogram diagonals and side vectors, trapezoid projections and equal legs, orthocenter altitudes, reflections and Euler relation |
| `angles.rules` | Isosceles base angles and axes, incenter and excenter directions, internal and external bisectors, reflection distance and direction, spiral and indirect similarities |
| `circles.rules` | Membership, radii and their completion, chord bisectors, central angles, diameters, tangents and alternate segments |
| `configurations.rules` | Newton–Gauss, Brocard, Pascal on a circle, Pappus, Simson and its converse, two nine-point circle cases |

A point reflection supplies a midpoint. The affine basis and projection engine also handle projections of midpoints. Equal-length classes are transitive. Circle and angle queries use directed lines modulo 180 degrees. For branch-dependent rules such as equal legs with parallel bases, retain both the parallelogram and cyclic possibilities until a sample distinguishes them.

The detector retains a single segment per line for display. In `src/scan.cpp` the prover indexes the other endpoint pairs from collinear groups. Each candidate parallel or perpendicular relation needs its own angle certificate before it reaches a rule. This lets the orthocenter and parallelogram converses use the correct vertices. The matcher plans a premise order for each trigger, prioritizing fully bound premises and then shared variables. It looks up fully bound tuples directly and otherwise scans a small index by argument position. Conclusions are tokenized once when loading the rules. Crossing rules still require explicit intersections to limit the cost on dense lines.

In `src/centers.cpp`, numerical proximity shortlists existing points for a circle. Two independent lines must contain the proposed center. A tangent normal needs a tangent fact and a proved perpendicular direction. A chord bisector needs two membership facts and a proof of equal distances. A diameter needs its diameter fact and proved collinearity. Directions must be nonparallel in all five samples, so two descriptions of one axis cannot suffice. The resulting `center` fact activates ordinary radius and tangent rules. A proved midpoint of a diameter also suffices directly.

The incenter predicates also cover excenters. The center of (IBC) lies on AI. A chord BX with AB = AX is perpendicular to AI provided A is not itself that center. Keep the unequal-distance guard, since an isosceles triangle with an excenter can violate this condition. The arc-foot rule works with an implicit center D. The antipode X of D on (ABC) makes DT perpendicular to XT, so the tangent at I to the half-sized circle is perpendicular to AI. The symmedian rules express the isogonality of the tangent intersection and the median, or of the medians to antiparallel bases. Indirect similarities also transport the circumcenter and orthocenter directions.

In `src/tangent_proofs.cpp`, each round joins lines and circles at proved incidences within the active scope. Numerical tangency only filters candidates. Every successful direction comparison carries its incidence and angle witnesses. For two circles, link all representations to a common tangent, revisiting the contact when new members or centers appear. The rule matcher receives marked contacts even when the user only asks for a downstream theorem.

In `src/tangency.cpp`, mixed discovery samples triples from a copy of the scene RNG. The full trial search rejects aliases, invalid circles and repeated triples. It stops after eight times the requested number of draws if the sample is still incomplete. If the entire triple set fits, it visits every triple. Only verified contacts materialize helper objects. The single-point incremental lookup keeps its original deterministic candidate set.

The rule `spiral.midpoint_axes` works without adding either midpoint. Suppose AB and CD meet at P, and X is the other intersection of (PAC) and (PBD). Then X is the center of a direct similarity carrying AB to CD. It carries their midpoints M and N to one another, so MXN and MPN agree modulo 180 degrees. If O lies on both perpendicular bisectors, P, M, O, N lie on the circle with diameter PO. Hence PX is perpendicular to OX. This is also the limiting conclusion if P coincides with one midpoint.

### Named configuration references

- [Newton–Gauss](https://www.cut-the-knot.org/Curriculum/Geometry/Quadri.shtml) uses the three existing diagonal midpoints of a complete quadrilateral. [Brocard](https://mathwo.github.io/assets/files/Proof_of_Brocards_Theorem_Shounak_Kar.pdf) relates the three diagonal intersections to the circumcenter.
- [Pascal](https://mathworld.wolfram.com/PascalsTheorem.html) uses three crossings and three cyclic facts sharing the same noncollinear triple. [Pappus](https://mathworld.wolfram.com/PappussHexagonTheorem.html) instead checks two alternating collinear triples.
- [Simson](https://mathworld.wolfram.com/SimsonLine.html) uses three proved pedal feet. The [nine-point circle](https://mathworld.wolfram.com/FeuerbachsTheorem.html) rules use three feet and a side midpoint or three side midpoints and a foot.

## Writing inference rules

The program reads every `.rules` file in the configured rules directory in filename order at startup. Save a change and rerun the executable. Each nonempty line gives a name, one or more premise pairs, an arrow, and one conclusion. Text after `#` is ignored.

```text
midpoint.midline mid MAB mid NAC -> parallel MNBC
isosceles.base iso XAB -> ang XA XB -AB -AB
parallelogram.sides parallel ABCD parallel ADBC -> vec A C -B -D
trapezoid.projection cyclic ABCD parallel ABCD -> proj AB A B -C -D
```

Use one uppercase letter per object. Letters are local to a rule. Repeated letters match the same object, different letters match distinct objects, and all conclusion variables must appear in the premises. To emit several conclusions, write several lines. Put premises sharing variables next to each other to reduce the number of joins.

### Facts

| Predicate and argument order | Meaning |
| --- | --- |
| `crossing XABCD` | X explicitly constructed as AB intersect CD |
| `pedal XPAB` | X is the foot of P on AB, given directly or proved by incidence and a right angle |
| `circum OABC` | O is the circumcenter of ABC, given directly or proved by equal radii |
| `mid MAB`, `col ABC`, `iso XAB` | M is the midpoint of AB, A B C collinear, XA = XB |
| `right ABC`, `bisect ABCD` | ABC is right, or BD bisects ABC internally or externally |
| `parallel ABCD`, `perp ABCD`, `eq ABCD` | AB and CD are distinct parallel lines, perpendicular lines, or equal segments |
| `cyclic ABCD` | A B C D on one circle |
| `on AL`, `member AJ`, `center OJ` | A on line L, A on circle J, O the center of J |
| `mirror XYL` | X and Y exchanged by reflection in L |
| `incircle JABC`, `nine MJ` | J is inscribed or escribed for ABC. M is a certified nine-point-circle point for its triangle |
| `feuerbach JK` | J and K are tangent by Feuerbach. Store an unmarked proof separately and emit `touching` only with a certified shared member |
| `arcaxis IABCX`, `arcfoot IABT` | X is the arc midpoint opposite the center D of (IBC). T is the foot of D on IX, so T and the midpoint of IB lie on the circle with diameter ID |
| `touching JKP` | Circles J and K are tangent at P. The matcher accepts either circle order |
| `diameter JAB`, `contact LJ`, `tangent LJA` | AB a diameter of J, L tangent to J, L tangent to J at A |
| `incenter IABC`, `orth HABC` | I an incenter or excenter of ABC, H the orthocenter |
| `bisector LABC`, `foot FAL` | L is an internal or external bisector at B of ABC, F the projection of A onto L |
| `indirect XABCD` | Triangles XAB and XCD are similar with opposite orientations |
| `turn XABCD` | Directed angle XAB equals XCD |

Both `k = diameter(A,D)` and `D = antipode(k,A)` supply the fact `diameter kAD` and membership of both endpoints. The rule `circle.diameter` gives `right AXD` for every other known member X. When the center O is available, `circle.diameter_center` also gives `mid OAD`.

The matcher registers equivalent orders for undirected pairs, collinear and cyclic sets, triangle vertices of centers, base endpoints, and right-angle endpoints. A direction shared by coincident lines is handled by the angle system. The `parallel` predicate excludes coincident lines to keep the parallelogram converse valid.

Some facts are exposed selectively to limit work. For example, the angle scan looks for shared-endpoint turns that can participate in spiral similarity and bisectors relevant to isosceles triangles. A predicate may be mathematically true without ever being materialized for a join.

### Linear conclusions

All terms are added and the sum is set to zero. A leading minus subtracts a term. Repeat a term for an integer multiple.

- `ang XA XB -AB -AB` means the sum of the two line directions equals twice the direction of AB modulo 180 degrees. One letter denotes a line object, two letters denote the line through two points. The constant `90` denotes a right angle.
- `vec A C -B -D` gives the vector relation A + C = B + D.
- `proj AB A B -C -D` projects A + B − C − D along the direction AB. The first argument can also be a line object.

### Alternative outcomes and validation

Use `unequal ABCD` as the final premise before the arrow to require different lengths AB and CD in every sampled diagram. All four letters must already be bound to points. This is a numerical nondegeneracy check. For example, the perpendicular bisectors of two chords pass through the center. If they also share a point X whose distances to the chords’ endpoints differ between chords, X cannot be that center. The bisectors coincide and the chords are parallel.

```text
circle.chord_axes iso XAB iso XCD cyclic ABCD unequal XAXC -> parallel ABCD
```

When geometry gives a finite set of outcomes, prefix a conclusion with `?` to select the branch numerically over all five samples. Supported predicates are `?col`, `?cyclic`, `?eq`, `?parallel` and `?perp`. For example, a common pair of angle bisectors may be coincident or perpendicular.

```text
bisectors.same bisect BACI bisect BACJ -> ?col AIJ
bisectors.opposite bisect BACI bisect BACJ -> ?perp AIAJ
```

Treat rules as trusted mathematical input. The parser checks syntax and bindings, but cannot establish logical validity. Check object types, nondegeneracy and converse hypotheses yourself. A numerical guard alone is insufficient justification for a new inference. Use `make clean && make CPPFLAGS=-DGEO_CHECK` and a small proof input to check new rules. Rule names appear in proof traces.

## Writing simplification rules

Create a plain text file such as `simplifications/local.rules` and rerun the generator. No rebuild is needed. All `.rules` files in the directory are loaded in filename order. Use `simplifications = path/to/folder` to select a different directory. An empty directory leaves the built-in numerical search active. Proof mode ignores these files.

Each rule has a construction pattern on the left and its proposed replacement on the right. For example, the second intersection of the two circles with diameters PQ and PR is the foot from P to QR.

```text
# Variables are local to one rule. Line breaks are optional.
circle_circle(diameter(P,Q), diameter(P,R), P)
    -> foot(P, line(Q,R))
```

Try it with the following input. The rule above is already included in [projections.rules](simplifications/projections.rules).

```text
points = 0
show_easy = true
triangle(A,B,C)
X = intersect(diameter(C,A), diameter(B,A), A)
```

The report defines a line through B and C and prints X as a foot. Both point definitions have depth one. The foot needs fewer steps. The two diameters disappear unless another displayed definition needs them.

### Syntax and matching

- Separate expressions with `->`. Write one rule after another without semicolons. Whitespace and line breaks are interchangeable. A `#` starts a comment through the end of the line.
- Use names from `./geo-writer --tools`. Calls can be nested. A bare identifier is a variable, even if its name is `A` or `B`. Begin it with a letter and continue with letters, digits or underscores.
- The left side must be a call. A variable matches a single object of the expected type. Repeated variables must match the same object. Every variable on the right must occur on the left. Additional hypotheses, reverse definitions and searches for free variables are unsupported.
- Prefer the explicit forms `intersect(L,M)`, `line_circle(L,K,P)`, `circle_circle(K,J,P)` and `antipode(K,P)` for line variables L and M, circle variables K and J and a point P. Use the explicit forms when types would be ambiguous. The parser also recognizes three-argument `intersect` with typed nested calls.
- The matcher tries interchangeable operands automatically. For example, `line(A,B)` matches `line(B,A)`, and the vertex of `angle_bisector(A,B,C)` stays in the middle. It follows the stored definitions. A point that happens to be a midpoint need not match a midpoint pattern until its definition has been simplified.
- The replacement must have the same output type. It can introduce lines and circles. An intermediate point must already exist. A bare variable on the right cannot merge two distinct objects. The generator already merges coincident objects during construction.

### Choosing a replacement

The generator checks the replacement against all five samples. It discards invalid constructions, mismatches and proposals that do not improve the current definition. Among alternatives it prefers, in order, lower depth, fewer distinct ancestor points, fewer distinct ancestor construction steps and a cheaper final operation. Break remaining ties by summing weights once per distinct operation including the target. A two-point line costs 0, ordinary constructions 1, triangle centers 2 and circles 3. For example, `tangent(diameter(A,P),P)` simplifies to `perpendicular_line(P,line(A,P))` because the latter uses a line instead of a circle. Exact ties retain the current definition.

| Final operation | Cost |
| --- | ---: |
| Midpoint, point reflection | 1 |
| Foot, antipode, parallelogram, triangle centers and other unlisted operations | 2 |
| Line reflection, intersection of two lines | 3 |
| Isosceles trapezoid | 4 |
| Line-circle intersection | 5 |
| Circle-circle intersection | 6 |

Rules and numerical cleanup run until a pass finds no improvement. The search is greedy. A different rule order can lead to different final forms. The program replays the cleaned diagram from its original vertices and falls back to the original diagram if a descendant fails the numerical checks. Numerical agreement cannot prove an identity. Test new rules on a small input with `show_easy = true` and inspect the definitions.
