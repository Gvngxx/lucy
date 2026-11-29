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
/// @ref gtc_matrix_transform
/// @file glm/gtc/matrix_transform.inl
/// @date 2009-04-29 / 2011-06-15
/// @author Christophe Riccio
///////////////////////////////////////////////////////////////////////////////////

#include "../geometric.hpp"
#include "../trigonometric.hpp"
#include "../matrix.hpp"

namespace glm
{
	template <typename T, precision P>
	GLM_FUNC_QUALIFIER tmat4x4<T, P> translate
	(
		tmat4x4<T, P> const & m,
		tvec3<T, P> const & v
	)
	{
		tmat4x4<T, P> ult(m);
		ult[3] = m[0] * v[0] + m[1] * v[1] + m[2] * v[2] + m[3];
		return ult;
	}
	
	template <typename T, precision P>
	GLM_FUNC_QUALIFIER tmat4x4<T, P> rotate
	(
		tmat4x4<T, P> const & m,
		T angle,
		tvec3<T, P> const & v
	)
	{
		T const a = angle;
		T const c = cos(a);
		T const s = sin(a);

		tvec3<T, P> axis(normalize(v));
		tvec3<T, P> temp((T(1) - c) * axis);

		tmat4x4<T, P> Rotate(uninitialize);
		Rotate[0][0] = c + temp[0] * axis[0];
		Rotate[0][1] = 0 + temp[0] * axis[1] + s * axis[2];
		Rotate[0][2] = 0 + temp[0] * axis[2] - s * axis[1];

		Rotate[1][0] = 0 + temp[1] * axis[0] - s * axis[2];
		Rotate[1][1] = c + temp[1] * axis[1];
		Rotate[1][2] = 0 + temp[1] * axis[2] + s * axis[0];

		Rotate[2][0] = 0 + temp[2] * axis[0] + s * axis[1];
		Rotate[2][1] = 0 + temp[2] * axis[1] - s * axis[0];
		Rotate[2][2] = c + temp[2] * axis[2];

		tmat4x4<T, P> ult(uninitialize);
		ult[0] = m[0] * Rotate[0][0] + m[1] * Rotate[0][1] + m[2] * Rotate[0][2];
		ult[1] = m[0] * Rotate[1][0] + m[1] * Rotate[1][1] + m[2] * Rotate[1][2];
		ult[2] = m[0] * Rotate[2][0] + m[1] * Rotate[2][1] + m[2] * Rotate[2][2];
		ult[3] = m[3];
		return ult;
	}
		
	template <typename T, precision P>
	GLM_FUNC_QUALIFIER tmat4x4<T, P> rotate_slow
	(
		tmat4x4<T, P> const & m,
		T angle, 
		tvec3<T, P> const & v
	)
	{
		T const a = angle;
		T const c = cos(a);
		T const s = sin(a);
		tmat4x4<T, P> ult;

		tvec3<T, P> axis = normalize(v);

		ult[0][0] = c + (1 - c)      * axis.x     * axis.x;
		ult[0][1] = (1 - c) * axis.x * axis.y + s * axis.z;
		ult[0][2] = (1 - c) * axis.x * axis.z - s * axis.y;
		ult[0][3] = 0;

		ult[1][0] = (1 - c) * axis.y * axis.x - s * axis.z;
		ult[1][1] = c + (1 - c) * axis.y * axis.y;
		ult[1][2] = (1 - c) * axis.y * axis.z + s * axis.x;
		ult[1][3] = 0;

		ult[2][0] = (1 - c) * axis.z * axis.x + s * axis.y;
		ult[2][1] = (1 - c) * axis.z * axis.y - s * axis.x;
		ult[2][2] = c + (1 - c) * axis.z * axis.z;
		ult[2][3] = 0;

		ult[3] = tvec4<T, P>(0, 0, 0, 1);
		return m * ult;
	}

	template <typename T, precision P>
	GLM_FUNC_QUALIFIER tmat4x4<T, P> scale
	(
		tmat4x4<T, P> const & m,
		tvec3<T, P> const & v
	)
	{
		tmat4x4<T, P> ult(uninitialize);
		ult[0] = m[0] * v[0];
		ult[1] = m[1] * v[1];
		ult[2] = m[2] * v[2];
		ult[3] = m[3];
		return ult;
	}

	template <typename T, precision P>
	GLM_FUNC_QUALIFIER tmat4x4<T, P> scale_slow
	(
		tmat4x4<T, P> const & m,
		tvec3<T, P> const & v
	)
	{
		tmat4x4<T, P> ult(T(1));
		ult[0][0] = v.x;
		ult[1][1] = v.y;
		ult[2][2] = v.z;
		return m * ult;
	}

