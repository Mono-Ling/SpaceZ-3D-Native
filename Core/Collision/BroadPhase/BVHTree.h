#pragma once
#include <Core/Collision/BroadPhase/BVHNode.h>
#include <Core/Collision/Info/BroadCollisionPair.h>
#include <unordered_map>
#include <vector>
#include <utility>
#include <functional>

namespace SpaceZ_3D::Collision
{
    class BVHTree
    {
        static constexpr float HEIGHT_WEIGHT = 0.05f;

        BVHNode* _root = nullptr;
        std::unordered_map<ColliderHandle, BVHNode*> _leafMap;

    public:
        BVHTree() = default;
        BVHTree(const BVHTree&) = delete;
        BVHTree(BVHTree&&) = delete;
        ~BVHTree();

        BVHTree& operator=(const BVHTree&) = delete;
        BVHTree& operator=(BVHTree&&) = delete;

        void Clear();
        bool Insert(const ColliderHandle& handle, const RigidbodyHandle& body, const LayerMask& layer, const Bound& bound);
        bool Remove(const ColliderHandle& handle);
        bool Update(const ColliderHandle& handle, const RigidbodyHandle& body, const LayerMask& layer, const Bound& bound);

        void CollisionPairs(std::vector<BroadCollisionPair>& ans) const;
        std::vector<BroadCollisionPair> CollisionPairs() const;
        std::vector<std::pair<ColliderHandle, RigidbodyHandle>> Overlap(const std::function<bool(const Bound&, const LayerMask&)>&) const;
        std::vector<std::pair<ColliderHandle, RigidbodyHandle>> BoundOverlap(const Bound& bound, const LayerMask& layer) const;

    private:
        BVHNode* TryGet(const ColliderHandle& handle) const;
        void InsertLeafNode(BVHNode* node);
        void RemoveLeafNode(BVHNode* node);

        BVHNode* MergeNode(BVHNode* before, BVHNode* after);
        BVHNode* GetBestBro(const Bound& bound) const;
    };
}
