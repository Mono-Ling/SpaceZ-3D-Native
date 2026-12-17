#include <Core/Collision/NarrowPhase/NarrowPhase.h>
#include <Core/Collision/Geometry/Simplex.h>
#include <Core/Framework/Math/Math.h>
using namespace SpaceZ_3D::Math;
using namespace std;

namespace SpaceZ_3D::Collision
{
    std::pair<bool, CollisionInfo> ContinuousDetect(ContinuousConvexState& first, ContinuousConvexState& second, float& time)
    {
        if(!first || !second || LessNear(time, 0.0f))
            return {false, {}};
        float endTime = time;
        time = 0.0f;
        Simplex simplex;
        Vector3 separateAxis;
        bool isCollision = GJK(first.state, second.state, simplex, &separateAxis);
        for(int i = 0; i < MAX_ITERATION && !isCollision; i++)
        {
            if(Near(separateAxis, Vector3::zero))
            {
                if(GreaterNear(time, endTime))
                    break;
                time += Epsilon;
                first.Step(Epsilon);
                second.Step(Epsilon);
                isCollision = GJK(first.state, second.state, simplex, &separateAxis);
                continue;
            }
            separateAxis = separateAxis.Normalized();
            auto supportA = first.state.Support(separateAxis);
            auto supportB = second.state.Support(-separateAxis);

            auto offset = supportB - supportA;
            float x = Abs(Dot(offset, separateAxis));

            auto rA = supportA - first.state.Position();
            auto rB = supportB - second.state.Position();
            rA -= rA.ProjectionVector(separateAxis);
            rB -= rB.ProjectionVector(-separateAxis);
            auto vA = Abs(Dot(first.linearVelocity, separateAxis)) + first.angularVelocity.Length() * rA.Length();
            auto vB = Abs(Dot(second.linearVelocity, -separateAxis)) + second.angularVelocity.Length() * rB.Length();
            float v = vA + vB;
            if(Near(v, 0.0f))
                break;

            float t = x / v;
            if(t < 0.0f || t + time > endTime)
                break;

            t = Max(t, Epsilon);
            first.Step(t);
            second.Step(t);
            time += t;

            isCollision = GJK(first.state, second.state, simplex, &separateAxis);
        }
        if(isCollision)
            return {true, EPA(first.state, second.state, simplex.Points())};
        if(time < endTime)
        {
            first.Step(endTime - time);
            second.Step(endTime - time);
        }
        time = endTime;
        return {false, {}};
    }
}
