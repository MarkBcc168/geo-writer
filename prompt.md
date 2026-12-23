The following document contains a detailed specification of the program for an initial AI prompt.

# Overview
In a run, the program will do the following.
- Receive an input, which describes an initial geometric configuration.
- On this configuration, randomly construct several additional points using constructions common in Olympiad geometry.
- Among those additional points, detect "theorems" (e.g., collinear points, cyclic quadrilaterals).
- Filter out easy theorems by finding a proof.
- Report the remaining theorems.
Unlike Patrik Bak's geogen (https://github.com/PatrikBak/GeoGen) that aims to enumerate all possible configurations,
we spawn configurations randomly and attempts to generate a lot of points. The program should be designed to be fast,
lightweight, and efficient.
# Input
An input consists of initial geometric configuration. A configuration should start with one of the following.
- A triangle.
- A triangle with a point on one of the sides.
- A cyclic quadrilateral.
- A quadrilateral.
Then it constructs additional points. A sample input looks like
```
triangle(A, B, C)
M = midpoint(B, C)
N = midpoint(A, M)
P = intersect(line(B,N), line(A,C))
```
The construction should support the following:
- line joining two points
- midpoint
- perpendicular bisector
- perpendicular line
- parallel line
- internal angle bisector
- external angle bisector
- reflection across line
- reflection across point
- foot of altitude
- circumcenter
- orthocenter
- incenter
- excenter (excenter(A,B,C) returns the one opposite to A)
- circumcircle
- incircle
- circle with diameter
- circle with center through point
- tangent to a circle (at a point on a circle only)
- intersect two lines
- intersect a line with a circle (\*)
- intersect two circles (\*)
  
(\*) These two tools should only be restricted to when one of the intersections is known.

# Options
The program should support the following options (but not limited to those).
- set mode to generate / proof (default: generate)
  - mode generate runs as describe above (generate theorems)
  - mode proof asks to prove certain theorems. It should output a human-readable proofs. The output should be enough so that human can trace the steps, but it need not be in natural language.
- allow turning on/off each of the tools listed above
- set (reproducible) seeds
- the number of trials (that the program runs)
- the number of points it generate per trials
- proof scope: whether to prove the theorem out of all generated points or only out of points used to define the theorems. (default: out of all points)
- symmetry: make sure that the construction is symmetric with respect to swapping two points (typically B and C)
- whether to generate only symmetric theorems or not 
- whether to show "easy" theorems or not. (default: no)

# Generation
- The program should then randomly generate points / lines / circles through the method above. The method is up to the AI, but it should aim to get a diverse collection of points / lines / circles, using all enabled construction tools.
- Prioritize construction that has low depth. In particular, weight each point by probability 2^(-depth).
- Do not generate alias of the same name (e.g., perpendicular_line(C, perpendicular_line(B, line(B,C))) should be the same as line(B,C)).

# Coincidence Detection
The program should detect the following coincidences.
- Collinear points
- Concyclic points
- Line WX is parallel to YZ.
- Line WX is perpendicular to YZ.
- Equal line segments.
All of these should be detectable by O(n^3) algorithm. Make sure to run fast algorithm. To test a coincidence, testing numerically using 5 samples suffices.

# Prover
Unlike a typical automated prover, whose goal is to prove a single difficult theorem, our goal is to instead systematically filter
theorems that would be considered routine for experience Olympiad solvers. 
Thus, we opt to use systematic method instead of a machine-learning based system capable of introducing clever auxilary points.

The prover prove theorems by facing back-and-forth between the following four systems until no more theorems can be obtained.
- **Angle chasing**. This system should track linear relation between angles of line joining every pair of points. (For example, if ABCD is cyclic, then we have an angle relation of angle(AB) + angle(CD) = angle(AD) + angle(BC).) For speed, **all operations will be done in a prime field.** To avoid halving angles, we make sure that the linear combinations used to deduce a theorem is no larger than some limit (e.g., 10^4).
- **Affine prover**. This system tracks linear relations between vectors, e.g., ABCD is parallelogram implies A+C=B+D. 
  Again, all operations should be in prime field, but there is no coefficient limit here.
- **Orthogonal projection prover**. For each relevant direction class, it decomposes point coordinates into components parallel and perpendicular to a chosen direction. Then this system registers linear relations on these x- and y-components. For example, if ABCD is an isosceles trapezoid (with AB||CD), then the projection length of AD and BC onto line CD are equal.
- **Inference rules**. There is a corpus of inference rules that relates geometric coincidences with angles / affine relations. An inference rule should be coded in file (a file should contain a collection of related inference rules), in a human-readable and human-editable syntax.

Some inference rules are provided below. This list is **not exhaustive**, so please stress-test with a corpus of geometry problems so that it can solve any geometry problems that a human can solve without constructing additional points. In particular, **consider all possible converses** of all these rules. Also, several rules that follows directly from definitions are not listed.

## Midpoint rules
| Rule | Hypothesis | Conclusion |
|---|---|---|
| Midpoint definition | M = midpoint(A,B) | A,M,B collinear; AM=MB |
| Point reflection | C is the reflection of A about B | B = midpoint(A,C) |
| Triangle midline | M=midpoint(A,B), N=midpoint(A,C) | MN parallel BC |
| Parallelogram | M=midpoint(A,B)=midpoint(C,D) | AC parallel BD, AD parallel BC |
| Hypotenuse midpoint | angle ABC=90, M=midpoint(A,C) | MA=MB=MC |
| Perpendicular-bisector intersection | M in AB and MA=MB | M= midpoint(A,B) |
| Isosceles triangle projection | XA=XB and M is the projection of X onto AB | M= midpoint(A,B) |
| Projection of midpoint | M=midpoint(A,B), with projections A',M',B' onto one line | M'= midpoint(A',B') |

## Equal length rule
| Rule | Hypothesis | Conclusion |
|---|---|---|
|Transitivity of equal lengths| AB=CD and CD=EF | AB=EF |
|Isosceles triangle| XA=XB | angle(XA) + angle(XB) = 2 angle(AB) |


## Orthocenter theorems
- If AH perp BC and BH perp AC, then CH perp AB.
- The reflection of orthocenter H across BC lies on the cirumcircle of ABC.

## Incenter theorems
- 

# Output
The output should contain the following.
- The list of relevant point definitions. Exclude one that ended up not appearing in a theorem.
- The list of all theorems.
- Include the following appeal-hint markers.
  - A list of all unused initial points. Perform semantic rephrasing. For example, if the theorem says ABC is a triangle with an incenter I, but all other points depend only on I, B, and C, then point A is considered unused.
  - Whether the theorem is symmetric or not.
  - For a cyclic quadrilateral, indicate whether it is an isosceles trapezoid or it has two right-angles or not.

Future plan (not relevant to the first version yet): implement a scoring system based on how a theorem is approachable with coordinate-bashing (cartesian, complex, and barycentric).


