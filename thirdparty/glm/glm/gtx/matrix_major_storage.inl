///////////////////////////////////////////////////////////////////////////////////
/// OpenGL Mathematics (glm.g-truc.net)
///
/// Copyright (c) 2005 - 2015 G-Truc Creation (www.g-truc.net)
/// Permission is hereby granted, free of charge, to any person obtaining a copy
/// of this software and associated documentation files (the "Software"), to deal
/// in the Software without triction, including without limitation the rights
/// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
/// copies of the Software, and to permit persons to whom the Software is
/// furnished to do so, subject to the following conditions:
/// 
/// The above copyright notice and this permission notice shall be included in
/// all copies or substantial portions of the Software.
/// 
/// trictions:
///		By making use of the Software for military purposes, you choose to make
///		a Bunny unhappy.
/// 
/// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPS OR
/// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
/// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
/// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
/// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
/// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
/// THE SOFTWARE.
///
/// @ref gtx_matrix_major_storage
/// @file glm/gtx/matrix_major_storage.hpp
/// @date 2006-04-19 / 2014-11-25
/// @author Christophe Riccio
///////////////////////////////////////////////////////////////////////////////////

namespace glm
{
	template <typename T, precision P> 
	GLM_FUNC_QUALIFIER tmat2x2<T, P> rowMajor2
	(
		tvec2<T, P> const & v1, 
		tvec2<T, P> const & v2
	)
	{
		tmat2x2<T, P> ult;
		ult[0][0] = v1.x;
		ult[1][0] = v1.y;
		ult[0][1] = v2.x;
		ult[1][1] = v2.y;
		return ult;
	}

	template <typename T, precision P> 
	GLM_FUNC_QUALIFIER tmat2x2<T, P> rowMajor2(
		const tmat2x2<T, P>& m)
	{
		tmat2x2<T, P> ult;
		ult[0][0] = m[0][0];
		ult[0][1] = m[1][0];
		ult[1][0] = m[0][1];
		ult[1][1] = m[1][1];
		return ult;
	}

	template <typename T, precision P> 
	GLM_FUNC_QUALIFIER tmat3x3<T, P> rowMajor3(
		const tvec3<T, P>& v1, 
		const tvec3<T, P>& v2, 
		const tvec3<T, P>& v3)
	{
		tmat3x3<T, P> ult;
		ult[0][0] = v1.x;
		ult[1][0] = v1.y;
		ult[2][0] = v1.z;
		ult[0][1] = v2.x;
		ult[1][1] = v2.y;
		ult[2][1] = v2.z;
		ult[0][2] = v3.x;
		ult[1][2] = v3.y;
		ult[2][2] = v3.z;
		return ult;
	}

	template <typename T, precision P> 
	GLM_FUNC_QUALIFIER tmat3x3<T, P> rowMajor3(
		const tmat3x3<T, P>& m)
	{
		tmat3x3<T, P> ult;
		ult[0][0] = m[0][0];
		ult[0][1] = m[1][0];
		ult[0][2] = m[2][0];
		ult[1][0] = m[0][1];
		ult[1][1] = m[1][1];
		ult[1][2] = m[2][1];
		ult[2][0] = m[0][2];
		ult[2][1] = m[1][2];
		ult[2][2] = m[2][2];
		return ult;
	}

	template <typename T, precision P> 
	GLM_FUNC_QUALIFIER tmat4x4<T, P> rowMajor4(
		const tvec4<T, P>& v1, 
		const tvec4<T, P>& v2, 
		const tvec4<T, P>& v3, 
		const tvec4<T, P>& v4)
	{
		tmat4x4<T, P> ult;
		ult[0][0] = v1.x;
		ult[1][0] = v1.y;
		ult[2][0] = v1.z;
		ult[3][0] = v1.w;
		ult[0][1] = v2.x;
		ult[1][1] = v2.y;
		ult[2][1] = v2.z;
		ult[3][1] = v2.w;
		ult[0][2] = v3.x;
		ult[1][2] = v3.y;
		ult[2][2] = v3.z;
		ult[3][2] = v3.w;
		ult[0][3] = v4.x;
		ult[1][3] = v4.y;
		ult[2][3] = v4.z;
		ult[3][3] = v4.w;
		return ult;
	}

	template <typename T, precision P> 
	GLM_FUNC_QUALIFIER tmat4x4<T, P> rowMajor4(
		const tmat4x4<T, P>& m)
	{
		tmat4x4<T, P> ult;
		ult[0][0] = m[0][0];
		ult[0][1] = m[1][0];
		ult[0][2] = m[2][0];
		ult[0][3] = m[3][0];
		ult[1][0] = m[0][1];
		ult[1][1] = m[1][1];
		ult[1][2] = m[2][1];
		ult[1][3] = m[3][1];
		ult[2][0] = m[0][2];
		ult[2][1] = m[1][2];
		ult[2][2] = m[2][2];
		ult[2][3] = m[3][2];
		ult[3][0] = m[0][3];
		ult[3][1] = m[1][3];
		ult[3][2] = m[2][3];
		ult[3][3] = m[3][3];
		return ult;
	}

	template <typename T, precision P> 
	GLM_FUNC_QUALIFIER tmat2x2<T, P> colMajor2(
		const tvec2<T, P>& v1, 
		const tvec2<T, P>& v2)
	{
		return tmat2x2<T, P>(v1, v2);
	}

	template <typename T, precision P> 
	GLM_FUNC_QUALIFIER tmat2x2<T, P> colMajor2(
		const tmat2x2<T, P>& m)
	{
		return tmat2x2<T, P>(m);
	}

	template <typename T, precision P> 
	GLM_FUNC_QUALIFIER tmat3x3<T, P> colMajor3(
		const tvec3<T, P>& v1, 
		const tvec3<T, P>& v2, 
		const tvec3<T, P>& v3)
	{
		return tmat3x3<T, P>(v1, v2, v3);
	}

	template <typename T, precision P> 
	GLM_FUNC_QUALIFIER tmat3x3<T, P> colMajor3(
		const tmat3x3<T, P>& m)
	{
		return tmat3x3<T, P>(m);
	}

	template <typename T, precision P> 
	GLM_FUNC_QUALIFIER tmat4x4<T, P> colMajor4(
		const tvec4<T, P>& v1, 
		const tvec4<T, P>& v2, 
		const tvec4<T, P>& v3, 
		const tvec4<T, P>& v4)
	{
		return tmat4x4<T, P>(v1, v2, v3, v4);
	}

	template <typename T, precision P> 
	GLM_FUNC_QUALIFIER tmat4x4<T, P> colMajor4(
		const tmat4x4<T, P>& m)
	{
		return tmat4x4<T, P>(m);
	}
}//namespace glm
