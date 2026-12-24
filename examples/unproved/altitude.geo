mode = proof
triangle(A,B,C)
I = incenter(A,B,C)
F = foot(B,line(A,C))
H = orthocenter(I,C,A)
T = trapezoid(A,C,H)
prove collinear(I,F,T)
