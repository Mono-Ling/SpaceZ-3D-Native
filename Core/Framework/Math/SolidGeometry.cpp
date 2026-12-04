#include <Core/Framework/Math/SolidGeometry.h>
#include <Core/Framework/Math/Vector4.h>
using namespace std;

namespace SpaceZ_3D::Math
{
    Vector3 MulPoint(const Matrix4x4& m, const Vector3& v)
    {
        return m * Vector4(v, 1.0f);
    }
    Vector3 MulDir(const Matrix4x4& m, const Vector3& v)
    {
        return m * Vector4(v, 0.0f);
    }

    Vector3 ProjectToPlane(const Vector3& point, const Vector3& origin, const Vector3& normal)
    {
        Vector3 offset = point - origin;
        Vector3 v = offset.ProjectionVector(normal);
        return point - v;
    }
    bool Coplanar(const Vector3& a, const Vector3& b, const Vector3& c, const Vector3& d)
    {
        if(IsCollinear(a, b, c))
            return true;
        Vector3 normal = Cross(b - a, c - a).Normalized();
        return Near((d - a).ProjectionVector(normal), Vector3::zero);
    }
    bool LinePointIntersect(const Line& line, const Vector3& point)
    {
        if(Near(line.first, line.second))
            return Near(line.first, point);
        if(!IsCollinear(line.first, line.second, point))
            return false;
        Vector3 dir = line.second - line.first;
        Vector3 offset = point - line.first;
        if(Dot(dir, offset) < 0.0f)
            return false;
        return offset.SqrLength() <= dir.SqrLength();
    }
    bool PlanarIntersectPoint(const Line& a, const Line& b, Vector3& intersect)
    {
        if(!Coplanar(a.first, a.second, b.first, b.second))
            return false;

        if(Near(a.first, a.second) && Near(b.first, b.second))
            if(Near(a.first, b.first))
            {
                intersect = a.first;
                return true;
            }
            else
                return false;

        if(Near(a.first, a.second))
            if(LinePointIntersect(b, a.first))
            {
                intersect = a.first;
                return true;
            }
            else
                return false;

        if(Near(b.first, b.second))
            if(LinePointIntersect(a, b.first))
            {
                intersect = b.first;
                return true;
            }
            else
                return false;

        Vector3 Adir = a.second - a.first;
        Vector3 Bdir = b.second - b.first;
        Vector3 normal = Cross(Adir, Bdir);

        if(Near(normal, Vector3::zero))
        {
            if(!IsCollinear(a.first, a.second, b.first))
                return false;
            Vector3 dir = a.second - a.first;

            pair<float, float> offsetA
            {
                0.0f,
                dir.Length()
            };
            dir = dir.Normalized();
            pair<float, float> offsetB
            {
                Dot(b.first - a.first, dir),
                Dot(b.second - a.first, dir)
            };

            if(offsetA.first > offsetA.second)
                swap(offsetA.first, offsetA.second);
            if(offsetB.first > offsetB.second)
                swap(offsetB.first, offsetB.second);

            if(offsetA.first > offsetB.second || offsetA.second < offsetB.first)
                return false;

            Line line
            {
                Max(offsetA.first, offsetB.first) * dir + a.first,
                Min(offsetA.second, offsetB.second) * dir + a.first,
            };
            intersect = (line.first + line.second) / 2.0f;
            return true;
        }

        Vector3 offset = b.first - a.first;
        float offsetA = Dot(Cross(offset, Bdir), normal) / normal.SqrLength();
        float offsetB = Dot(Cross(offset, Adir), normal) / normal.SqrLength();

        if(offsetA < 0.0f || offsetA > 1.0f)
            return false;
        if(offsetB < 0.0f || offsetB > 1.0f)
            return false;

        intersect = Lerp(a.first, a.second, offsetA);
        return true;
    }
}
