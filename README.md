# geo-writer

An experimental Olympiad geometry problem generator in C++20. Start with a short construction, add random points, and look for coincidences that survive a routine proof search. See the [developer guide](DEVELOPING.md) for algorithms, rule syntax and tests.

## Quick start

Use a C++20 compiler and GNU Make. Run from the repository root so the executable can find the rule files.

```sh
make -j4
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

Begin with `triangle(A,B,C)`, `triangle_side(A,B,C,D)` (D on BC), `cyclic_quadrilateral(A,B,C,D)` or `quadrilateral(A,B,C,D)`. The four-argument form of `triangle` also puts D on BC. Names are case sensitive. Equivalent objects share one identity and names such as `_7` identify intermediate objects.

| Expression | Meaning |
| --- | --- |
| `line(A,B)`, `midpoint(A,B)`, `perp_bisector(A,B)` | Line AB, midpoint, perpendicular bisector |
| `perpendicular_line(A,l)`, `parallel_line(A,l)` | Line through A perpendicular or parallel to l |
| `angle_bisector(A,B,C)`, `external_bisector(A,B,C)` | Internal or external bisector at B |
| `reflect_line(A,l)`, `reflect_point(A,M)`, `foot(A,l)` | Mirror image, point reflection, orthogonal projection |
| `parallelogram(A,B,C)`, `trapezoid(A,B,C)` | Fourth vertex D of ABCD. For the isosceles trapezoid AB is parallel to CD |
| `circumcenter(A,B,C)`, `orthocenter(A,B,C)`, `incenter(A,B,C)`, `excenter(A,B,C)` | Triangle centers. The excenter is opposite A |
| `arc_midpoint(B,A,C)`, `opposite_arc_midpoint(B,A,C)` | Midpoint of arc BAC, or of arc BC not containing A, on the circumcircle of ABC |
| `circumcircle(A,B,C)` (also `circle(A,B,C)`), `incircle(A,B,C)` | Circumcircle or incircle |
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
| `depth_penalty = 3` | Relative weight of a depth-d operand is $c^{-d}$ for positive finite $c$. Use 1 for uniform draws or 2 for the previous weighting |
| `points = 50` | Additional points per trial. Use 0 to inspect the input alone |
| `only = line, midpoint, intersect` | Restrict random generation to the listed tools |
| `disable_coincidences = equal, angle` | Disable selected coincidence types in generation. Accepted names are `collinear`, `cyclic`, `parallel`, `perpendicular`, `equal` and `angle` |
| `disable = incircle, excenter` | Exclude tools from random generation |
| `symmetry = B, C` | Complete the construction under this swap of base points. For a side configuration only the endpoints may swap |
| `symmetric_only = true` | Require symmetric groups. Defaults to false. If enabled without a pair, assumes B and C |
| `show_equivalents = true` | List alternative statements beneath each representative. Defaults to false |
| `show_bash_score = true` | Display the structural coordinate resistance score. Hiding it leaves filtering and sorting active |
| `minimum_bash_score = 0` | Keep groups scoring at least this nonnegative integer |
| `sort_by_bash_score = true` | When enabled, rank higher scores first after symmetry, unused count and special markers |
| `show_easy = true` | Include fully proved groups. Defaults to false |
| `scope = all` or `scope = used` | Use the full trial by default. The second option reruns the prover on the ancestors of each group or goal and can be considerably slower |
| `bound = 10000` | Maximum absolute coefficient in an angle certificate |
| `simplifications = simplifications` | Directory of [definition rewrite rules](#writing-simplification-rules), separate from proof rules |
| `rules = rules` | Directory of `.rules` files, relative to the working directory or absolute |

You may repeat `only`, `disable` and `disable_coincidences`. The first `only` starts a fresh selection. Subsequent lists add or remove tools in file order. Files beginning directly with a construction still work.

The sampler chooses an enabled tool (`line` is weighted 10× higher and circumcircle is weighted 5× higher than each other tool) and draws its operands by construction depth. Base points have depth zero. Each construction adds one to the greatest depth of its inputs. At the default setting, an individual depth-2 object has one ninth the weight of a base vertex. Values below 1 favor deeper objects. It retries invalid constructions. A mirrored pair can overshoot the requested count by one. A warning indicates that the enabled tools exhausted the retry or object budget. Reuse the same build, seed, input and settings for reproducibility. Changing the penalty changes which constructions a seed produces. A stronger penalty can create denser configurations and slower proof searches.

Disabling parallelism leaves separate perpendicular pairs. Disabling perpendicularity leaves the two parallel families separate. The prover still uses internal line and distance relations even when hidden. Disabling `angle` or `cyclic` skips the corresponding cubic search, so some similarity or cyclic deductions can be lost during generation. Explicit proof mode always retains all searches.

## Reading the results

A report starts with the definitions used in the selected statements, followed by the combined theorem groups. For example, with `show_easy = true` a line might read

```text
cyclic(A, B, C, D) [two right angles] [symmetric] unused(M)  |  num_points(4) [proved]  bash(1)
```

- `unused(M)` identifies an initial point the problem can omit. This label disappears when every initial point is used.
- `num_points(4)` counts the distinct points in the primary statement and all their construction ancestors. Lines and circles contribute their defining points. Shared points count once. The semantic unused-point heuristic can flag a vertex still present in these definitions.
- `[proved]` identifies a group the prover resolved completely. By default these groups are hidden.
- `bash(1)` estimates resistance to routine coordinate calculations.

Generation tries [simpler definitions](#writing-simplification-rules) before assessing theorems, including improvements at equal depth. For example, the perpendiculars to AB at B and AC at C meet at `antipode(circumcircle(A,B,C),A)`. The program can reuse a circle already in the diagram. It checks substitutions on five samples. The cleanup is heuristic and can use constructions excluded from random sampling. Proof mode preserves the supplied definitions.

Symmetric groups appear first. Within each symmetry class, the report sorts by increasing number of points in `unused(...)`. At the same count, unmarked groups precede isosceles trapezoids and right-angle groups. Higher bash scores then come first, with discovery order breaking remaining ties. Set `sort_by_bash_score = false` to omit the score from sorting.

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

The generator takes the minimum over the formulations considered for a family in a trial, including hidden equivalents, and over candidate horizontal axes. It tries the three original triangle sides or all six vertex pairs of a quadrilateral. In `triangle_side` the fourth point is also on BC. See the [scoring formula](DEVELOPING.md#bash-resistance) for details. For a fully proved group shown with `show_easy`, the score describes the full group. Proof mode is unchanged.

### Choosing a statement

The report keeps one term from each class already proved equal or parallel up to a right angle. For collinear and cyclic groups, it can drop a point when a proved subline or subcircle retains enough anchors to recover it. Fully proved groups are visible in their original form only with `show_easy = true`.

Equivalent claims within one trial and proof scope share a representative. A collinear statement is preferred whenever one is eligible, followed by a cyclic quadrilateral, and then parallel or perpendicular lines before equal angles. The remaining preferences are symmetry, fewer required initial points, fewer distinct construction steps and lower maximum depth. It counts shared dependencies once. A symmetric statement may need a pair of terms exchanged by the swap. The search may miss alternatives in large groups.

For example, if the prover already knows that EF is perpendicular to AM, the same new claim can appear as XY parallel to EF or XY perpendicular to AM. When AM needs fewer inputs, the second formulation can mark E and F unused. Set `show_equivalents = true` to also see the other formulations and their definitions. The unused list always describes the primary statement. Alternatives may be asymmetric even for a symmetric primary.

The symmetry label compares the selected statement under the chosen swap, or the second and third base points when symmetry is not forced. The unused list includes input points outside the dependency graph. It also uses a heuristic for a free vertex appearing only through a point that can replace it, such as A in a construction using only I, B, C with I the incenter of ABC. Cyclic fours receive special labels for isosceles trapezoids and pairs of right angles.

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

The report defines a line through B and C and prints X as a foot. Both definitions have depth two. The foot needs fewer steps. The two diameters disappear unless another displayed definition needs them.

### Syntax and matching

- Separate expressions with `->`. Write one rule after another without semicolons. Whitespace and line breaks are interchangeable. A `#` starts a comment through the end of the line.
- Use names from `./geo-writer --tools`. Calls can be nested. A bare identifier is a variable, even if its name is `A` or `B`. Begin it with a letter and continue with letters, digits or underscores.
- The left side must be a call. A variable matches a single object of the expected type. Repeated variables must match the same object. Every variable on the right must occur on the left. Additional hypotheses, reverse definitions and searches for free variables are unsupported.
- Prefer the explicit forms `intersect(L,M)`, `line_circle(L,K,P)`, `circle_circle(K,J,P)` and `antipode(K,P)` for line variables L and M, circle variables K and J and a point P. Use the explicit forms when types would be ambiguous. The parser also recognizes three-argument `intersect` with typed nested calls.
- The matcher tries interchangeable operands automatically. For example, `line(A,B)` matches `line(B,A)`, and the vertex of `angle_bisector(A,B,C)` stays in the middle. It follows the stored definitions. A point that happens to be a midpoint need not match a midpoint pattern until its definition has been simplified.
- The replacement must have the same output type. It can introduce lines and circles. An intermediate point must already exist. A bare variable on the right cannot merge two distinct objects. The generator already merges coincident objects during construction.

### Choosing a replacement

The generator checks the replacement against all five samples. It discards invalid constructions, mismatches and proposals that do not improve the current definition. Among alternatives it prefers, in order, lower depth, fewer distinct ancestor points, fewer distinct ancestor construction steps and a cheaper final operation. If those costs tie, fewer distinct circle ancestors win. Each circle counts once, whether constructed with `circle`, `diameter`, `circumcircle` or `incircle`. For example, `tangent(diameter(A,P),P)` simplifies to `perpendicular_line(P,line(A,P))` because the latter uses a line instead of a circle. Exact ties retain the current definition.

| Final operation | Cost |
| --- | ---: |
| Midpoint, point reflection | 1 |
| Foot, antipode, parallelogram, triangle centers and other unlisted operations | 2 |
| Line reflection, intersection of two lines | 3 |
| Isosceles trapezoid | 4 |
| Line-circle intersection | 5 |
| Circle-circle intersection | 6 |

Rules and numerical cleanup run until a pass finds no improvement. The search is greedy. A different rule order can lead to different final forms. The program replays the cleaned diagram from its original vertices and falls back to the original diagram if a descendant fails the numerical checks. Numerical agreement cannot prove an identity. Test new rules on a small input with `show_easy = true` and inspect the definitions.
