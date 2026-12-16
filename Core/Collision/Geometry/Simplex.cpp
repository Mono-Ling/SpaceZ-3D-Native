#include <Core/Collision/Geometry/Simplex.h>
#include <Core/Framework/Math/SolidGeometry.h>
#include <Core/Framework/Math/Math.h>
#include <stdexcept>
using namespace SpaceZ_3D::Math;
using namespace std;

namespace SpaceZ_3D::Collision
{
    bool Simplex::AddPoint(const Vector3& point)
    {
        if(_count >= 4)
            throw out_of_range("[Simplex] points out of range(4)");
        _points[_count++] = point;
        return !FixDegenerate();
    }
    bool Simplex::ContainOrigin() const
    {
        switch (_count)
        {
        case 1:
            return PointContainOrigin();

        case 2:
            return LineContainOrigin();

        case 3:
            return TriangleContainOrigin();

        case 4:
            return TetrahedronContainOrigin();

        default:
            throw out_of_range("[Simplex] points out of range(4)");
        }
    }
    Vector3 Simplex::UpdateDir()
    {
        switch (_count)
        {
        case 1:
            return PointUpdateDir(_points[0]);

        case 2:
            return LineUpdateDir(_points[0], _points[1]);

        case 3:
            return TriangleUpdateDir(_points[0], _points[1], _points[2]);

        case 4:
            return TetrahedronUpdateDir();

        default:
            throw out_of_range("[Simplex] points out of range(4)");
        }
    }
    bool Simplex::IsComplete() const
    {
        return _count == 4;
    }

    void Simplex::SetPoints(const Vector3& point)
    {
        _points[0] = point;
        _count = 1;
    }
    void Simplex::SetPoints(const Vector3& a, const Vector3& b)
    {
        _points[0] = a;
        _points[1] = b;
        _count = 2;
    }
    void Simplex::SetPoints(const Vector3& a, const Vector3& b, const Vector3& c)
    {
        _points[0] = a;
        _points[1] = b;
        _points[2] = c;
        _count = 3;
    }

    bool Simplex::FixTriangleCollinear()
    {
        if(_count < 3)
            return false;
        if(!IsCollinear(_points[0], _points[1], _points[2]))
            return false;
        float ABlen = (_points[1] - _points[0]).SqrLength();
        float AClen = (_points[2] - _points[0]).SqrLength();
        float BClen = (_points[2] - _points[1]).SqrLength();
        float maxLen = Max(ABlen, Max(AClen, BClen));

        if(Near(maxLen, ABlen))
            SetPoints(_points[0], _points[1]);
        else if(Near(maxLen, AClen))
            SetPoints(_points[0], _points[2]);
        else
            SetPoints(_points[1], _points[2]);
        return true;
    }
    int Simplex::GetCollinearPoints() const
    {
        if(_count <= 3)
            return -1;
        for(int i = 0; i < 4; i++)
        {
            auto& A = _points[(i + 1) % _count];
            auto& B = _points[(i + 2) % _count];
            auto& C = _points[(i + 3) % _count];
            if(IsCollinear(A, B, C))
                return i;
        }
        return -1;
    }
    bool Simplex::FixTetrahedronCollinear()
    {
        if(_count < 4)
            return false;

        int point = GetCollinearPoints();
        if(point < 0)
            return false;
        while(point >= 0)
        {
            Vector3 points[3];
            for(int i = 0, curr = 0; i < 4 && curr < 3; i++)
            {
                if(i == point)
                    continue;
                points[curr++] = _points[i];
            }
            float ABlen = (points[1] - points[0]).SqrLength();
            float AClen = (points[2] - points[0]).SqrLength();
            float BClen = (points[2] - points[1]).SqrLength();
            float maxLen = Max(ABlen, Max(AClen, BClen));
            Vector3 keep = _points[point];

            if(Near(maxLen, ABlen))
                SetPoints(points[0], points[1], keep);
            else if(Near(maxLen, AClen))
                SetPoints(points[0], points[2], keep);
            else
                SetPoints(points[1], points[2], keep);

            point = GetCollinearPoints();
        }
        return true;
    }
    bool Simplex::FixTetrahedronCoplanar()
    {
        if(_count < 4)
            return false;
        if(!Coplanar(_points[0], _points[1], _points[2], _points[3]))
            return false;

        auto& A = _points[0];
        auto& B = _points[1];
        auto& C = _points[2];
        auto& D = _points[3];
        auto center = (A + B + C) / 3.0f;

        static auto normalGetter = [](const Vector3& a, const Vector3& b, const Vector3& center)
        {
            if(Near(a, b))
                return Vector3::zero;
            auto AB = b - a;
            auto AO = center - a;
            auto perp = Cross(AB, AO);
            auto normal = Cross(perp, AB).Normalized();
            return Dot(normal, AO) > 0.0f ? normal : -normal;
        };

        auto ABn = normalGetter(A, B, center);
        auto ACn = normalGetter(A, C, center);
        // auto BCn = normalGetter(B, C, center);

        if(Dot(ABn, A - D) > 0.0f)
            SetPoints(A, B, D);
        else if(Dot(ACn, A - D) > 0.0f)
            SetPoints(A, C, D);
        else
            SetPoints(B, C, D);

        return true;
    }
    bool Simplex::FixDegenerate()
    {
        switch (_count)
        {
        case 2:
            if(!Near(_points[0], _points[1]))
                break;
            SetPoints(_points[0]);
            return true;

        case 3:
            if(!FixTriangleCollinear())
                break;
            return true;

        case 4:
            if(FixTetrahedronCollinear() || FixTetrahedronCoplanar())
                return true;
            break;
        }
        return false;
    }

