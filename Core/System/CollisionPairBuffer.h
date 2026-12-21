#pragma once
#include <Core/Collision/Info/CollisionPair.h>
#include <Core/Collision/Info/CollisionObj.h>
#include <unordered_map>
#include <vector>
#include <functional>

namespace SpaceZ_3D
{
    class CollisionPairBuffer
    {
        std::unordered_map<Collision::CollisionObj, bool> _visibleMap;

        std::unordered_map<Collision::CollisionObj, std::vector<Collision::CollisionInfo>> _enterMap;
        std::unordered_map<Collision::CollisionObj, std::vector<Collision::CollisionInfo>> _stayMap;
        std::vector<Collision::CollisionObj> _exitList;

    public:
        void ResetVisible();
        void CopyPair(const Collision::CollisionPair& p);
        void MovePair(Collision::CollisionPair&& p);
        void DiffExitPairs();

        std::size_t EnterPairsCount() const;
        std::size_t StayPairsCount() const;
        std::size_t ExitPairsCount() const;
        void ForeachEnterPairs(const std::function<void(const Collision::CollisionObj&, const std::vector<Collision::CollisionInfo>&)>& func) const;
        void ForeachStayPairs(const std::function<void(const Collision::CollisionObj&, const std::vector<Collision::CollisionInfo>&)>& func) const;
        void ForeachExitPairs(const std::function<void(const Collision::CollisionObj&)>& func) const;
    };
}
