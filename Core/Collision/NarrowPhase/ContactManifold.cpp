#include <Core/Collision/NarrowPhase/NarrowPhase.h>
#include <Core/Framework/Math/SolidGeometry.h>
#include <algorithm>
using namespace SpaceZ_3D::Math;
using namespace std;

namespace SpaceZ_3D::Collision
{
    namespace
    {
        static void ProjectToPlane(vector<Vector3>& plane, const Vector3& origin, const Vector3& normal)
        {
            for(auto& vertex : plane)
                vertex = ProjectToPlane(vertex, origin, normal);
        }
        // 平面多边形包含点判断
        bool ContainsPoint(const Vector3& point, const Line& line, const Vector3& normal)
        {
            return Dot(Cross(point - line.first, line.second - line.first), normal) > 0.0f;
        }
        pair<bool, Line> ClipLine(const Line& line, const vector<Vector3>& polygon, const Vector3& normal)
        {
            bool startContain = true;
            bool endContain = true;
            int len = (int)polygon.size();
            for(int i = 0; i < len; i++)
            {
                Line edge(polygon[i], polygon[(i + 1) % len]);

                if(startContain && !ContainsPoint(line.first, edge, normal))
                    startContain = false;
                if(endContain && !ContainsPoint(line.second, edge, normal))
                    endContain = false;
            }

            if(startContain && endContain)
                return { true, line };

            Line ans;
            int curr = 0;
            if(startContain || endContain)
            {
                ans.first = startContain ? line.first : line.second;
                curr++;
            }

            for(int i = 0; i < len; i++)
            {
                Line edge(polygon[i], polygon[(i + 1) % len]);
                auto intersect = PlanarIntersectPoint(edge, line);
                if(!intersect.first)
                    continue;
                if(!curr)
                    ans.first = intersect.second;
                else
                    ans.second = intersect.second;
                if(++curr == 2)
                    break;
            }
            if(!curr)
                return {false, {}};
            if(curr == 1)
                return {true, {ans.first, ans.first}};
            return {true, ans};
        }
        vector<Vector3> ClipPolygon(const vector<Vector3>& polygon, const vector<Vector3>& clip, const Vector3& normal)
        {
            vector<Vector3> ans = polygon;

            int clipLen = (int)clip.size();
            for(int i = 0; i < clipLen; i++)
            {
                vector<Vector3> curr = move(ans);
                if(curr.empty())
                    break;
                Line clipEdge(clip[i], clip[(i + 1) % clipLen]);
                for(int j = 0; j < curr.size(); j++)
                {
                    const auto& start = curr[j];
                    const auto& end = curr[(j + 1) % curr.size()];
                    Line edge(start, end);

                    bool startContain = ContainsPoint(start, clipEdge, normal);
                    bool endContain = ContainsPoint(end, clipEdge, normal);
                    if(startContain)
                    {
                        if(!endContain)
                        {
                            auto intersect = PlanarIntersectPoint(edge, clipEdge, false);
                            if(intersect.first)
                                ans.emplace_back(intersect.second);
                        }
                        else
                            ans.emplace_back(end);
                    }
                    else if(endContain)
                    {
                        auto intersect = PlanarIntersectPoint(edge, clipEdge, false);
                        if(intersect.first)
                            ans.emplace_back(intersect.second);
                        ans.emplace_back(end);
                    }
                }
            }
            return ans;
        }
    }

    vector<CollisionInfo> ContactManifold(const ConvexState& first, const ConvexState& second, const CollisionInfo& info)
    {
        if(!first || !second || !info)
            return {};
        Vector3 normal = info.normal.Normalized();
        Vector3 point = info.point;

        auto planeA = first.Plane(-normal);
        auto planeB = second.Plane(normal);

        if(planeA.empty() || planeB.empty())
            return {info};

        vector<CollisionInfo> ans;
        ProjectToPlane(planeA, point, normal);
        ProjectToPlane(planeB, point, normal);

        if(planeA.size() == 1 || planeB.size() == 1)
        {
            CollisionInfo curr;
            if(planeA.size() == 1 && planeB.size() == 1)
                curr.point = (planeA.front() + planeB.front()) / 2.0f;
            else
                curr.point = planeA.size() == 1 ? planeA.front() : planeB.front();

            curr.normal = normal;
            curr.depth = info.depth;
            return {curr};
        }

        if(planeA.size() == 2 || planeB.size() == 2)
        {
            pair<bool, Line> clip;
            if(planeA.size() == 2 && planeB.size() == 2)
            {
                Line lineA(planeA[0], planeA[1]);
                Line lineB(planeB[0], planeB[1]);
                clip = ClipSegment(lineA, lineB);
                if(!clip.first)
                {
                    auto intersect = PlanarIntersectPoint(lineA, lineB);
                    if(intersect.first)
                        clip = {true, {intersect.second, intersect.second}};
                }
            }
            else if(planeA.size() == 2)
                clip = ClipLine({planeA[0], planeA[1]}, planeB, normal);
            else
                clip = ClipLine({planeB[0], planeB[1]}, planeA, -normal);

            if(!clip.first)
                return {info};
            auto& line = clip.second;
            CollisionInfo curr;
            curr.depth = info.depth;
            curr.point = line.first;
            curr.normal = normal;
            ans.emplace_back(curr);
            if(Near(line.first, line.second))
                return ans;
            curr.point = line.second;
            ans.emplace_back(curr);
            return ans;
        }

        auto points = planeA.size() > planeB.size()
                    ? ClipPolygon(planeA, planeB, normal)
                    : ClipPolygon(planeB, planeA, -normal);
        for(auto& p : points)
        {
            CollisionInfo curr;
            curr.depth = info.depth;
            curr.point = p;
            curr.normal = normal;
            ans.emplace_back(curr);
        }
        if(ans.empty())
            return {info};
        return ans;
    }
}
