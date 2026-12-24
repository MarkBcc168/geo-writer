# geo-writer

An experimental Olympiad geometry problem generator in C++20. Start with a short construction, add random points, and look for coincidences that survive a routine proof search. The original design is in [prompt.md](prompt.md).

## Quick start

Use a C++20 compiler and GNU Make. Run from the repository root so the executable can find the rule files.

```sh
make -j4
make test
./geo-writer examples/triangle.geo
./geo-writer examples/proof.geo
```

Put settings at the top of each `.geo` file, before the starting configuration. Omitted settings keep their defaults. For example, save the following as `problem.geo` and run `./geo-writer problem.geo` to check two goals.

An omitted file means standard input. Write one statement per line. Use `#` for comments and parentheses for nested constructions.

```text
mode = proof

triangle(A, B, C)
M = midpoint(B, C)
p = perp_bisector(A, M)
E = intersect(p, line(A, C))
F = intersect(p, line(A, B))
prove equal(E, A, E, M)
prove perpendicular(E, F, A, M)
```

Generation writes the trial number, seed and actual point count to standard error. Use `./geo-writer problem.geo > theorems.txt` to save just the combined report. Add `2> progress.log` to save the progress messages and warnings separately.

Generation ignores the goals. Proof mode runs once on the supplied construction without random extensions. Each goal gets a numbered derivation, `NOT PROVED` if the search ran out of deductions, or `NUMERICAL MISMATCH` if a sample failed. The last two statuses are normal results. Input errors exit with code 2.

## Construction language

Begin with `triangle(A,B,C)`, `triangle_side(A,B,C,D)` (D on BC), `cyclic_quadrilateral(A,B,C,D)` or `quadrilateral(A,B,C,D)`. The four-argument form of `triangle` also puts D on BC. Names are case sensitive. Equivalent objects share their first definition and names such as `_7` identify intermediate objects.

| Expression | Meaning |
| --- | --- |
| `line(A,B)`, `midpoint(A,B)`, `perp_bisector(A,B)` | Line AB, midpoint, perpendicular bisector |
| `perpendicular_line(A,l)`, `parallel_line(A,l)` | Line through A perpendicular or parallel to l |
| `angle_bisector(A,B,C)`, `external_bisector(A,B,C)` | Internal or external bisector at B |
| `reflect_line(A,l)`, `reflect_point(A,M)`, `foot(A,l)` | Mirror image, point reflection, orthogonal projection |
| `parallelogram(A,B,C)`, `trapezoid(A,B,C)` | Fourth vertex D of ABCD. For the isosceles trapezoid AB is parallel to CD |
| `circumcenter(A,B,C)`, `orthocenter(A,B,C)`, `incenter(A,B,C)`, `excenter(A,B,C)` | Triangle centers. The excenter is opposite A |
| `circumcircle(A,B,C)`, `incircle(A,B,C)` | Circumcircle or incircle |
| `diameter(A,B)`, `circle(O,A)` | Circle on diameter AB or centered at O through A |
| `antipode(k,A)` | Point diametrically opposite A on circle k. A must lie on k. The reversed argument order also works |
| `tangent(k,A)` | Tangent at a known point A on circle k |
| `intersect(l,m)` | Intersection of two lines |
| `intersect(l,k,A)`, `intersect(k,h,A)` | Other intersection given a known common point A. Also named `line_circle` and `circle_circle` |

Goal forms are `prove collinear(A,B,C)`, `prove cyclic(A,B,C,D)`, `prove parallel(A,B,C,D)`, `prove perpendicular(A,B,C,D)`, `prove equal(A,B,C,D)`, `prove angle(A,B,C,D,E,F)` and `prove midpoint(M,A,B)`. Four-argument pair comparisons refer to AB and CD. Angles ABC and DEF are directed modulo 180 degrees. The detector omits straight angles.

For example, the diameter AD gives both right angles immediately, even without constructing the center.

```text
mode = proof
triangle(A,B,C)
k = circumcircle(A,B,C)
D = antipode(k,A)
prove perpendicular(A,B,B,D)
prove perpendicular(A,C,C,D)
```

## File settings

Use one `key = value` per line. Blank lines and comments are allowed. For example, replace `mode = proof` above with the following settings to generate two symmetric trials.

```text
mode = generate
seed = 17
trials = 2
points = 30
symmetry = B, C
symmetric_only = true
show_easy = false
```

Run settings are read from the file or standard input. The informational commands `./geo-writer --help` and `./geo-writer --tools` remain available. The latter lists tool names and types (P point, L line, C circle).

