#pragma once
#include <Core/Framework/Math/Vector3.h>
#include <vector>
#include <array>
#include <unordered_map>

namespace SpaceZ_3D::Collision
{
    struct Polyhedron
    {
    private:
        struct Face
        {
            bool used;
            float distance;
            Math::Vector3 normal;
            int vertexs[3];

            Face(int a, int b, int c, const std::vector<Math::Vector3>& points);

            bool IsVisible(const Math::Vector3&, const std::vector<Math::Vector3>& points);
        };

        using Edge = std::pair<int, int>;

        struct EdgeHash
        {
            std::size_t operator()(const Edge& edge) const;
        };
        struct EdgeEqual
        {
            bool operator()(const Edge& a, const Edge& b) const;
        };


        std::vector<Math::Vector3> _points;
        std::vector<Face> _faces;

        std::unordered_map<Edge, int, EdgeHash, EdgeEqual> _edgeMap;

    public:
        Polyhedron(const std::array<Math::Vector3, 4>& points);

        explicit operator bool() const;
        void MinFaceToOriginDis(Math::Vector3& normal, float& dis) const;
        bool IsApproachBound(const Math::Vector3& point) const;
        void AddPoint(const Math::Vector3& point);

    private:
        int GetMinFaceToOriginDisIndex() const;
        void SignVisibleFace(const Math::Vector3& newPoint);
        std::vector<Edge> VisibleBound();
        void RemoveVisibleFace();
    };
}
