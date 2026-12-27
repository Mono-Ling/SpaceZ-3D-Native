#pragma once
#include <Core/Framework/Memory/MemoryNode.h>
#include <Core/Framework/Memory/NativeAllocator.h>
#include <mutex>

namespace SpaceZ_3D::Memory
{
    class MemoryTree
    {
        NativeAllocator<MemoryNode> _allocator;
        MemoryNode* _root = nullptr;
        std::mutex _mutex;

    public:
        MemoryTree() = default;
        MemoryTree(const MemoryTree& other) = delete;
        MemoryTree(MemoryTree&& other) = delete;
        ~MemoryTree();

        MemoryTree& operator=(const MemoryTree& other) = delete;
        MemoryTree& operator=(MemoryTree&& other) = delete;

        void Clear();
        void* Alloc(std::size_t size);
        void Free(MemoryPage page);

    private:
        void InsertNode(MemoryNode* node);
        void RemoveNode(MemoryNode* node);
        void Transplant(MemoryNode* target, MemoryNode* replacement);
        void FixInsert(MemoryNode* node);
        void FixRemove(MemoryNode* node, MemoryNode* parent);

        MemoryNode* PeekNextNode(const MemoryPage& page) const;
        MemoryNode* PeekPreNode(const MemoryPage& page) const;

        MemoryNode* CreateMemoryNode(const MemoryPage& page);
        void DestroyMemoryNode(MemoryNode* node) noexcept;
    };
}
