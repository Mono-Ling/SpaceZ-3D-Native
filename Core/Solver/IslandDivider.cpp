#include <Core/Solver/IslandDivider.h>
#include <Core/Framework/Debug/Debug.h>
using namespace std;

namespace SpaceZ_3D::Solver
{
    vector<vector<SolvePair>> IslandDivider::IslandDivide(vector<IslandDivideReq>&& reqs)
    {
        for(auto& req : reqs)
            _set.Add(req.first, req.second);

        for(auto& req : reqs)
        {
            if(!req)
                continue;

            SolverBodyHandle root;
            if(!req.IsStatic())
            {
                auto rootA = _set.FindRoot(req.first);
                auto rootB = _set.FindRoot(req.second);
                if(rootA != rootB)
                {
                    Debug::LogError("[IslandDivider] 出现未连通解算对");
                    continue;
                }
                root = rootA;
            }
            else
                root = _set.FindRoot(req.DynamicHandle());

            auto it = _islands.find(root);
            if(it != _islands.end())
                it->second.emplace_back(move(req.solvePair));
            else
                _islands[root].emplace_back(move(req.solvePair));
        }

        vector<vector<SolvePair>> ans;
        for(auto& p : _islands)
            ans.emplace_back(move(p.second));

        _islands.clear();
        _set.Clear();

        return ans;
    }
}
