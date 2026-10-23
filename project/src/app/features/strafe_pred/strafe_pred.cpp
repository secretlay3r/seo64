#include "strafe_pred.hpp"

// #define DEBUG_STRAFES

bool StrafePred::pointsSane(const std::vector<vec3>& points, float& dir)
{
    if (points.size() < 3)
        return false;

    for (size_t i = 0; i < points.size(); ++i)
    {
        for (size_t j = i + 1; j < points.size(); ++j)
        {
            if (points[i].distTo(points[j]) < 1.5f)
                return false;
        }
    }

    float prev_turn = 0.0f;
    bool first_turn = true;

    for (size_t i = 0; i + 2 < points.size(); ++i)
    {
        const vec3 a{
            points[i + 1].x - points[i].x,
            points[i + 1].y - points[i].y,
            0.0f
        };

        const vec3 b{
            points[i + 2].x - points[i + 1].x,
            points[i + 2].y - points[i + 1].y,
            0.0f
        };

        const float cross = a.x * b.y - a.y * b.x;
        const float dot = a.x * b.x + a.y * b.y;

        if (fabsf(cross) < 0.001f)
            return false;

        const float turn = atan2f(cross, dot);

        if (fabsf(turn) < math::degToRad(0.2f))
            return false;

        if (!first_turn && turn * prev_turn < 0.0f)
            return false;

        prev_turn = turn;
        first_turn = false;
    }

    dir = (prev_turn > 0.0f) ? -1.0f : 1.0f;

    return true;
}

bool StrafePred::calc(
    const std::vector<vec3>& points,
    const float player_speed,
    float& yaw_per_tick)
{
    float strafe_dir{};

    if (!pointsSane(points, strafe_dir))
        return false;

    const vec3& a = points[points.size() - 3];
    const vec3& b = points[points.size() - 2];
    const vec3& c = points[points.size() - 1];

    const float ab_x = b.x - a.x;
    const float ab_y = b.y - a.y;

    const float bc_x = c.x - b.x;
    const float bc_y = c.y - b.y;

    const float ca_x = a.x - c.x;
    const float ca_y = a.y - c.y;

    const float ab_len = sqrtf(ab_x * ab_x + ab_y * ab_y);
    const float bc_len = sqrtf(bc_x * bc_x + bc_y * bc_y);
    const float ca_len = sqrtf(ca_x * ca_x + ca_y * ca_y);

    const float cross = ab_x * bc_y - ab_y * bc_x;

    if (fabsf(cross) < 0.001f)
        return false;

    const float radius = (ab_len * bc_len * ca_len)
        / (2.0f * fabsf(cross));

    if (radius < 5.0f || !std::isfinite(radius))
        return false;

    yaw_per_tick = std::clamp(
        math::radToDeg((player_speed / radius) * strafe_dir),
        -5.0f,
        5.0f
    );

    return true;
}