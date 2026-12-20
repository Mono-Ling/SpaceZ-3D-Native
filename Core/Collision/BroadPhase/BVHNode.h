#pragma once
#include <Core/Collision/BroadPhase/BVHObject.h>
#include <vector>

namespace SpaceZ_3D::Collision
{
    class BVHNode
    {
    public:
        static constexpr float BOUND_EXPAND = 1.5f;

        int height = 1;
        BVHNode* left = nullptr;
        BVHNode* right = nullptr;
        BVHNode* parent = nullptr;

        LayerMask layer;
        Bound bound;
        BVHObject obj;

        BVHNode(const Bound& bound) : bound(bound) {}
        BVHNode(const BVHObject& obj)
        : layer(obj.layer), bound(obj.bound * BOUND_EXPAND), obj(obj) {}

        bool IsLeaf() const;
        void UpdateAll();
        void UpdateSelf();

        /// @brief 获取左右子树相交碰撞对（不包括左右子树自相交）
        void GetCollisionPairs(std::vector<BroadCollisionPair>& ans) const;
    };

    bool Intersect(const BVHNode* a, const BVHNode* b);
    float SurfaceAreaDelta(const BVHNode* node, const Bound& bound);
    BVHNode* GetParent(const BVHNode* node);
    BVHNode* GetGrandparent(const BVHNode* node);
    BVHNode* GetBro(const BVHNode* node);
}
