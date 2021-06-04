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

	float bernstein_basis(int n, int i, float t) {
		return N_i(n, i) * (std::powf(t, i) * std::powf(1 - t, n - i));
	}

	class bezier_curve {
	public:
		bezier_curve(std::vector<umbra::geometry::ctrl_pt> pts) : m_pts(pts) {}

		std::vector<umbra::geometry::ctrl_pt> generate_vertices(int samples) {

			std::array<float, 20> bernstein_basis_array{};
			std::vector<float> j;
			j.resize(m_pts.size());
			std::vector<umbra::geometry::ctrl_pt> sampled_vertices;
			float step = 1.0f / (static_cast<float>(samples) - 1.0f);
			for (float i = 0; i < 1.0 + (step / 2.0f); i += step) {
				for (int j = 0; j < m_pts.size(); ++j) {
					bernstein_basis_array[j] = bernstein_basis(m_pts.size() - 1, j, i);
				}

				umbra::geometry::ctrl_pt v1;
				v1.pos = { 0.0 , 0.0, 0.0 };
				v1.color = { 0,0,0 };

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

	class bezier_surface {
	public:
		bezier_surface(std::vector<std::vector<umbra::geometry::ctrl_pt>> pts) : m_pts(pts) {}

		std::vector<umbra::geometry::ctrl_pt> generate_vertices(int samples) {
			std::vector<umbra::geometry::ctrl_pt> vertices;
			//vertices.reserve(samples);

			float step_u = static_cast<float>(1) / static_cast<float>(samples);
			float step_w = static_cast<float>(1) / (static_cast<float>(samples));
			for (float u = 0; u <= 1; u += step_u) {
				for (float w = 0; w <= 1; w += step_w){

					umbra::geometry::ctrl_pt v1;
					v1.pos = { 0.0 , 0.0, 0.0 };
					v1.color = { 0,0,0 };

					for (int i = 0; i < m_pts.size() - 1; ++i) {
						float jin = bernstein_basis(m_pts.size() - 1, i, u);
						for (int j = 0; j < m_pts[0].size() - 1; ++j) {
							float kjm = bernstein_basis(m_pts[0].size() - 1, j, w);
							v1.pos.x += jin * kjm * m_pts[i][j].pos.x;
							v1.pos.y += jin * kjm * m_pts[i][j].pos.y;
							v1.pos.z += jin * kjm * m_pts[i][j].pos.z;

						}
					}
					vertices.push_back(v1);
				}
			}

			return vertices;
		}
		

	private:
		std::vector<std::vector<umbra::geometry::ctrl_pt>> m_pts;
	};


	enum class rationality{
		rational,
		nonrational
	};

	enum class periodicity {
		open,
		periodic
	};

	bool compare_float(float x, float y, float epsilon = 0.01f) {
		if (fabs(x - y) < epsilon)
			return true; //they are same
		return false; //they are not same
	}

	void bspline_basis(int order, float t, int ctrl_pt_ct, const std::vector<float>& knot_vector, std::vector<float>& basis_functions) {
		std::vector<float> temp;
		temp.resize(20);

		int order_plus_count = order + ctrl_pt_ct;
		
		for (int i = 0; i < order_plus_count-1; ++i) {
			if ( t >= knot_vector[i] && t < knot_vector[i + 1]){
				temp[i] = 1.0f;
			}
			else {
				temp[i] = 0.0f;
			}
		}

		for (int k = 2; k <= order; ++k) {
			for (int i = 0; i < order_plus_count - k; ++i) {
				float d;
				float e;
				if (temp[i] != 0) {
					d = ((t - knot_vector[i]) * temp[i]) / (knot_vector[i + k - 1] - knot_vector[i]);
				}
				else {
					d = 0;
				}

				if (temp[i + 1] != 0) {
					e = ((knot_vector[i + k] - t) * temp[i + 1]) / (knot_vector[i + k] - knot_vector[i + 1]);
				}else {
					e = 0;
				}

				temp[i] = d + e;
			}
		}

		if (t == knot_vector[order_plus_count-1]) {
			temp[ctrl_pt_ct-1] = 1;
		}

		for (int i = 0; i < ctrl_pt_ct; ++i) {
			basis_functions[i] = temp[i];
		}

		if (t == knot_vector[order_plus_count-1]) {
			basis_functions[ctrl_pt_ct - 1] = 1;
		}
	}

	std::vector<float> generate_uniform_knot_vector(const int num_ctrl_pts, const int order) {
		std::vector<float> knot_vector;
		int npluso = num_ctrl_pts + order;
		knot_vector.resize(npluso);
		int nplus2 = num_ctrl_pts + 2;

		for (int i = 0; i < order; ++i) {
			knot_vector[i] = 0;
		}

		for (int i = order; i < num_ctrl_pts; ++i) {
			knot_vector[i] = i - order + 1;
		}

		for (int i = num_ctrl_pts; i < npluso; ++i) {
			knot_vector[i] = num_ctrl_pts - order + 1;
		}

		return knot_vector;
	}



	class bspline {
	public:
		bspline(std::string hull_id, rationality r, periodicity p, int order_u, int order_v,const std::vector<std::vector<ctrl_pt>>& ctrl_net)
			: m_hull_id(hull_id),
			m_r(r),
			m_p(p),
			m_k_u(order_u),
			m_k_v(order_v),
			m_control_net(ctrl_net)
		{
			
		}

		virtual ~bspline() {};

		//Assuming working with u
		std::vector<ctrl_pt> generate_2D_bspline(int sample) {
			std::vector<ctrl_pt> sampled_pts;
			sampled_pts.reserve(sample);
			std::vector<float> basis_vector;
			basis_vector.resize(20);
			int nplusc = m_control_net[0].size() + m_k_u - 1;

			m_knot_u = generate_uniform_knot_vector(m_control_net[0].size(), m_k_u);
			float step = m_knot_u[nplusc] / (static_cast<float>(sample));
			for (float t = 0; t < m_knot_u[nplusc]; t += step)
			{
				bspline_basis(m_k_u, t, m_control_net[0].size(), m_knot_u, basis_vector);
				umbra::geometry::ctrl_pt v1;
				v1.pos = { 0.0 , 0.0, 0.0 };
				v1.color = { 0 ,1-t,t };

				for (int k = 0; k < m_control_net[0].size(); ++k) {
					v1.pos.x += basis_vector[k] * m_control_net[0][k].pos.x;
					v1.pos.y += basis_vector[k] * m_control_net[0][k].pos.y;
					v1.pos.z += basis_vector[k] * m_control_net[0][k].pos.z;
				}

				sampled_pts.push_back(v1);
			}

			return sampled_pts;
		}

	private:
		std::string m_hull_id;
		rationality m_r;
		periodicity m_p;
		int m_k_u{ 0 };
		int m_k_v{ 0 };
		std::vector<float> m_knot_u;
		std::vector<float> m_knot_v;
		std::vector<std::vector<ctrl_pt>> m_control_net;
	};
}

#endif //UMBRA_VISUALIZATION_BSPLINE_H