    Vector3 Simplex::GetNormal(const Vector3& a, const Vector3& b) const
    {
        if(Near(a, b))
            return Vector3::zero;
        auto AB = b - a;
        auto AO = -a;
        auto perp = Cross(AB, AO);
        auto normal = Cross(perp, AB).Normalized();
        return Dot(normal, AO) > 0.0f ? normal : -normal;
    }
    Vector3 Simplex::GetNormal(const Vector3& a, const Vector3& b, const Vector3& c) const
    {
        if(IsCollinear(a, b, c))
            return Vector3::zero;
        auto normal = Cross(b - a, c - a).Normalized();
        return Dot(normal, -a) > 0.0f ? normal : -normal;
    }

    bool Simplex::PointContainOrigin() const
    {
        return Near(Vector3::zero, _points[0]);
    }
    bool Simplex::LineContainOrigin() const
    {
        if(!IsCollinear(_points[0], _points[1], Vector3::zero))
            return false;
        auto AB = _points[1] - _points[0];
        auto AO = -_points[0];
        auto dot = Dot(AO, AB);
        return dot > 0.0f && dot <= AB.SqrLength();
    }
    bool Simplex::TriangleContainOrigin() const
    {
        auto& A = _points[0];
        auto& B = _points[1];
        auto& C = _points[2];

        if(!Coplanar(A, B, C, Vector3::zero))
            return false;

        auto ABn = GetNormal(A, B);
        auto ACn = GetNormal(A, C);
        auto BCn = GetNormal(B, C);
        if(Dot(ABn, A - C) > 0.0f)
            return false;
        if(Dot(ACn, A - B) > 0.0f)
            return false;
        if(Dot(BCn, B - A) > 0.0f)
            return false;
        return true;
    }
    bool Simplex::TetrahedronContainOrigin() const
    {
        auto& A = _points[0];
        auto& B = _points[1];
        auto& C = _points[2];
        auto& D = _points[3];
        auto ABCn = GetNormal(A, B, C);
        auto ABDn = GetNormal(A, B, D);
        auto ACDn = GetNormal(A, C, D);
        auto BCDn = GetNormal(B, C, D);
        if(GreaterNear(Dot(ABCn, A - D), 0.0f))
            return false;
        if(GreaterNear(Dot(ABDn, A - C), 0.0f))
            return false;
        if(GreaterNear(Dot(ACDn, A - B), 0.0f))
            return false;
        if(GreaterNear(Dot(BCDn, B - A), 0.0f))
            return false;
        return true;
    }

    Vector3 Simplex::PointUpdateDir(const Vector3& point)
    {
        return -point;
    }
    Vector3 Simplex::LineUpdateDir(const Vector3& a, const Vector3& b)
    {
        auto AB = b - a;
        if(Dot(AB, -a) < 0.0f)
        {
            SetPoints(a);
            return PointUpdateDir(a);
        }
        if(Dot(-AB, -b) < 0.0f)
        {
            SetPoints(b);
            return PointUpdateDir(b);
        }
        SetPoints(a, b);
        return GetNormal(a, b);
    }
    Vector3 Simplex::TriangleUpdateDir(const Vector3& a, const Vector3& b, const Vector3& c)
    {
        auto A = a;
        auto B = b;
        auto C = c;
        auto ABn = GetNormal(A, B);
        auto ACn = GetNormal(A, C);
        auto BCn = GetNormal(B, C);
        if(Dot(ABn, A - C) > 0.0f)
            return LineUpdateDir(A, B);
        if(Dot(ACn, A - B) > 0.0f)
            return LineUpdateDir(A, C);
        if(Dot(BCn, B - A) > 0.0f)
            return LineUpdateDir(B, C);
        SetPoints(A, B, C);
        return GetNormal(A, B, C);
    }
    Vector3 Simplex::TetrahedronUpdateDir()
    {
        auto A = _points[0];
        auto B = _points[1];
        auto C = _points[2];
        auto D = _points[3];
        auto ABCn = GetNormal(A, B, C);
        auto ABDn = GetNormal(A, B, D);
        auto ACDn = GetNormal(A, C, D);
        auto BCDn = GetNormal(B, C, D);
        if(GreaterNear(Dot(ABCn, A - D), 0.0f))
            return TriangleUpdateDir(A, B, C);
        if(GreaterNear(Dot(ABDn, A - C), 0.0f))
            return TriangleUpdateDir(A, B, D);
        if(GreaterNear(Dot(ACDn, A - B), 0.0f))
            return TriangleUpdateDir(A, C, D);
        if(GreaterNear(Dot(BCDn, B - A), 0.0f))
            return TriangleUpdateDir(B, C, D);
        return Vector3::zero;
    }
}