| Setting | Effect |
| --- | --- |
| `mode = generate` or `mode = proof` | Generate by default |
| `seed = 1` | First seed. Trial i uses seed + i − 1 |
| `trials = 1` | Number of generation trials |
| `points = 50` | Additional points per trial. Use 0 to inspect the input alone |
| `only = line, midpoint, intersect` | Restrict random generation to the listed tools |
| `disable_coincidences = equal, angle` | Disable selected coincidence types in generation. Accepted names are `collinear`, `cyclic`, `parallel`, `perpendicular`, `equal` and `angle` |
| `disable = incircle, excenter` | Exclude tools from random generation |
| `symmetry = B, C` | Complete the construction under this swap of base points. For a side configuration only the endpoints may swap |
| `symmetric_only = true` | Require symmetric groups. Defaults to false. If enabled without a pair, assumes B and C |
| `show_equivalents = true` | List alternative statements beneath each representative. Defaults to false |
| `show_bash_score = true` | Display the structural coordinate resistance score. Hiding it leaves filtering and sorting active |
| `minimum_bash_score = 0` | Keep groups scoring at least this nonnegative integer |
| `sort_by_bash_score = false` | When enabled, rank higher scores first after symmetry, unused count and special markers |
| `show_easy = true` | Include fully proved groups. Defaults to false |
| `scope = all` or `scope = used` | Use the full trial by default. The second option reruns the prover on the ancestors of each group or goal and can be considerably slower |
| `bound = 10000` | Maximum absolute coefficient in an angle certificate |
| `rules = rules` | Directory of `.rules` files, relative to the working directory or absolute |

You may repeat `only`, `disable` and `disable_coincidences`. The first `only` starts a fresh selection. Subsequent lists add or remove tools in file order. Files beginning directly with a construction still work.

The sampler chooses an enabled tool and weights eligible input objects by 2 raised to minus their construction depth. It retries invalid constructions. A mirrored pair can overshoot the requested count by one. A warning indicates that the enabled tools exhausted the retry or object budget. Reuse the same build, seed, input and settings for reproducibility. Antipode is enabled by default. Use `disable = antipode` to replay seeds from the previous tool set.

Disabling parallelism leaves separate perpendicular pairs. Disabling perpendicularity leaves the two parallel families separate. The prover still uses internal line and distance relations even when hidden. Disabling `angle` or `cyclic` skips the corresponding cubic search, so some similarity or cyclic deductions can be lost during generation. Explicit proof mode always retains all searches.

## Reading the results

Symmetric groups appear first. Within each symmetry class, the report sorts by increasing number of points in `unused(...)`. At the same count, unmarked groups precede isosceles trapezoids and right-angle groups. Ties retain discovery order.

All trials contribute to one report. Each generated name has one definition throughout the report. Repeated groups appear once, even when construction order, interchangeable arguments or the orientation of all the angles changes. The first displayed occurrence supplies the annotations. Different constructions that happen to define the same point in separate trials may still produce separate groups.

Angles at a vertex use one representative per incident line. For example, when P, Q and R are collinear, angle XPQ and angle XPR count as one term. Equalities that collapse to a single term disappear. Direction groups use `(parallel family) perp (parallel family)`. The remaining relations are **candidates for investigation**. Five numerical samples cannot guarantee a theorem, and the prover is incomplete.

### Bash resistance

A larger `bash(n)` suggests more algebra in a routine coordinate solution. These **provisional** bands come from experiments on generic triangles. The score is a ranking aid. A short synthetic solution, an unexpected cancellation or a clever choice of coordinates can still make a high-scoring problem easy.

| Score | Provisional interpretation |
| ---: | --- |
| 0–5 | Very susceptible to a direct bash |
| 6–9 | Easy |
| 10–15 | Moderate |
| 16–20 | Relatively resistant |
| 21+ | Worth investigating carefully |

For example, put these settings before the construction to keep scores of at least 10 and prioritize larger scores within each existing sort category.

```text
minimum_bash_score = 10
sort_by_bash_score = true
```

The generator takes the minimum over the formulations considered for a family in a trial, including hidden equivalents, and over candidate horizontal axes. It tries the three original triangle sides or all six vertex pairs of a quadrilateral. In `triangle_side` the fourth point is also on BC. The existing search limit for equivalent statements still applies. For a fully proved group shown with `show_easy`, the score describes the full group. Proof mode is unchanged.

For each axis, start with depth zero at the given points. Each construction inherits its largest parent depth and adds one for a nonlinear operation. These operations are line intersections, feet, line reflections, isosceles trapezoids, second intersections, and circumcenters, orthocenters or circumcircles of non-original triangles. Axis-aligned feet, reflections and line-circle intersections add nothing. The same discount applies to trapezoids based on the axis and circle pairs with both centers on it.

The score is `2G + 2D + N + H + 3R + V`.

