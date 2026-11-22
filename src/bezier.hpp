#pragma once

#include <glm/vec3.hpp>
#include <vector>

namespace bezier {
    /* Reference : Cubic Bezier Curve
        https://en.wikipedia.org/wiki/B%C3%A9zier_curve */
    struct CubicBezierSegment {
        glm::vec3 p0 = glm::vec3(0.f, 0.f, 0.f);    // Start Point
        glm::vec3 p1 = glm::vec3(0.f, 0.f, 0.f);    // Control Start Direction
        glm::vec3 p2 = glm::vec3(0.f, 0.f, 0.f);    // Control End Direction
        glm::vec3 p3 = glm::vec3(0.f, 0.f, 0.f);    // End Point
    };

    struct CubicBezierPath{
        std::vector<CubicBezierSegment> segments;
    };

    glm::vec3 calculate_position(const CubicBezierSegment& bezier, float t);
    glm::vec3 calculate_tangent(const CubicBezierSegment& bezier, float t);
    std::vector<glm::vec3> sample_segment_positions(const CubicBezierSegment& bezier, int subdivisions);
    std::vector<glm::vec3> sample_path_positions(const CubicBezierPath& bezier, int subdivisions);

}