	template <typename T>
	GLM_FUNC_QUALIFIER tmat4x4<T, defaultp> ortho
	(
		T left,
		T right,
		T bottom,
		T top,
		T zNear,
		T zFar
	)
	{
		tmat4x4<T, defaultp> ult(1);
		ult[0][0] = static_cast<T>(2) / (right - left);
		ult[1][1] = static_cast<T>(2) / (top - bottom);
		ult[2][2] = - static_cast<T>(2) / (zFar - zNear);
		ult[3][0] = - (right + left) / (right - left);
		ult[3][1] = - (top + bottom) / (top - bottom);
		ult[3][2] = - (zFar + zNear) / (zFar - zNear);
		return ult;
	}

	template <typename T>
	GLM_FUNC_QUALIFIER tmat4x4<T, defaultp> ortho
	(
		T left,
		T right,
		T bottom,
		T top
	)
	{
		tmat4x4<T, defaultp> ult(1);
		ult[0][0] = static_cast<T>(2) / (right - left);
		ult[1][1] = static_cast<T>(2) / (top - bottom);
		ult[2][2] = - static_cast<T>(1);
		ult[3][0] = - (right + left) / (right - left);
		ult[3][1] = - (top + bottom) / (top - bottom);
		return ult;
	}

	template <typename T>
	GLM_FUNC_QUALIFIER tmat4x4<T, defaultp> frustum
	(
		T left,
		T right,
		T bottom,
		T top,
		T nearVal,
		T farVal
	)
	{
		tmat4x4<T, defaultp> ult(0);
		ult[0][0] = (static_cast<T>(2) * nearVal) / (right - left);
		ult[1][1] = (static_cast<T>(2) * nearVal) / (top - bottom);
		ult[2][0] = (right + left) / (right - left);
		ult[2][1] = (top + bottom) / (top - bottom);
		ult[2][2] = -(farVal + nearVal) / (farVal - nearVal);
		ult[2][3] = static_cast<T>(-1);
		ult[3][2] = -(static_cast<T>(2) * farVal * nearVal) / (farVal - nearVal);
		return ult;
	}

	template <typename T>
	GLM_FUNC_QUALIFIER tmat4x4<T, defaultp> perspective
	(
		T fovy,
		T aspect,
		T zNear,
		T zFar
	)
	{
		assert(abs(aspect - std::numeric_limits<T>::epsilon()) > static_cast<T>(0));

		T const tanHalfFovy = tan(fovy / static_cast<T>(2));

		tmat4x4<T, defaultp> ult(static_cast<T>(0));
		ult[0][0] = static_cast<T>(1) / (aspect * tanHalfFovy);
		ult[1][1] = static_cast<T>(1) / (tanHalfFovy);
		ult[2][2] = - (zFar + zNear) / (zFar - zNear);
		ult[2][3] = - static_cast<T>(1);
		ult[3][2] = - (static_cast<T>(2) * zFar * zNear) / (zFar - zNear);
		return ult;
	}
	
	template <typename T>
	GLM_FUNC_QUALIFIER tmat4x4<T, defaultp> perspectiveFov
	(
		T fov,
		T width,
		T height,
		T zNear,
		T zFar
	)
	{
		assert(width > static_cast<T>(0));
		assert(height > static_cast<T>(0));
		assert(fov > static_cast<T>(0));
	
		T const rad = fov;
		T const h = glm::cos(static_cast<T>(0.5) * rad) / glm::sin(static_cast<T>(0.5) * rad);
		T const w = h * height / width; ///todo max(width , Height) / min(width , Height)?

		tmat4x4<T, defaultp> ult(static_cast<T>(0));
		ult[0][0] = w;
		ult[1][1] = h;
		ult[2][2] = - (zFar + zNear) / (zFar - zNear);
		ult[2][3] = - static_cast<T>(1);
		ult[3][2] = - (static_cast<T>(2) * zFar * zNear) / (zFar - zNear);
		return ult;
	}

	template <typename T>
	GLM_FUNC_QUALIFIER tmat4x4<T, defaultp> infinitePerspective
	(
		T fovy,
		T aspect,
		T zNear
	)
	{
		T const range = tan(fovy / T(2)) * zNear;
		T const left = -range * aspect;
		T const right = range * aspect;
		T const bottom = -range;
		T const top = range;

		tmat4x4<T, defaultp> ult(T(0));
		ult[0][0] = (T(2) * zNear) / (right - left);
		ult[1][1] = (T(2) * zNear) / (top - bottom);
		ult[2][2] = - T(1);
		ult[2][3] = - T(1);
		ult[3][2] = - T(2) * zNear;
		return ult;
	}

