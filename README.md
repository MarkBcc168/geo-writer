# geo-writer

An experimental Olympiad geometry problem generator in C++20. Start with a short construction, add random points, and look for coincidences that survive a routine proof search. See the [developer guide](DEVELOPING.md) for algorithms, rule syntax and tests. This program is inspired by [Patrik Bak's Geogen](https://github.com/PatrikBak/GeoGen).

## How it works

1. Describe a starting figure and optionally select a symmetry. The generator builds the same construction on five sampled drawings.
2. Each trial adds random points, lines and circles. Cleanup looks for simpler ways to define them.
3. The detector looks for relations that hold in every drawing. The prover tries directed angles, affine vectors, projections and geometric rules using the available points.
4. The report groups equivalent claims, hides routine results by default and suggests hypotheses you may be able to weaken. A surviving claim still needs a human proof.

Use the [browser explorer](#browser-explorer) for interactive diagrams or the [command line](#quick-start) for generation and proof traces. See the [construction reference](#construction-language), [settings](#file-settings) and [results guide](#reading-the-results).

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

## Browser explorer

The website runs generation and diagram calculations locally in a Web Worker. It needs only a static HTTP host. For a ready-to-serve build, download the **geo-writer-web** artifact from a successful **Browser build** on GitHub Actions and extract it into one directory.

To build from source, install the [Emscripten SDK](https://emscripten.org/docs/getting_started/downloads.html), then run these commands from the repository root. The workflow uses Emscripten 4.0.15.

```sh
# Replace /path/to/emsdk with your SDK directory
/path/to/emsdk/emsdk install 4.0.15
/path/to/emsdk/emsdk activate 4.0.15
source /path/to/emsdk/emsdk_env.sh
make web
node tests/web.mjs
python3 -m http.server 8000 --directory web
```

Open [localhost:8000](http://localhost:8000). The build generates `web/engine.mjs` and `web/engine.wasm` and embeds the two rule directories. Rebuild after changing the C++ code or the bundled rules. For deployment copy the HTML, CSS, JS, MJS and WASM files together. Serve WASM as `application/wasm` and JavaScript modules as `text/javascript`. Opening the HTML directly with a file URL will usually block the worker.

1. Enter the starting construction without CLI settings. The controls default to 10 trials, 50 additional points, B/C symmetry and a random seed. The browser and CLI accept the same point and trial counts. Large searches can exhaust memory or take a long time. Use **Cancel** to stop a run. Advanced settings allow local rule files. A selection replaces the corresponding bundled directory.
2. Generate, then browse with the list or arrows. Open **Filters** to combine inclusive minimum and maximum bash scores and point counts, unused points, symmetry, generalizations, proof status, special markers and coincidence types. The categories intersect. Within each checklist any checked item matches, and an empty checklist imposes no restriction. **None** matches statements without special markers, regardless of proof or symmetry. Clearing filters preserves the sort order. Choose an equivalent statement to see its own dependencies. The score and point count describe the representative, except that each grouped tangency has its own metrics.
3. Drag green vertices to move the construction. In a cyclic quadrilateral they stay on the unit circle. For a triangle with a point on BC, dragging that point slides it along BC. Drag the background to pan and use the zoom controls for crowded diagrams. Reset the view if a construction becomes degenerate.
4. Choose **Auto-rename** beside **Construction** to label the current theorem and its equivalents. The displayed statement gets first choice of names. **Rename objects** lets you override any suggestion. Manual edits survive **Undo** and are local to the theorem.
5. **Copy** copies the displayed definitions and goal as plain text. Subscripts keep their source spelling, such as `X_B` or `X_{BC}`. This text is for sharing. Mathematical labels like `(ABC)` and the goal line are outside the generator input syntax.
6. **Problem** gives a short statement for the selected formulation. **Copy LaTeX** copies the prose with inline math, even if MathJax has not loaded. Renaming a point updates both. A two-point line uses its endpoints. Single-use curves appear directly in the sentence and reused circles receive Greek names unless you named them manually.
7. **Save report** downloads JSON with the construction graph, theorem groups, settings, actual seed, point labels and diagram positions. **Import report** restores it without another search. Plain CLI text lacks the graph and cannot be imported.

Auto-renaming keeps base vertices and free points. It favors `D,E,F` on the sides opposite `A,B,C`, uses `I,H,O` for centers and `M,N,L` for midpoints, and uses indices such as `O_B,O_C` or numbers to distinguish related points. A numeric subscript can carry over from another point, so a center distinguished by `M_1` can be `O_1` if that label is available. Midpoints without a distinguishing point use available letters before numbering them. A single reflection gets a prime. Reflections of P across AB and AC get `P_B` and `P_C`. For paired reflections and arc midpoints, a unique changed base vertex takes priority when several pairs swap. If the construction gives no distinguishing point, names start at `P_1` and `P_2`. Lines through `P_B` and `P_C` use short labels such as `l_B` and `l_C`. Manual nested subscripts retain their grouping when copied. A second index on the same base uses a comma, as in `P_{A,B}`. Other symmetric pairs get names like `P,Q` or `X,Y`. Lines and circles follow their defining points, for example `PQ`, `l_P`, `(PQR)`, `(P,Q)` and `(PQ)`. These are heuristics informed by the [2006](https://www.imo-official.org/assets/documents/problems/2006/IMO2006SL.pdf) and [2012](https://www.imo-official.org/assets/documents/problems/2012/IMO2012SL.pdf) IMO Shortlists. Older reports lack explicit symmetry pairs, so some pairs may go unrecognized.

Preferences, including selected rule file contents, are stored in this browser when local storage is available. The seed is never saved as a preference. The generator is heuristic, and a draggable diagram is a way to investigate a claim, not a proof.


## Construction language

Use independent points as described below or begin with `triangle(A,B,C)`, `triangle_side(A,B,C,D)` (D on BC), `cyclic_quadrilateral(A,B,C,D)` or `quadrilateral(A,B,C,D)`. The four-argument form of `triangle` also puts D on BC. Names are case sensitive. Equivalent objects share one identity and names such as `_7` identify intermediate objects.

A leading underscore reserves a point, line or circle for explicit use. Anonymous nested constructions are reserved too. For example,

```text
triangle(A,B,C)
_k = tangent(A,circumcircle(A,B,C))
X = intersect(_k,line(B,C))
```

Here X is available for random generation. The tangent, circumcircle and nested line stay out of the sampling pool until independently constructed at random. A public alias also enables sampling. These helpers can still appear in proofs, simplifications and reports. Definitions in CLI reports expand anonymous arguments by one level.

| Expression | Meaning |
| --- | --- |
| `line(A,B)`, `midpoint(A,B)`, `perpendicular_bisector(A,B)` (alias `perp_bisector(A,B)`) | Line AB, midpoint, perpendicular bisector |
| `perpendicular_line(A,l)`, `parallel_line(A,l)` | Line through A perpendicular or parallel to l |
| `angle_bisector(A,B,C)`, `external_bisector(A,B,C)` | Internal or external bisector at B |
| `reflect_line(A,l)`, `reflect_point(A,M)`, `foot(A,l)` | Mirror image, point reflection, orthogonal projection |
| `parallelogram(A,B,C)`, `trapezoid(A,B,C)` | Fourth vertex D of ABCD. For the isosceles trapezoid AB is parallel to CD |
| `circumcenter(A,B,C)`, `orthocenter(A,B,C)`, `incenter(A,B,C)`, `excenter(A,B,C)` | Triangle centers. The excenter is opposite A |
| `arc_midpoint(B,A,C)`, `opposite_arc_midpoint(B,A,C)` | Midpoint of arc BAC, or of arc BC not containing A, on the circumcircle of ABC |
| `circumcircle(A,B,C)` (also `circle(A,B,C)`), `incircle(A,B,C)` | Circumcircle or incircle |
| `diameter(A,B)`, `circle(O,A)` | Circle on diameter AB or centered at O through A |
| `antipode(k,A)` | Point diametrically opposite A on circle k. A must lie on k. The reversed argument order also works |
| `tangent(k,A)` | Tangent at a known point A on circle k, in either argument order |
| `intersect(l,m)` | Intersection of two lines |
| `intersect(l,k,A)`, `intersect(k,h,A)` | Other intersection given a known common point A. Also named `line_circle` and `circle_circle` |

Goal forms are `prove collinear(A,B,C)`, `prove cyclic(A,B,C,D)`, `prove parallel(A,B,C,D)`, `prove perpendicular(A,B,C,D)`, `prove equal(A,B,C,D)`, `prove angle(A,B,C,D,E,F)`, `prove midpoint(M,A,B)`, `prove tangent_line(l,w)` and `prove tangent_circle(w,v)`. Four-argument pair comparisons refer to AB and CD. Angles ABC and DEF are directed modulo 180 degrees. The detector omits straight angles.

For example, the diameter AD gives both right angles immediately, even without constructing the center.

```text
mode = proof
triangle(A,B,C)
k = circumcircle(A,B,C)
D = antipode(k,A)
prove perpendicular(A,B,B,D)
prove perpendicular(A,C,C,D)
```

### Independent points and symmetry

Write `A = point()` for a free point and `E = point(k)` for a point on a line or circle. Each call introduces a new independent parameter, even on a curve used earlier. Give each parameter its own name. Start with at least two free points, or use a shorthand such as `triangle(A,B,C)` and add more points anywhere after their parents. The line is infinite. The prover knows incidence and receives no sampled ratios.

If a numerical construction degenerates, the engine tries up to 16 sets of five samples, redrawing the starting points and rebuilding their dependents. Retries are reproducible for a fixed seed and do not count as extra trials. Website error lines count from the first line in the configuration box, including comments and blank lines.

For example, E moves on AC and F follows on AB so that HE is perpendicular to HF.

```text
symmetry = (B,C),(E,F)
points = 50

triangle(A,B,C)
H = orthocenter(A,B,C)
E = point(line(A,C))
F = intersect(line(A,B), perpendicular_line(H,line(H,E)))
```

Use the website's symmetry menu or run `./geo-writer --symmetries < problem.geo` to discover possible swaps. Each output line lists pairs in order. For example, `B,C,E,F` means two simultaneous swaps. You may also use the parenthesized notation above. In the diagram, drag a green point on its line or circle. Dragging a parent moves the curve and carries the point along with it.

Each disjoint pair must include at least one independent point. Its partner may be free, constrained, or a named constructed point. Unpaired independent points stay fixed. The engine computes the images of deterministic objects. For example, it discovers the swap of a triangle vertex with its orthocenter. A proposed symmetry must preserve all incidence constraints and return every exchanged variable to its starting value after two applications. These are numerical checks on five samples. Branch-sensitive constructions may behave differently after a drag or at another seed.

Discovery tries pairings with fewer constructed partners first. It skips automatic search above nine independent points and reports truncation after 50,000 search nodes or 256 results. Manual swaps in the file or the **Custom** menu bypass the search limits and still undergo validation. With symmetry enabled, both partners use the shallower sampling depth. A private partner blocks random sampling of the whole pair until independently rediscovered. Cleanup preserves the independent parameters. It can shorten a line or circumcircle definition using earlier points.

## Tangency

```text
points = 0
show_easy = true
triangle(A,B,C)
l = line(B,C)
w = incircle(A,B,C)
v = circle(A,B)
u = diameter(A,B)
prove tangent_line(l,w)
prove tangent_circle(v,u)
```

Use generation mode to discover contacts or add `mode = proof` at the top to check the two typed goals. The constructor `tangent(w,P)` still produces a line. The tags `[internally tangent]`, `[externally tangent]` and `[variable contact]` describe the sampled drawings. A proof of `tangent_circle` establishes tangency alone. The contact type can change when points move. The browser links results with a common tangent and can mark the contact while dragging. The marker is computed for the drawing and adds no premise to the proof.

Mixed search includes pairs of scene curves, lines through pairs of points against scene circles, triples of points against scene curves, and fully implicit pairs at known contact points. It also samples up to 64 extra circumcircles per trial. Each sampled circle is tested against point-pair lines and other circumcircles, so mixed search can find some contacts even when neither curve nor the contact point is named. Sampling uses a copy of the trial’s random state and leaves point generation unchanged. Set `mixed_circles = 0` to turn off this extra search or increase the limit to improve coverage. The browser saves the same setting under **Coincidences to detect**.

Deep search considers all implicit targets without sampling. Deep search has no separate point limit. It processes implicit targets in batches to bound memory use, but running time grows rapidly with the number of points. Try one trial first and use Cancel in the browser to stop a long search. Search uses the same validity limits as explicit construction. Singular and poorly conditioned diagrams can cause misses. Five numerical checks provide evidence only.

The prover accepts a known tangent or a defining side of an incircle. It also recognizes Feuerbach tangency between a triangle’s nine-point circle and its incircle or an identified excircle, even without a marked contact. It can use the symmedian lemma when two tangents meet and the corresponding median is available, or when both midpoints of antiparallel segments are marked.

Other circle tangencies need a proved common point. The prover tries known tangent lines, radii, diameters and alternate segments from every pair of other proved circle members. Proved contacts can then establish other conclusions, including collinearity of two centers with the contact point. A sampled contact alone supplies no proof.

For instance, the following proof uses the parallel chords AC and BD. Conversely, tangency at P implies that AC and BD are parallel when P, A, B and P, C, D form two secants.

```text
mode = proof
triangle(A,B,C)
D = point(parallel_line(B,line(A,C)))
P = intersect(line(A,B),line(C,D))
prove tangent_circle(circumcircle(P,A,C),circumcircle(P,B,D))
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
| `depth_penalty = 3` | Relative weight of a depth-d operand is $c^{-d}$ for positive finite $c$. Use 1 for uniform draws. |
| `points = 50` | Additional points per trial. Use 0 to inspect the input alone. A trial stops early after 500 consecutive attempts without a new point |
| `only = line, midpoint, intersect` | Restrict random generation to the listed tools |
| `disable_coincidences = equal, angle` | Disable selected coincidence types in generation. Accepted names are `collinear`, `cyclic`, `parallel`, `perpendicular`, `equal`, `angle`, `tangent_line` and `tangent_circle` |
| `tangencies = mixed` | `explicit` uses only scene objects, `mixed` adds implicit objects and sampled targets, `deep` searches all implicit targets |
| `mixed_circles = 64` | Extra circumcircle targets per mixed trial. Zero disables sampling. Explicit and deep searches ignore this setting |
| `disable = incircle, excenter` | Exclude tools from random generation |
| `symmetry = B, C` | Complete the construction under this exchange. Select any valid involution, including exchanges within the collinear triple of a side configuration. For either quadrilateral use two simultaneous swaps, e.g. `symmetry = (A,B),(C,D)`, `(A,C),(B,D)` or `(A,D),(B,C)`. Four comma-separated names also work, paired in order. |
| `symmetric_only = true` | Require symmetric groups. Defaults to false. If enabled without a pair, assumes B and C |
| `filter_generalizations_a = false` | Set to true to exclude claims that still hold when an initial point moves more freely |
| `filter_generalizations_b = false` | Set to true to exclude claims that still hold when an added point, line or circle can move more freely |
| `show_equivalents = true` | List alternative statements beneath each representative. Defaults to false |
| `show_bash_score = true` | Display the structural coordinate resistance score. Hiding it leaves filtering and sorting active |
| `minimum_bash_score = 0` | Keep groups scoring at least this nonnegative integer |
| `sort_by_bash_score = true` | When enabled, rank higher scores first after symmetry, unused count and special markers |
| `show_easy = true` | Include fully proved groups. Defaults to false |
| `scope = all` or `scope = used` | Use the full trial by default. The second option reruns the prover on the ancestors of each group or goal and can be considerably slower |
| `bound = 10000` | Maximum absolute coefficient in an angle certificate (1 to 500000002) |
| `simplifications = simplifications` | Directory of [definition rewrite rules](DEVELOPING.md#writing-simplification-rules), separate from proof rules |
| `rules = rules` | Directory of `.rules` files, relative to the working directory or absolute |

You may repeat `only`, `disable` and `disable_coincidences`. The first `only` starts a fresh selection. Subsequent lists add or remove tools in file order. Files beginning directly with a construction still work.

The sampler chooses an enabled tool and draws its operands by construction depth. Base points have depth zero. Each point construction adds one to the greatest depth of its inputs (lines and circles add no depth). At the default setting, an individual depth-2 object has one ninth the weight of a base vertex. Values below 1 favor deeper objects. It retries invalid constructions. A mirrored pair can overshoot the requested count by one. A warning indicates that the enabled tools exhausted the retry or object budget. Reuse the same build, seed, input and settings for reproducibility. Changing the penalty changes which constructions a seed produces. A stronger penalty can create denser configurations and slower proof searches.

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

### Equivalent tangencies

Suppose circles k and d are known to touch at I. For another circle w known to pass through I, proving that w touches k is equivalent to proving that it touches d. If a line l is a known tangent there, the statement that l touches w belongs to that same group. The program uses proved contacts from all trials, even when you hide proved results. Two contacts on the same line at different points stay separate.

Use **Equivalent statements** to switch between formulations. The diagram, construction, problem text, contact type, scores and curve annotations follow your selection. A group matches the filters if one formulation meets all of them. In the CLI, set `show_equivalents = true` to list the alternatives. Use `show_easy = true` as well to see groups that the prover has solved.

### Reading curve annotations

Open **Points on these curves** to see incidences beyond those in a curve’s definition. A circumcircle with just its three defining points is omitted. The section is hidden when no curve has extra points. For example, a report may include

```text
tangent_circle(k, l) [internally tangent] [symmetric]  |  num_points(7) [proved]  bash(22)
  curve: circle #1 k known(B, C, I)
  curve: circle #3 l known(I, T, M) sampled(N)
```

Here the prover established tangency and the listed `known` memberships. It did not establish that N lies on l in this description. The construction and point count still refer to the compact claim. The browser lists any extra definitions separately and links other visible tangencies involving the same circle.

Curve numbers are local to one report. They group matching lines and circles across trials using five common drawings. A match is numerical evidence. The prover never uses the number as a reason to infer an incidence. Proved and unresolved claims stay separate. Distinct circles sharing a tangent keep distinct numbers.

### Generalizations

Open **Advanced settings** to exclude either type of generalization independently. With both boxes clear, the report shows the successful replacements for the primary statement. **Type A** means a point from the input diagram, including nested constructions. **Type B** means an auxiliary point, line or circle added during the search. In the browser, **Generalizations** lists suggestions for the primary statement. The results filter can show only groups with or without suggestions. A group with both types is excluded by either filter.

For example, if `P = intersect(a,b)`, a claim might need only `[generalization A: P = point(a)]`. Another claim could require only `P = point(b)`. The search also considers implicit curves. A reflection of A about the circumcenter of ABC can sometimes be replaced by `P = point(circumcircle(A, B, C))`. The notation `P = point()` means the claim survived even with P free in the plane.

Line and circle suggestions are report notation. For example, a perpendicular bisector can retain its midpoint or its direction independently.

| Suggestion | What remains fixed |
| --- | --- |
| `line_through(A)` | The line passes through A. Its direction can change. |
| `line_through(midpoint(P, Q))` | The line passes through the midpoint of PQ. |
| `line_perpendicular(line(P, Q))` | The line remains perpendicular to PQ but can slide. |
| `line_parallel(l)` or `line_perpendicular(l)` | Only the indicated direction is required. |
| `circle_through(A)` or `circle_through(A, B)` | The circle retains the indicated point or chord. |
| `circle_centered(O)` | The center stays at O and the radius can change. |

Try each replacement separately. The search rebuilds dependent constructions and checks the full displayed claim on five sampled diagrams. A suggestion is numerical evidence. The search can miss other generalizations, especially when a diagram becomes degenerate or a construction changes branches.

### Selection and ordering

Generation tries [simpler definitions](DEVELOPING.md#writing-simplification-rules) before assessing theorems, including improvements at equal depth. For example, the perpendiculars to AB at B and AC at C meet at `antipode(circumcircle(A,B,C),A)`. A line with several known points can use a simpler pair. A circumcircle can similarly use a simpler triple. The program prefers lower depth and fewer dependencies. It checks substitutions on five samples. The cleanup is heuristic and can use constructions excluded from random sampling. Proof mode preserves the supplied definitions.

Symmetric groups appear first. Within each symmetry class, the report sorts by increasing number of points in `unused(...)`. At the same count, unmarked groups precede parallelograms, isosceles trapezoids and right-angle groups. Higher bash scores then come first, with discovery order breaking remaining ties. Set `sort_by_bash_score = false` to omit the score from sorting.

All trials contribute to one report. Each generated name has one definition throughout the report. Repeated groups appear once, even when construction order, interchangeable arguments or the orientation of all the angles changes. The first displayed occurrence supplies the statement and metrics. Curve annotations can include later trials. Different constructions that happen to define the same point in separate trials may still produce separate groups.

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

The score uses the easiest formulation found, including hidden equivalents, and accounts for extra independent parameters. See the [scoring formula](DEVELOPING.md#bash-resistance) for details. For a fully proved group shown with `show_easy`, the score describes the full group. Proof mode is unchanged.

### Choosing a statement

The report keeps one term from each class already proved equal or parallel up to a right angle. For collinear and cyclic groups, it can drop a point when a proved subline or subcircle retains enough anchors to recover it. Fully proved groups are visible in their original form only with `show_easy = true`.

Equivalent claims within one trial and proof scope share a representative. Among eligible statements the order is collinearity, concyclicity, parallel or perpendicular lines, equal lengths, then equal angles. Four-point angle groups get a parallelogram or isosceles trapezoid marker when the shape is detected in all five samples. These markers describe the configuration and do not certify logical equivalence. The remaining preferences are symmetry, fewer required initial points, fewer distinct construction steps and lower maximum depth. It counts shared dependencies once. A symmetric statement may need a pair of terms exchanged by the swap. The search may miss alternatives in large groups.

For example, if the prover already knows that EF is perpendicular to AM, the same new claim can appear as XY parallel to EF or XY perpendicular to AM. When AM needs fewer inputs, the second formulation can mark E and F unused. Set `show_equivalents = true` to also see the other formulations and their definitions. A tagged tangency alternative has its own unused list. Other alternatives share the primary annotations. Alternatives may be asymmetric even for a symmetric primary.

The symmetry label compares the selected statement under the chosen swap, or the second and third base points for legacy configurations without a forced swap. With explicit point declarations, select a symmetry to get symmetry labels. The unused list includes input points outside the dependency graph. It also uses a heuristic for a free vertex appearing only through a point that can replace it, such as A in a construction using only I, B, C with I the incenter of ABC. Cyclic fours receive special labels for isosceles trapezoids and pairs of right angles.


## AI Statement
This program is vibe-coded by ChatGPT 6.3 Astra. The owner of the repository designed the algorithm (especially for the prover) that ChatGPT implemented. The owner then fine-tuned some details afterward. The bash-resistance score was entirely developed by ChatGPT with no human input.
