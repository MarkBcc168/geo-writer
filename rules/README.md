# Writing inference rules

The program reads every `.rules` file in this directory in filename order at startup. Save a change and rerun the executable. Each nonempty line gives a name, one or more premise pairs, an arrow, and one conclusion. Text after `#` is ignored.

```text
midpoint.midline mid MAB mid NAC -> parallel MNBC
isosceles.base iso XAB -> ang XA XB -AB -AB
parallelogram.sides parallel ABCD parallel ADBC -> vec A C -B -D
trapezoid.projection cyclic ABCD parallel ABCD -> proj AB A B -C -D
```

Use one uppercase letter per object. Letters are local to a rule. Repeated letters match the same object, different letters match distinct objects, and all conclusion variables must appear in the premises. To emit several conclusions, write several lines. Put premises sharing variables next to each other to reduce the number of joins.

## Facts

| Predicate and argument order | Meaning |
| --- | --- |
| `mid MAB`, `col ABC`, `iso XAB` | M is the midpoint of AB, A B C collinear, XA = XB |
| `right ABC`, `bisect ABCD` | ABC is right, or BD bisects ABC internally or externally |
| `parallel ABCD`, `perp ABCD`, `eq ABCD` | AB and CD are distinct parallel lines, perpendicular lines, or equal segments |
| `cyclic ABCD` | A B C D on one circle |
| `on AL`, `member AJ`, `center OJ` | A on line L, A on circle J, O the center of J |
| `mirror XYL` | X and Y exchanged by reflection in L |
| `diameter JAB`, `contact LJ`, `tangent LJA` | AB a diameter of J, L tangent to J, L tangent to J at A |
| `incenter IABC`, `orth HABC` | I an incenter or excenter of ABC, H the orthocenter |
| `bisector LABC`, `foot FAL` | L is an internal or external bisector at B of ABC, F the projection of A onto L |
| `indirect XABCD` | Triangles XAB and XCD are similar with opposite orientations |
| `turn XABCD` | Directed angle XAB equals XCD |

Both `k = diameter(A,D)` and `D = antipode(k,A)` supply the fact `diameter kAD` and membership of both endpoints. The rule `circle.diameter` gives `right AXD` for every other known member X. When the center O is available, `circle.diameter_center` also gives `mid OAD`.

The matcher registers equivalent orders for undirected pairs, collinear and cyclic sets, triangle vertices of centers, base endpoints, and right-angle endpoints. A direction shared by coincident lines is handled by the angle system. The `parallel` predicate excludes coincident lines to keep the parallelogram converse valid.

Some facts are exposed selectively to limit work. For example, the angle scan looks for shared-endpoint turns that can participate in spiral similarity and bisectors relevant to isosceles triangles. A predicate may be mathematically true without ever being materialized for a join.

## Linear conclusions

All terms are added and the sum is set to zero. A leading minus subtracts a term. Repeat a term for an integer multiple.

- `ang XA XB -AB -AB` means the sum of the two line directions equals twice the direction of AB modulo 180 degrees. One letter denotes a line object, two letters denote the line through two points. The constant `90` denotes a right angle.
- `vec A C -B -D` gives the vector relation A + C = B + D.
- `proj AB A B -C -D` projects A + B − C − D along the direction AB. The first argument can also be a line object.

## Alternative outcomes and validation

When geometry gives a finite set of outcomes, prefix a conclusion with `?` to select the branch numerically over all five samples. Supported predicates are `?col`, `?cyclic`, `?eq`, `?parallel` and `?perp`. For example, a common pair of angle bisectors may be coincident or perpendicular.

```text
bisectors.same bisect BACI bisect BACJ -> ?col AIJ
bisectors.opposite bisect BACI bisect BACJ -> ?perp AIAJ
```

Treat rules as trusted mathematical input. The parser checks syntax and bindings, but cannot establish logical validity. Check object types, nondegeneracy and converse hypotheses yourself. A numerical guard alone is insufficient justification for a new inference. Use `make clean && make CPPFLAGS=-DGEO_CHECK` and a small proof input to check new rules. Rule names appear in proof traces.
