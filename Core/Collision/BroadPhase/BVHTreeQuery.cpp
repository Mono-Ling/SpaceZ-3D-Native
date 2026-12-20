#include <Core/Collision/BroadPhase/BVHTree.h>
#include <stack>
using namespace std;

namespace SpaceZ_3D::Collision
{
    void BVHTree::CollisionPairs(vector<BroadCollisionPair>& ans) const
    {
        ans.clear();
        if(!_root)
            return;
        stack<BVHNode*> st;
        st.emplace(_root);
        while(!st.empty())
        {
            BVHNode* node = st.top();
            st.pop();
            if(!node || node->IsLeaf())
                continue;
            node->GetCollisionPairs(ans);
            if(node->right)
                st.emplace(node->right);
            if(node->left)
                st.emplace(node->left);
        }
    }
    vector<BroadCollisionPair> BVHTree::CollisionPairs() const
    {
        vector<BroadCollisionPair> ans;
        CollisionPairs(ans);
        return ans;
    }
    vector<pair<ColliderHandle, RigidbodyHandle>> BVHTree::Overlap(const function<bool(const Bound&, const LayerMask&)>& func) const
    {
        vector<pair<ColliderHandle, RigidbodyHandle>> ans;
        if(!_root || !func)
            return ans;
        stack<BVHNode*> st;
        st.emplace(_root);
        while(!st.empty())
        {
            BVHNode* curr = st.top();
            st.pop();

            if(!curr || !func(curr->bound, curr->layer))
                continue;

            if(!curr->IsLeaf())
            {
                st.emplace(curr->right);
                st.emplace(curr->left);
            }
            else
                if(curr->obj && func(curr->obj.bound, curr->obj.layer))
                    ans.emplace_back(curr->obj.collider, curr->obj.body);
        }
        return ans;
    }
    vector<pair<ColliderHandle, RigidbodyHandle>> BVHTree::BoundOverlap(const Bound& bound, const LayerMask& layer) const
    {
        return Overlap([&](const Bound& b, const LayerMask& l) -> bool
        {
            return Intersects(l, layer) && Intersect(b, bound);
        });
    }
}
