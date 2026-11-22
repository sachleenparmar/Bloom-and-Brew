#include "bezier.hpp"

#include <cmath>

glm::vec3 bezier::calculate_position(const CubicBezierSegment& bezier, float t)
{
    glm::vec3 pos = static_cast<float>(std::pow(1 - t, 3)) * bezier.p0
                  + 3 * t * static_cast<float>(std::pow(1 - t, 2)) * bezier.p1
                  + 3 * static_cast<float>(std::pow(t, 2)) * (1 - t) * bezier.p2
                  + static_cast<float>(std::pow(t, 3)) * bezier.p3;
    return pos;
}

glm::vec3 bezier::calculate_tangent(const CubicBezierSegment &bezier, float t)
{
    glm::vec3 tangent = 3 * static_cast<float>(std::pow(1 - t, 2)) * (bezier.p1 - bezier.p0)
                  + 6 * t * (1 - t) * (bezier.p2 - bezier.p1)
                  + 3 * static_cast<float>(std::pow(t, 2)) * (bezier.p3 - bezier.p2);

    return tangent;
}

std::vector<glm::vec3> bezier::sample_segment_positions(const CubicBezierSegment &bezier, int subdivisions)
{
    std::vector<glm::vec3> result;

    if(subdivisions <= 0) return result;

    for (int i = 0; i <= subdivisions; i++){
        float t = i / static_cast<float>(subdivisions);
        result.push_back(calculate_position(bezier, t));
    }
    return result;
}

std::vector<glm::vec3> bezier::sample_path_positions(const CubicBezierPath &bezier, int subdivisions)
{
    std::vector<glm::vec3> result;

    if(subdivisions <= 0) return result;

    for (int i = 0; i < bezier.segments.size(); i++){
        CubicBezierSegment segment = bezier.segments[i];
        std::vector<glm::vec3> segment_positions = sample_segment_positions(segment, subdivisions);
        
        if (i == 0){
           result.push_back(segment_positions.front());
        }

        result.insert(result.end(), segment_positions.begin() + 1, segment_positions.end());
    }

    return result;
}
