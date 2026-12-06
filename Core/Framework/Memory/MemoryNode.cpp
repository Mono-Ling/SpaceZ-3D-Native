#include <Core/Framework/Memory/MemoryNode.h>
#include <Core/Framework/Math/Math.h>
using namespace SpaceZ_3D::Math;
using namespace std;

namespace SpaceZ_3D::Memory
{
    void MemoryNode::UpdateSelf()
    {
        maxMemorySize = Max(page.size, Max(GetMaxMemorySize(left), GetMaxMemorySize(right)));
    }
    void MemoryNode::UpdateAll()
    {
        auto curr = this;
        while (curr)
        {
            curr->UpdateSelf();
            curr = curr->parent;
        }
    }

    namespace
    {
        // 把 parentNode 上指向 oldChild 的子指针改成指向 newChild。
        void RelinkChild(MemoryNode* parentNode, MemoryNode* oldChild, MemoryNode* newChild)
        {
            if(!parentNode)
                return;
            if(parentNode->left == oldChild)
                parentNode->left = newChild;
            else if(parentNode->right == oldChild)
                parentNode->right = newChild;
        }
    }

    MemoryNode* MemoryNode::RotateLeft()
    {
        auto pivot = right;
        if(!pivot)
            return this;

        auto grand = parent;
        right = pivot->left;
        if(right)
            right->parent = this;

        pivot->left = this;
        this->parent = pivot;
        pivot->parent = grand;
        RelinkChild(grand, this, pivot);

        UpdateSelf();
        pivot->UpdateSelf();
        return pivot;
    }

    MemoryNode* MemoryNode::RotateRight()
    {
        auto pivot = left;
        if(!pivot)
            return this;

        auto grand = parent;
        left = pivot->right;
        if(left)
            left->parent = this;

        pivot->right = this;
        this->parent = pivot;
        pivot->parent = grand;
        RelinkChild(grand, this, pivot);

        UpdateSelf();
        pivot->UpdateSelf();
        return pivot;
    }

    MemoryNode* MemoryNode::RotateLeftRight()
    {
        if(!left)
            return this;
        left = left->RotateLeft();
        return RotateRight();
    }

    MemoryNode* MemoryNode::RotateRightLeft()
    {
        if(!right)
            return this;
        right = right->RotateRight();
        return RotateLeft();
    }

    size_t GetMaxMemorySize(const MemoryNode* node)
    {
        if(!node)
            return 0;
        return node->maxMemorySize;
    }
    MemoryNode* GetParent(const MemoryNode* node)
    {
        if(!node)
            return nullptr;
        return node->parent;
    }
    MemoryNode* GetGrandparent(const MemoryNode* node)
    {
        if(!node || !node->parent)
            return nullptr;
        return node->parent->parent;
    }
    MemoryNode* GetBro(const MemoryNode* node)
    {
        auto parent = GetParent(node);
        if(!parent)
            return nullptr;
        return node == parent->left ? parent->right : parent->left;
    }
    bool IsBlack(const MemoryNode* node)
    {
        if(!node)
            return true;
        return node->color == MemoryNodeColor::Black;
    }
}
