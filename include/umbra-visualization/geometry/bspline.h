//
// Created by Craig Scott on 5/29/21.
//

#ifndef UMBRA_VISUALIZATION_BSPLINE_H
#define UMBRA_VISUALIZATION_BSPLINE_H

#include "mesh.h"

#include <string>
#include <glm/glm.hpp>
#include <cmath>
#include <vector>
namespace umbra::geometry {

	constexpr static int factorial(int f) {
		if (!f)
			return 1;

		auto factorial = 1;
		for (int i = 1; i <= f; ++i) {
			factorial *= i;
		}

		return factorial;
	}

	float N_i(int n, int i) {
		return factorial(n) / (factorial(i) * factorial(n - i));
	}

	float berstein_basis(int n, int i, float t) {
		return N_i(n, i)* (std::powf(t, i) * std::powf(1 - t, n - i));
	}

	class bezier_curve {
	public:
		bezier_curve(std::vector<umbra::geometry::ctrl_pt> pts) : m_pts(pts){}

		std::vector<umbra::geometry::vertex> generate_vertices(int samples) {
			
			std::array<float, 20> bernstein_basis_array{};
			std::vector<float> j;
			j.resize(m_pts.size());
			std::vector<umbra::geometry::vertex> sampled_vertices;
			float step = 1.0f / (static_cast<float>(samples) - 1.0f);
			for (float i = 0; i < 1.0 + (step/2.0f); i += step) {
				for (int j = 0; j < m_pts.size(); ++j) {
					bernstein_basis_array[j] = berstein_basis(m_pts.size() - 1, j, i);
				}
				
				umbra::geometry::vertex v1;
				v1.pos = { 0.0 , 0.0, 0.0};
				v1.color = { 1.0f - i,i,0 };

				for (int k = 0; k < m_pts.size(); ++k) {
					v1.pos.x += bernstein_basis_array[k] * m_pts[k].pos.x;
					v1.pos.y += bernstein_basis_array[k] * m_pts[k].pos.y;
					v1.pos.z += bernstein_basis_array[k] * m_pts[k].pos.z;
				}

				sampled_vertices.push_back(v1);
			}

			return sampled_vertices;
		}

	private:
		std::vector<umbra::geometry::ctrl_pt> m_pts;
	};


	enum class rationality{
		rational,
		nonrational
	};

	enum class periodicity {
		open,
		periodic
	};

	class bspline {
	public:
		bspline(std::string hull_id, rationality r, periodicity p, int order_u, int order_v, std::vector<float> knot_u, std::vector<float> knot_v, std::vector<std::vector<float>> ctrl_net)
			: m_hull_id(hull_id),
			m_r(r),
			m_p(p),
			m_k_u(order_u),
			m_k_v(order_v)
		{}

		virtual ~bspline() {};

	private:
		std::string m_hull_id;
		rationality m_r;
		periodicity m_p;
		int m_k_u{ 0 };
		int m_k_v{ 0 };
		std::vector<float> m_knot_u;
		std::vector<float> m_knot_v;
	};
}

#endif //UMBRA_VISUALIZATION_BSPLINE_H
