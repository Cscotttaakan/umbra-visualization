#ifndef UMBRA_GRAPHICS_WINDOW_H
#define UMBRA_GRAPHICS_WINDOW_H
#include <functional>
#include <umbra-visualization/graphics/window.h>
#include <umbra-visualization/graphics/camera.h>

#include "glfw/include/GLFW/glfw3.h"

#ifdef _WIN32
#define GLFW_EXPOSE_NATIVE_WIN32
#endif
#include "glfw/include/GLFW/glfw3native.h"

namespace umbra::graphics {
	template <class TWindowHandle>
	struct window {
	public:
		std::function<void*()> native_handle;
		std::function<TWindowHandle()> handle;
	};

	struct input_callbacks {
	public:
		std::function<void()> process_inputs;
	};

	class glfw_window : public window<GLFWwindow*>, public input_callbacks{
	public:
		~glfw_window() {
		}
		glfw_window(float width, float height, std::string title, std::shared_ptr<Camera> ccamera = nullptr) : m_view_camera(ccamera) {
			m_width = width;
			m_height = height;
			lastX = width / 2.0f;
			lastY = height / 2.0f;
			GLFWwindow* cwindow = glfwCreateWindow(width, height, title.c_str(), NULL, NULL);
			if (!cwindow)
			{
				// Window or OpenGL context creation failed
			}

			handle = [cwindow]() mutable {
				return cwindow;
			};

			native_handle = [cwindow]() mutable {
				auto window_handle = glfwGetWin32Window(cwindow);
				return (void*)window_handle;
			};

			glfwSetWindowUserPointer(cwindow, this);
			glfwSetCursorPosCallback(cwindow, [](GLFWwindow* window, double xpos, double ypos) {
				
				glfw_window* w = reinterpret_cast<glfw_window*>(glfwGetWindowUserPointer(window));
				if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS) {
					auto& X = w->lastX;
					auto& Y = w->lastY;
					auto& first = w->firstMouse;
					auto camera = w->m_view_camera;
					/*
					if (first)
					{
						X = xpos;
						Y = ypos;
						first = false;
					}

					float xoffset = xpos - X;
					float yoffset = Y - ypos; // reversed since y-coordinates go from bottom to top

					X = xpos;
					Y = ypos;
					*/
					if (camera)
						camera->Move2D(xpos, ypos);
				}
			});

			glfwSetScrollCallback(cwindow, [](GLFWwindow* window, double xoffset, double yoffset) {

				glfw_window* w = reinterpret_cast<glfw_window*>(glfwGetWindowUserPointer(window));
					auto camera = w->m_view_camera;
					if (camera)
						camera->OrthoZoom(float(yoffset));
				});

			process_inputs = [cwindow, ccamera]() {
				if (ccamera) {
					if (glfwGetKey(cwindow, GLFW_KEY_W) == GLFW_PRESS) {
						ccamera->Move(FORWARD);
					}
					if (glfwGetKey(cwindow, GLFW_KEY_S) == GLFW_PRESS) {
						ccamera->Move(BACK);
					}
					if (glfwGetKey(cwindow, GLFW_KEY_A) == GLFW_PRESS) {
						ccamera->Move(LEFT);
					}
					if (glfwGetKey(cwindow, GLFW_KEY_D) == GLFW_PRESS) {
						ccamera->Move(RIGHT);
					}
				}
			};
		}
	private:
		std::shared_ptr<Camera> m_view_camera;
		float m_width{ 0 };
		float m_height{ 0 };
		float lastX = 800 / 2.0f;
		float lastY = 600 / 2.0f;
		bool firstMouse = true;
		// timing
		float deltaTime = 0.0f;	// time between current frame and last frame
		float lastFrame = 0.0f;
	};

}
#endif //UMBRA_VISUALIZATION_SHADER_H