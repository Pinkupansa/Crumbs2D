#pragma once
#include <cstdint>
#include <cassert>
#include <glm/vec2.hpp>
namespace Crumbs2D
{
enum class ShapeType : uint8_t { Circle, Box };

struct CircleData
{ float Radius = 1.0f; };

struct BoxData
{ glm::vec2 HalfExtents = {1.0f, 1.0f}; };

class ColliderGeometry
{
private:
    ShapeType m_Type;

    union
    {
        CircleData m_AsCircle;
        BoxData m_AsBox;
    };
    ColliderGeometry() : m_Type(ShapeType::Box), m_AsBox{} {}

public:
    ShapeType GetType() const { return m_Type; }
    CircleData AsCircle() const
    {
        assert(m_Type == ShapeType::Circle);
        return m_AsCircle;
    }
    BoxData AsBox() const
    {
        assert(m_Type == ShapeType::Box);
        return m_AsBox;
    }
    static ColliderGeometry MakeCircle(const CircleData& data)
    {
        ColliderGeometry geometry;
        geometry.m_Type = ShapeType::Circle;
        geometry.m_AsCircle = data;
        return geometry;
    }

    static ColliderGeometry MakeBox(const BoxData& data)
    {
        ColliderGeometry geometry;
        geometry.m_Type = ShapeType::Box;
        geometry.m_AsBox = data;
        return geometry;
    }
};
} // namespace Crumbs2D