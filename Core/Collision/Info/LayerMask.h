#pragma once

namespace SpaceZ_3D::Collision
{
    struct LayerMask
    {
        unsigned long long layer = 0;

        LayerMask() = default;
        explicit LayerMask(unsigned long long layer) : layer(layer) {}

        inline bool Contains(const LayerMask& other) const
        {
            return (other.layer & layer) == other.layer;
        }
        inline bool Intersect(const LayerMask& other) const
        {
            return (other.layer & layer) != 0;
        }

        static const LayerMask null;
        static const LayerMask all;
    };

    inline const LayerMask LayerMask::null{0};
    inline const LayerMask LayerMask::all{~static_cast<unsigned long long>(0)};

    inline bool operator==(const LayerMask& a, const LayerMask& b)
    {
        return a.layer == b.layer;
    }
    inline LayerMask operator|(const LayerMask& a, const LayerMask& b)
    {
        return LayerMask(a.layer | b.layer);
    }
    inline bool Intersects(const LayerMask& a, const LayerMask& b)
    {
        return a.Intersect(b);
    }
}
