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
lightweight, and efficient. A typical usage would generate on the order of 50-100 points per round. Separate the code into multiple files to keep it organized for future development.

# Input
An input consists of initial geometric configuration. A configuration should start with one of the following.
- A triangle.
- A triangle with a point on one of the sides.
- A cyclic quadrilateral.
- A quadrilateral.
Then it constructs additional points. A sample input looks like
```
triangle(A, B, C)
M = midpoint(B,C)
p = perp_bisector(A,M)
E = intersect(p, line(A,C))
F = intersect(p, line(A,B))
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
- the fourth vertex of a parallelogram
- the fourth vertex of an isosceles trapezoid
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

Keep an option to support additional constructions.

# Options
The program should support the following options (but not limited to those).
- set mode to generate / proof (default: generate)
  - mode generate runs as describe above (generate theorems)
  - mode proof asks to prove a certain list of theorems. It should output a human-readable proofs. The output should be enough so that human can trace the steps, but it need not be in natural language.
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
- Do not generate alias of the same point (e.g., perpendicular_line(C, perpendicular_line(B, line(B,C))) should be the same as line(B,C)). It is acceptable to check those numerically.

# Coincidence Detection
The program should detect the following coincidences.
- Collinear points
- Concyclic points
- Line WX is parallel to YZ.
- Line WX is perpendicular to YZ.
- Equal line segments.
- Equal angles (only angles of the form angle(XYZ)).
All of these should be detectable by O(n^3) algorithm. Make sure to run fast algorithm. To test a coincidence, testing numerically using 5 samples suffices. (In fact, 1 sample should rule out most cases.)

# Prover
Unlike a typical automated prover, whose goal is to prove a single difficult theorem, our goal is to instead systematically filter theorems that would be considered routine for experience Olympiad solvers. Thus, we opt to use systematic method instead of a machine-learning based system capable of introducing clever auxilary points.

The prover prove theorems by facing back-and-forth between the following four systems until no more theorems can be obtained.
- **Angle chasing**. This system should track linear relation between angles of line joining every pair of points. (For example, if ABCD is cyclic, then we have an angle relation of angle(AB) + angle(CD) = angle(AD) + angle(BC).) For speed, **all operations will be done in a prime field.** To avoid halving angles, we make sure that the linear combinations used to deduce a theorem is no larger than some limit (e.g., 10^4).
- **Affine prover**. This system tracks linear relations between vectors, e.g., ABCD is parallelogram implies A+C=B+D. 
  Again, all operations should be in prime field, but there is no coefficient limit here.
- **Orthogonal projection prover**. For each relevant direction class, it decomposes point coordinates into components parallel and perpendicular to a chosen direction. Then this system registers linear relations on these x- and y-components. For example, if ABCD is an isosceles trapezoid (with AB||CD), then the projection length of AD and BC onto line CD are equal. Work with linear relations only, and working in prime field is acceptable.
- **Inference rules**. There is a corpus of inference rules that relates geometric coincidences with angles / affine relations. An inference rule should be coded in **an external file** (a file should contain a collection of related inference rules), in a human-readable and human-editable syntax. Provide a documentation for the syntax.

For now, we do not introduce any auxiliary points. Other proof methods (e.g., full polynomial length bashing, trigonometry, projective geometry, inversion) are out of scope.

Some inference rules are provided below. This list is **not exhaustive** and probably contain extraneous rules that can be deduce from others, so please test carefully. The goal is that prover should be able to solve any problem that a human solver can without constructing additional points.
- **Consider all possible converses** and variations of all these rules.
- Several rules that follows directly from definitions are not listed.
- Whenever there are more than one possible outcomes, it is acceptable to use numerical check to determine which is which.
If there are more advanced theorem worth implementing, then consider it. However, I believe that several theorems (e.g., Pascal, Pappus) takes a large complexity to detect. Newton-Gauss line and Brokard's theorem might be worth implementing.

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

## Equal length and isosceles triangle
| Rule | Hypothesis | Conclusion |
|---|---|---|
|Transitivity of equal lengths| AB=CD and CD=EF | AB=EF |
|Isosceles triangle| XA=XB | angle(XA) + angle(XB) = 2 angle(AB) |
|Angle bisector of isosceles triangle|XA=XB and XY bisects AXB| XY is perp or parallel to AB|

## Quadrilaterals
If AB=AD and CB=CD, then AC perp BD. 

If angle(AB) + angle(CD) = angle(AC) + angle(BD), then ABCD is cyclic, getting that this angle is also equal to angle(AD)+angle(BC).

If ABCD is cyclic and AB=CD, then ABCD is an isosceles trapezoid.

If AB is parallel to CD and AD=BC, then ABCD is either a parallelogram or an isosceles trapezoid.

## Circle Theorems
| Rule | Hypothesis | Conclusion |
|---|---|---|
| Radius Perpendicular to Tangent | AB is tangent to circle centered at O through A | angle(OAB) = 90|
| Alternate Segment Theorem | AD is tangent to circumcircle of ABC | angle(DAB) = angle(ACB) |
| Equal radii | A,B lie on a circle with center O | OA=OB |
| Equal-radius circle | OA=OB=OC=OD | A,B,C,D cyclic |
| Radius completion | A,B,C,D cyclic and OA=OB=OC | OD=OA |
| Circle membership | Four points are constructed on the same circle | They are cyclic |
| Common chord | Two circles with known centers O_1,O_2 intersect at A,B | O_1O_2 perp AB |
| Chord reflection | A line through the circle center is perpendicular to chord AB | Reflection in that line exchanges A,B |
| Circumcenter angles | OA=OB=OC | angle(ACB) + angle(OAB) = 90 |

## Reflections
Suppose X' is the reflection of X across  l. 
- XX'  perp l
- PX = PX' for every known P in l
- angle(PX) + angle(PX') = 2 angle l)

If l is the perpendicular bisector of AB, then
- XA=X'B and XB=X'A,
- angle(XA) + angle(X'B) = 2 angle(l)
- angle(XB) + angle(X'A) = 2 angle(l).

If X' is the reflection of X in  l, and X'' is the reflection of X about a point M\in l, then X'X''  || l.

## Orthocenter theorems
- If AH perp BC and BH perp AC, then CH perp AB.
- The reflection of orthocenter H across BC lies on the cirumcircle of ABC. (Should be directly provable through angle chasing though.)

## Incenter theorems
- If I is an incenter or one of the three excenters, then
  - 2 angle(AI) = angle(AB) + angle(AC)
  - angle(BI) + angle(CI) - angle(AI) = angle(BC) + 90. (equivalently, circumcenter of BIC lies on AI)
- If AM bisects BAC and MB=MC, then either AB=AC or ABCM is cyclic.

## Similarities
Spiral similarity: if angle(XAB) = angle(XCD) and angle(XBA) = angle(XDC), then angle(XAC) = angle(XBD) and angle(XCA) = angle(XDB).

Might consider implement congruent triangles detection, although this do not show up that often. Full similarities detection will be less useful because we do not allow full ratio chasing.

# Output
The output (in generate mode) should contain the following.
- The list of relevant point definitions. Exclude one that ended up not appearing in a theorem.
- The list of all nontrivial theorems.
- Group theorems by transitivity. In particular, if UVWXYZ is cyclic, do not output all (6 choose 4) = 15 cyclic quadrilaterals. Instead, output a single six-point circle.
  - For parallel and perpendicular lines, group results as (line_1 || line_2) perp (line_3 || line_4).
- Include the following information so that users can make more informed judgements.
  - A list of all unused *initial* points. Perform semantic rephrasing. For example, if the theorem says ABC is a triangle with an incenter I, but all other points depend only on I, B, and C, then point A is considered unused.
  - Whether the theorem is symmetric or not.
  - For a cyclic quadrilateral, indicate whether it is an isosceles trapezoid or it has two right-angles or not.
  - For grouped theorems (e.g., 4 collinear points, 5 concyclic points), indicate which one is proved by the prover. For example, if TWXYZ are collinear and collinearity of {T,W,X} and {T,Y,Z} are known to the prover, indicate as such (so that the user knows which one is nontrivial).
  - For equal angles, indicate if an angle is 90 degrees.

Keep the code organized so that more appeal-markers could be added. I may have a plan to add more.