- **G** sums the depths of every point occurrence in the conclusion, including repeats.
- **D** is the maximum depth and **N** counts nonlinear operations after discounts.
- **H** counts original circumcenters, orthocenters and circumcircles, plus all incenters, excenters, incircles and angle bisectors. **R** is 1 if any of the latter four types occur and 0 otherwise.
- **V** is 2 for angle groups, 1 for equal lengths and 0 otherwise.

Shared dependencies count once. The estimator uses construction types and dependencies only. Nested radicals and long equality chains were outside the calibration sample.

### Choosing a statement

The report keeps one term from each class already proved equal or parallel up to a right angle. For collinear and cyclic groups, it can drop a point when a proved subline or subcircle retains enough anchors to recover it. Fully proved groups are visible in their original form only with `show_easy = true`.

Equivalent claims within one trial and proof scope share a representative. The search prefers symmetry, then fewer required initial points, fewer distinct construction steps and lower maximum depth. It counts shared dependencies once. A symmetric statement may need a pair of terms exchanged by the swap. The search tries up to 512 combinations and uses a greedy fallback for larger products.

For example, if the prover already knows that EF is perpendicular to AM, the same new claim can appear as XY parallel to EF or XY perpendicular to AM. When AM needs fewer inputs, the second formulation can mark E and F unused. Set `show_equivalents = true` to also see the other formulations and their definitions. The unused list always describes the primary statement. Alternatives may be asymmetric even for a symmetric primary.

The symmetry label compares the selected statement under the chosen swap, or the second and third base points when symmetry is not forced. The unused list includes input points outside the dependency graph. It also uses a heuristic for a free vertex appearing only through a point that can replace it, such as A in a construction using only I, B, C with I the incenter of ABC. Cyclic fours receive special labels for isosceles trapezoids and pairs of right angles.

## Development

- `src/geometry.cpp` defines tool signatures and coordinate formulas. Add a signature and evaluator here, construction premises in `src/facts.cpp`, and specialized operand selection in `src/scene.cpp` if needed.
- `src/detect.cpp` hashes segments, directions, triples of points defining circles and directed angles. The expected enumeration cost and worst-case storage for ordinary configurations are cubic in the point count. First-sample hash collisions trigger comparisons on up to five samples. Dense degeneracies and hash collisions can cost more. Proof search and reporting have separate costs.
- `src/linear.hpp` implements sparse elimination over the prime field of order 1,000,000,007. Angle queries require small signed coefficients on the original equations and an even residual multiple of 90 degrees. Euclidean elimination keeps direction pivots integral so a stronger relation can replace a doubled one. This rejects ordinary illicit halving but can miss valid proofs. Affine equations have no coefficient limit.
- `src/projection.cpp` transfers affine equations to two coordinate systems along proved directions and their normals. Equal projections can yield additional directions or incidence, and the two components together can prove vector relations, equal lengths and scaled reflections.
- `src/bisectors.cpp` compares known bisectors. It checks the parent equations first and uses five samples to distinguish the two possible branches. `src/congruence.cpp` checks corresponding angles and equal sides for ASA and SAS.
- `src/prover.cpp`, `src/scan.cpp` and `src/facts.cpp` alternate deductions to a fixed point without adding auxiliary points. Read [the rule guide](rules/README.md) to extend the inference corpus.
- `src/equivalence.cpp` hashes reduced direction equations across angle, direction, collinear and cyclic statements. It accounts for sign and right-angle parity and checks the original equations against the coefficient bound before merging. For lengths it compares affine displacements up to endpoint reversal and one common scale. Matching is conservative. Different proof scopes, different bases for large systems, or equivalences requiring extra inference rules can leave separate statements.
- `src/report.cpp` groups proof results and computes the author-facing labels. Add new markers in `special`.

For development checks, run `make clean && make -j4 CPPFLAGS=-DGEO_CHECK && make test`. This checks derived angle and vector rows, line incidence and equal lengths against sample coordinates. Build normally again after `make clean`.

### Test and benchmark commands

| Command | Coverage |
| --- | --- |
| `make test` | Linear algebra, proof traces, antipodes, generation, ordering and representative selection |
| `make stress` | 240 small seeded configurations. See [counts and remaining examples](tests/stress.md) |
| `make benchmark` | One complete generation run per size with seed 1 and 100, 150 or 200 additional points on a generic triangle |

The last two commands require Python 3. Benchmark times include detection, proof search and report generation. Compare builds on the same machine with the same compiler, enabled tools and rules. For a fixed scene, the prover reuses numerical right-angle candidates and skips unchanged projection frames. It uses finite-field evaluations to reject incompatible projected components early. Every surviving match still needs a proof using the full equations.
