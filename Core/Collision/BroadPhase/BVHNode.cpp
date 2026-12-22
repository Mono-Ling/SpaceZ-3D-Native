#include <Core/Collision/BroadPhase/BVHNode.h>
#include <Core/Framework/Math/Math.h>
#include <cfloat>
#include <stack>
#include <utility>
using namespace SpaceZ_3D::Math;
using namespace std;

namespace SpaceZ_3D::Collision
{
    bool BVHNode::IsLeaf() const
    {
        return !left && !right && obj;
    }
    void BVHNode::UpdateAll()
    {
        BVHNode* curr = this;
        while(curr)
        {
            curr->UpdateSelf();
            curr = curr->parent;
        }
    }
    void BVHNode::UpdateSelf()
    {
        if(IsLeaf())
        {
            layer = obj.layer;
            return;
        }
        height = Max(left->height, right->height) + 1;
        layer = left->layer | right->layer;
        bound = left->bound + right->bound;
    }
    void BVHNode::GetCollisionPairs(vector<BroadCollisionPair>& ans) const
    {
        if(IsLeaf())
            return;
        stack<pair<BVHNode*, BVHNode*>> st;
        st.emplace(left, right);
        while(!st.empty())
        {
            auto curr = st.top();
            st.pop();
            if(!Intersect(curr.first, curr.second))
                continue;
            BVHNode& leftNode = *curr.first;
            BVHNode& rightNode = *curr.second;
            if(!leftNode.IsLeaf() || !rightNode.IsLeaf())
            {
                if(!leftNode.IsLeaf() && !rightNode.IsLeaf())
                {
                    st.emplace(leftNode.left, rightNode.left);
                    st.emplace(leftNode.right, rightNode.right);
                    st.emplace(leftNode.left, rightNode.right);
                    st.emplace(leftNode.right, rightNode.left);
                }
                else if(leftNode.IsLeaf())
                {
                    st.emplace(curr.first, rightNode.left);
                    st.emplace(curr.first, rightNode.right);
                }
                else
                {
                    st.emplace(leftNode.left, curr.second);
                    st.emplace(leftNode.right, curr.second);
                }
            }
            else
                if(Intersect(leftNode.obj, rightNode.obj))
                    ans.emplace_back(GetCollisionPair(leftNode.obj, rightNode.obj));
        }
    }

    bool Intersect(const BVHNode* a, const BVHNode* b)
    {
        if(!a || !b)
            return false;
        return Intersects(a->layer, b->layer) && Intersect(a->bound, b->bound);
    }
    float SurfaceAreaDelta(const BVHNode* node, const Bound& bound)
    {
        if(!node || !bound)
            return FLT_MAX;
        return (node->bound + bound).SurfaceArea() - node->bound.SurfaceArea();
    }
    BVHNode* GetParent(const BVHNode* node)
    {
        if(!node)
            return nullptr;
        return node->parent;
    }
    BVHNode* GetGrandparent(const BVHNode* node)
    {
        if(!node || !node->parent)
            return nullptr;
        return node->parent->parent;
    }
    BVHNode* GetBro(const BVHNode* node)
    {
        if(!node || !node->parent)
            return nullptr;
        BVHNode& parent = *node->parent;
        return node == parent.left ? parent.right : parent.left;
    }
}
