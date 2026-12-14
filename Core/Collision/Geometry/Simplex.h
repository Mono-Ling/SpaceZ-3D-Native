#pragma once
#include <Core/Framework/Math/Vector3.h>
#include <array>

namespace SpaceZ_3D::Collision
{
    struct Simplex
    {
    private:
        int _count = 0;
        std::array<Math::Vector3, 4> _points;

    public:
        inline int Count() const { return _count; }
        inline const std::array<Math::Vector3, 4>& Points() const { return _points; }
        inline void Reset() { _count = 0; }

        bool AddPoint(const Math::Vector3& point);
        bool ContainOrigin() const;
        Math::Vector3 UpdateDir();
        bool IsComplete() const;

    private:
        void SetPoints(const Math::Vector3& point);
        void SetPoints(const Math::Vector3& a, const Math::Vector3& b);
        void SetPoints(const Math::Vector3& a, const Math::Vector3& b, const Math::Vector3& c);
        Math::Vector3 GetNormal(const Math::Vector3& a, const Math::Vector3& b) const;
        Math::Vector3 GetNormal(const Math::Vector3& a, const Math::Vector3& b, const Math::Vector3& c) const;

        bool FixDegenerate();

        int GetCollinearPoints() const;
        bool FixTriangleCollinear();
        bool FixTetrahedronCollinear();
        bool FixTetrahedronCoplanar();

        bool PointContainOrigin() const;
        bool LineContainOrigin() const;
        bool TriangleContainOrigin() const;
        bool TetrahedronContainOrigin() const;

        Math::Vector3 PointUpdateDir(const Math::Vector3& point);
        Math::Vector3 LineUpdateDir(const Math::Vector3& a, const Math::Vector3& b);
        Math::Vector3 TriangleUpdateDir(const Math::Vector3& a, const Math::Vector3& b, const Math::Vector3& c);
        Math::Vector3 TetrahedronUpdateDir();
    };
}
