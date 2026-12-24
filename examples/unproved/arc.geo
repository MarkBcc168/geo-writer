mode=proof
triangle(A,B,C)
I=incenter(A,B,C)
D=intersect(external_bisector(A,B,C),circumcircle(A,B,C),B)
X=reflect_point(A,I)
prove angle(B,C,X,I,D,A)
prove angle(I,C,X,D,I,A)
prove angle(A,C,X,I,D,B)
prove angle(C,I,D,C,X,A)
