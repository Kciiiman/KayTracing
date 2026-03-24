#pragma once

#include "Procedural.hpp"
#include "glm/glm.hpp"

class Sphere : public Procedural
{
public:
    Sphere(const glm::vec3& center, float radius) :
        m_Center(center), m_Radius(radius)
    {
    }
    ~Sphere() = default;

    std::pair<glm::vec3, glm::vec3> BoundingBox() const override
    {
        return std::make_pair(m_Center - m_Radius, m_Center + m_Radius);
    }

    const glm::vec3& getCenter() const { return m_Center; }
    float getRadius() const { return m_Radius; }

private:
    glm::vec3 m_Center;
    float m_Radius;
};