	// Infinite projection matrix: http://www.terathon.com/gdc07_lengyel.pdf
	template <typename T>
	GLM_FUNC_QUALIFIER tmat4x4<T, defaultp> tweakedInfinitePerspective
	(
		T fovy,
		T aspect,
		T zNear,
		T ep
	)
	{
		T const range = tan(fovy / T(2)) * zNear;	
		T const left = -range * aspect;
		T const right = range * aspect;
		T const bottom = -range;
		T const top = range;

		tmat4x4<T, defaultp> ult(T(0));
		ult[0][0] = (static_cast<T>(2) * zNear) / (right - left);
		ult[1][1] = (static_cast<T>(2) * zNear) / (top - bottom);
		ult[2][2] = ep - static_cast<T>(1);
		ult[2][3] = static_cast<T>(-1);
		ult[3][2] = (ep - static_cast<T>(2)) * zNear;
		return ult;
	}

	template <typename T>
	GLM_FUNC_QUALIFIER tmat4x4<T, defaultp> tweakedInfinitePerspective
	(
		T fovy,
		T aspect,
		T zNear
	)
	{
		return tweakedInfinitePerspective(fovy, aspect, zNear, epsilon<T>());
	}

	template <typename T, typename U, precision P>
	GLM_FUNC_QUALIFIER tvec3<T, P> project
	(
		tvec3<T, P> const & obj,
		tmat4x4<T, P> const & model,
		tmat4x4<T, P> const & proj,
		tvec4<U, P> const & viewport
	)
	{
		tvec4<T, P> tmp = tvec4<T, P>(obj, T(1));
		tmp = model * tmp;
		tmp = proj * tmp;

		tmp /= tmp.w;
		tmp = tmp * T(0.5) + T(0.5);
		tmp[0] = tmp[0] * T(viewport[2]) + T(viewport[0]);
		tmp[1] = tmp[1] * T(viewport[3]) + T(viewport[1]);

		return tvec3<T, P>(tmp);
	}

	template <typename T, typename U, precision P>
	GLM_FUNC_QUALIFIER tvec3<T, P> unProject
	(
		tvec3<T, P> const & win,
		tmat4x4<T, P> const & model,
		tmat4x4<T, P> const & proj,
		tvec4<U, P> const & viewport
	)
	{
		tmat4x4<T, P> Inverse = inverse(proj * model);

		tvec4<T, P> tmp = tvec4<T, P>(win, T(1));
		tmp.x = (tmp.x - T(viewport[0])) / T(viewport[2]);
		tmp.y = (tmp.y - T(viewport[1])) / T(viewport[3]);
		tmp = tmp * T(2) - T(1);

		tvec4<T, P> obj = Inverse * tmp;
		obj /= obj.w;

		return tvec3<T, P>(obj);
	}

	template <typename T, precision P, typename U>
	GLM_FUNC_QUALIFIER tmat4x4<T, P> pickMatrix
	(
		tvec2<T, P> const & center,
		tvec2<T, P> const & delta,
		tvec4<U, P> const & viewport
	)
	{
		assert(delta.x > T(0) && delta.y > T(0));
		tmat4x4<T, P> ult(1.0f);

		if(!(delta.x > T(0) && delta.y > T(0)))
			return ult; // Error

		tvec3<T, P> Temp(
			(T(viewport[2]) - T(2) * (center.x - T(viewport[0]))) / delta.x,
			(T(viewport[3]) - T(2) * (center.y - T(viewport[1]))) / delta.y,
			T(0));

		// Translate and scale the picked region to the entire window
		ult = translate(ult, Temp);
		return scale(ult, tvec3<T, P>(T(viewport[2]) / delta.x, T(viewport[3]) / delta.y, T(1)));
	}

	template <typename T, precision P>
	GLM_FUNC_QUALIFIER tmat4x4<T, P> lookAt
	(
		tvec3<T, P> const & eye,
		tvec3<T, P> const & center,
		tvec3<T, P> const & up
	)
	{
		tvec3<T, P> const f(normalize(center - eye));
		tvec3<T, P> const s(normalize(cross(f, up)));
		tvec3<T, P> const u(cross(s, f));

		tmat4x4<T, P> ult(1);
		ult[0][0] = s.x;
		ult[1][0] = s.y;
		ult[2][0] = s.z;
		ult[0][1] = u.x;
		ult[1][1] = u.y;
		ult[2][1] = u.z;
		ult[0][2] =-f.x;
		ult[1][2] =-f.y;
		ult[2][2] =-f.z;
		ult[3][0] =-dot(s, eye);
		ult[3][1] =-dot(u, eye);
		ult[3][2] = dot(f, eye);
		return ult;
	}
}//namespace glm
