#include "ModelViewController.hpp"
#include "Vulkan/Vulkan.hpp"

#include "glfw/glfw3.h"
#include "glm/gtc/matrix_transform.hpp"

void ModelViewController::Reset(const glm::mat4 &modelView)
{
    const auto inverse = glm::inverse(modelView);

	m_Position = inverse * glm::vec4(0, 0, 0, 1);
	m_Orientation = glm::mat4(glm::mat3(modelView));
	
	m_CameraRotX = 0;
	m_CameraRotY = 0;
	m_ModelRotX = 0;
	m_ModelRotY = 0;

	m_MouseLeftPressed = false;
	m_MouseRightPressed = false;

	updateVectors();
}

glm::mat4 ModelViewController::getModelView() const
{
    const auto cameraRotX = static_cast<float>(m_ModelRotX / 300.0);
	const auto cameraRotY = static_cast<float>(m_ModelRotY / 300.0);

    const auto model = 
        glm::rotate(glm::mat4(1.0f), cameraRotY * glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f)) *
		glm::rotate(glm::mat4(1.0f), cameraRotX * glm::radians(90.0f), glm::vec3(1.0f, 0.0f, 0.0f));

    const auto view = m_Orientation * glm::translate(glm::mat4(1), -glm::vec3(m_Position));

    return view * model;
}

bool ModelViewController::onKey(int key, int scancode, int action, int mods)
{
    switch (key)
	{
	case GLFW_KEY_S: m_CameraMovingBackward = action != GLFW_RELEASE; return true;
	case GLFW_KEY_W: m_CameraMovingForward = action != GLFW_RELEASE; return true;
	case GLFW_KEY_A: m_CameraMovingLeft = action != GLFW_RELEASE; return true;
	case GLFW_KEY_D: m_CameraMovingRight = action != GLFW_RELEASE; return true;
	case GLFW_KEY_E: m_CameraMovingDown = action != GLFW_RELEASE; return true;
	case GLFW_KEY_Q: m_CameraMovingUp = action != GLFW_RELEASE; return true;
	default: return false;
	}
}

bool ModelViewController::onCursorPosition(double xpos, double ypos)
{
    const auto deltaX = static_cast<float>(xpos - m_MousePosX);
	const auto deltaY = static_cast<float>(ypos - m_MousePosY);

	if (m_MouseLeftPressed)
	{
		m_CameraRotX += deltaX;
		m_CameraRotY += deltaY;
	}

	if (m_MouseRightPressed)
	{
		m_ModelRotX += deltaX;
		m_ModelRotY += deltaY;
	}

    m_MousePosX = xpos;
    m_MousePosY = ypos;

    return m_MouseLeftPressed || m_MouseRightPressed;
}

bool ModelViewController::onMouseButton(int button, int action, int mods)
{
	if (button == GLFW_MOUSE_BUTTON_LEFT)
	{
		m_MouseLeftPressed = action == GLFW_PRESS;
	}

	if (button == GLFW_MOUSE_BUTTON_RIGHT)
	{
		m_MouseRightPressed = action == GLFW_PRESS;
	}

	return true;
}

bool ModelViewController::updateCamera(double speed, double timeDelta)
{
    const auto d = static_cast<float>(speed * timeDelta);

	if (m_CameraMovingLeft) moveRight(-d);
	if (m_CameraMovingRight) moveRight(d);
	if (m_CameraMovingBackward) moveForward(-d);
	if (m_CameraMovingForward) moveForward(d);
	if (m_CameraMovingDown) moveUp(-d);
	if (m_CameraMovingUp) moveUp(d);

	const float rotationDiv = 300;
	rotate(m_CameraRotX / rotationDiv, m_CameraRotY / rotationDiv);

	const bool updated =
		m_CameraMovingLeft ||
		m_CameraMovingRight ||
		m_CameraMovingBackward ||
		m_CameraMovingForward ||
		m_CameraMovingDown ||
		m_CameraMovingUp ||
		m_CameraRotX != 0 ||
		m_CameraRotY != 0;

	m_CameraRotX = 0;
	m_CameraRotY = 0;

	return updated;
}

void ModelViewController::moveForward(float d)
{
    m_Position += d * m_Forward;
}

void ModelViewController::moveRight(float d)
{
    m_Position += d * m_Right;
}

void ModelViewController::moveUp(float d)
{
    m_Position += d * m_Up;
}

void ModelViewController::rotate(float y, float x)
{
    m_Orientation = 
        glm::rotate(glm::mat4(1), x, glm::vec3(1, 0, 0)) * 
        m_Orientation *
        glm::rotate(glm::mat4(1), y, glm::vec3(0, 1, 0));

    updateVectors();
}

void ModelViewController::updateVectors()
{
    // Given the ortientation matrix, find out the x,y,z vector orientation.
	const auto inverse = glm::inverse(m_Orientation);
	
	m_Right = inverse * glm::vec4(1, 0, 0, 0);
	m_Up = inverse * glm::vec4(0, 1, 0, 0);
	m_Forward = inverse * glm::vec4(0, 0, -1, 0);
}
