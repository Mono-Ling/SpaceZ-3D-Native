#include <Core/Collision/Geometry/Polyhedron.h>
#include <Core/Framework/Math/SolidGeometry.h>
#include <Core/Framework/Math/Math.h>
#include <Core/Framework/Hash/HashCode.h>
#include <algorithm>
#include <cfloat>
using namespace SpaceZ_3D::Math;
using namespace std;

namespace SpaceZ_3D::Collision
{
    Polyhedron::Face::Face(int a, int b, int c, const vector<Vector3>& points)
        : vertexs{a, b, c}
    {
        size_t size = points.size();
        if(a < 0 || b < 0 || c < 0
        || a >= size || b >= size || c >= size)
        {
            used = false;
            return;
        }

        used = !IsCollinear(points[a], points[b], points[c]);
        if(!used)
            return;

        const auto& A = points[a];
        const auto& B = points[b];
        const auto& C = points[c];
        normal = Cross(B - A, C - A).Normalized();

        float h = Dot(normal, A);
        if(h < 0.0f)
        {
            normal = -normal;
            h = -h;
        }
        distance = h;
    }
    bool Polyhedron::Face::IsVisible(const Vector3& point, const vector<Vector3>& points)
    {
        auto dir = point - points.at(vertexs[0]);
        return Dot(dir, normal) > 0.0f;
    }

    size_t Polyhedron::EdgeHash::operator()(const Polyhedron::Edge& edge) const
    {
        return edge.first < edge.second
            ? HashCombine(edge.first, edge.second)
            : HashCombine(edge.second, edge.first);
    }
    bool Polyhedron::EdgeEqual::operator()(const Edge& a, const Edge& b) const
    {
        Edge realA
        {
            Min(a.first, a.second),
            Max(a.first, a.second),
        };
        Edge realB
        {
            Min(b.first, b.second),
            Max(b.first, b.second),
        };
        return realA == realB;
    }

    Polyhedron::Polyhedron(const array<Vector3, 4>& points)
    {
        for(auto& point : points)
            _points.emplace_back(point);

        Face A(0, 1, 2, _points);
        Face B(0, 1, 3, _points);
        Face C(0, 2, 3, _points);
        Face D(1, 2, 3, _points);
        if(A.used)
            _faces.emplace_back(A);
        if(B.used)
            _faces.emplace_back(B);
        if(C.used)
            _faces.emplace_back(C);
        if(D.used)
            _faces.emplace_back(D);
    }

    Polyhedron::operator bool() const
    {
        if(_points.size() < 4)
            return false;
        return !Coplanar(_points[0], _points[1], _points[2], _points[3]);
    }
    void Polyhedron::MinFaceToOriginDis(Vector3& normal, float& dis) const
    {
        int index = GetMinFaceToOriginDisIndex();
        if(index < 0)
            return;
        normal = _faces[index].normal;
        dis = _faces[index].distance;
    }
    bool Polyhedron::IsApproachBound(const Vector3& point) const
    {
        int index = GetMinFaceToOriginDisIndex();
        if(index < 0)
            return false;
        auto& face = _faces[index];
        return LessNear(Dot(point, face.normal) - face.distance, 0.0f);
    }
    void Polyhedron::AddPoint(const Vector3& point)
    {
        SignVisibleFace(point);
        auto edges = VisibleBound();
        RemoveVisibleFace();

        _points.emplace_back(point);
        for(auto& edge : edges)
        {
            Face curr((int)_points.size() - 1, edge.first, edge.second, _points);
            if(curr.used)
                _faces.emplace_back(curr);
        }
    }

    int Polyhedron::GetMinFaceToOriginDisIndex() const
    {
        float minDis = FLT_MAX;
        int ans = -1;
        for(int i = 0; i < _faces.size(); i++)
            if(_faces[i].distance < minDis)
            {
                minDis = _faces[i].distance;
                ans = i;
            }
        return ans;
    }
    void Polyhedron::SignVisibleFace(const Vector3& newPoint)
    {
        for(auto& face : _faces)
            if(face.IsVisible(newPoint, _points))
                face.used = false;
    }
    vector<Polyhedron::Edge> Polyhedron::VisibleBound()
    {
        if(!*this)
            return {};
        for(auto& face : _faces)
        {
            if(face.used)
                continue;
            _edgeMap[{face.vertexs[0], face.vertexs[1]}]++;
            _edgeMap[{face.vertexs[0], face.vertexs[2]}]++;
            _edgeMap[{face.vertexs[1], face.vertexs[2]}]++;
        }
        vector<Edge> ans;
        for(auto& p : _edgeMap)
            if(p.second == 1)
                ans.emplace_back(p.first);
        _edgeMap.clear();
        return ans;
    }
    void Polyhedron::RemoveVisibleFace()
    {
        _faces.erase
        (
            remove_if(_faces.begin(), _faces.end(), [](const Face& face) -> bool
            {
                return !face.used;
            }),
            _faces.end()
        );
    }
}
