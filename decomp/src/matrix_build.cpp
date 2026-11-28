// The matrix builders of the engine math library (APP.dll 0x101ae770 and 0x101b0670-0x101b1fxx: the Matrix4 constructor and
// product, RotationMatrix, IdentityMatrix, InverseMatrix, LookAt, MatrixBlend, ...) now live at the end of vec4.cpp. The
// original compiled the whole math library as one translation unit, and cl only gives these functions their code
// (a value kept in edx across a call, separate stack slots for call-result temporaries) when it has seen the bodies of
// the Vec4 and Matrix4 functions they call earlier in the same unit. A separate file cannot see them.
