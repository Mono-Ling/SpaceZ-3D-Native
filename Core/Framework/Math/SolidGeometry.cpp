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

    Matrix4x4 TranslateMatrix(const Vector3& pos)
    {
        Matrix4x4 m;
        m.value[3][0] = pos.x;
        m.value[3][1] = pos.y;
        m.value[3][2] = pos.z;
        return m;
    }
    Matrix4x4 RotateMatrix(const Quaternion& rot)
    {
        return rot.ToMatrix();
    }
    Matrix4x4 ScaleMatrix(const Vector3& scale)
    {
        Matrix4x4 m;
        m.value[0][0] = scale.x;
        m.value[1][1] = scale.y;
        m.value[2][2] = scale.z;
        return m;
    }
    Matrix4x4 TRS(const Vector3& pos, const Quaternion& rot, const Vector3& scale)
    {
        auto T = TranslateMatrix(pos);
        auto R = RotateMatrix(rot);
        auto S = ScaleMatrix(scale);
        return T * R * S;
    }
    Matrix4x4 InverseTRS(const Vector3& pos, const Quaternion& rot, const Vector3& scale)
    {
        auto T = TranslateMatrix(-pos);
        auto R = RotateMatrix(rot);
        R.TransposeSelf();
        Vector3 s
        {
            1.0f / Max(scale.x, Epsilon),
            1.0f / Max(scale.y, Epsilon),
            1.0f / Max(scale.z, Epsilon),
        };
        auto S = ScaleMatrix(s);
        return S * R * T;
    }
    Matrix4x4 TR(const Vector3& pos, const Quaternion& rot)
    {
        auto T = TranslateMatrix(pos);
        auto R = RotateMatrix(rot);
        return T * R;
    }
    Matrix4x4 InverseTR(const Vector3& pos, const Quaternion& rot)
    {
        auto T = TranslateMatrix(-pos);
        auto R = RotateMatrix(rot);
        R.TransposeSelf();
        return R * T;
    }

    Vector3 DecomposeTranslation(const Matrix4x4& m)
    {
        return Vector3(m.value[3][0], m.value[3][1], m.value[3][2]);
    }
    Quaternion DecomposeRotation(const Matrix4x4& m)
    {
        return Quaternion(m);
    }
    Vector3 DecomposeScale(const Matrix4x4& m)
    {
        Vector3 c0(m.value[0][0], m.value[0][1], m.value[0][2]);
        Vector3 c1(m.value[1][0], m.value[1][1], m.value[1][2]);
        Vector3 c2(m.value[2][0], m.value[2][1], m.value[2][2]);
        return Vector3(c0.Length(), c1.Length(), c2.Length());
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
    pair<bool, Vector3> PlanarIntersectPoint(const Line& a, const Line& b, bool limited)
    {
        if(!Coplanar(a.first, a.second, b.first, b.second))
            return {false, Vector3::zero};

        if(Near(a.first, a.second) && Near(b.first, b.second))
            if(Near(a.first, b.first))
                return {true, a.first};
            else
                return {false, Vector3::zero};

        if(Near(a.first, a.second))
            if(LinePointIntersect(b, a.first))
                return {true, a.first};
            else
                return {false, Vector3::zero};

        if(Near(b.first, b.second))
            if(LinePointIntersect(a, b.first))
                return {true, b.first};
            else
                return {false, Vector3::zero};

        Vector3 Adir = a.second - a.first;
        Vector3 Bdir = b.second - b.first;
        Vector3 normal = Cross(Adir, Bdir);

        if(Near(normal, Vector3::zero))
            return {false, Vector3::zero};

        Vector3 offset = b.first - a.first;
        float offsetA = Dot(Cross(offset, Bdir), normal) / normal.SqrLength();
        float offsetB = Dot(Cross(offset, Adir), normal) / normal.SqrLength();

        if(limited)
        {
            if(offsetA < 0.0f || offsetA > 1.0f)
                return {false, Vector3::zero};
            if(offsetB < 0.0f || offsetB > 1.0f)
                return {false, Vector3::zero};
        }

        return {true, Lerp(a.first, a.second, offsetA)};
    }
    pair<bool, Line> ClipSegment(const Line& a, const Line& b)
    {
        if(!Coplanar(a.first, a.second, b.first, b.second))
            return {false, {}};

        if(Near(a.first, a.second) && Near(b.first, b.second))
            if(Near(a.first, b.first))
                return {true, {a.first, a.first}};
            else
                return {false, {}};

        if(Near(a.first, a.second))
            if(LinePointIntersect(b, a.first))
                return {true, {a.first, a.first}};
            else
                return {false, {}};

        if(Near(b.first, b.second))
            if(LinePointIntersect(a, b.first))
                return {true, {b.first, b.first}};
            else
                return {false, {}};

        Vector3 Adir = a.second - a.first;
        Vector3 Bdir = b.second - b.first;
        if(!Near(Cross(Adir, Bdir), Vector3::zero))
            return {false, {}};

        if(!IsCollinear(a.first, a.second, b.first))
            return {false, {}};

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
            return {false, {}};

        Line line
        {
            Max(offsetA.first, offsetB.first) * dir + a.first,
            Min(offsetA.second, offsetB.second) * dir + a.first,
        };
        return {true, line};
    }
}
