#pragma once

#include "Material.hpp"
#include "Vertex.hpp"
#include <vector>


class CornellBox 
{
public:
    static void create(
        float scale,
        std::vector<Vertex>& vertices,
        std::vector<uint32_t>& indices,
        std::vector<Material>& materials);
};


