#include <Core/Solver/SolvePair.h>
#include <Core/Framework/Math/Math.h>
using namespace SpaceZ_3D::Collision;
using namespace SpaceZ_3D::Math;
using namespace std;

namespace SpaceZ_3D::Solver
{
    SolvePair::SolvePair(const vector<CollisionInfo>& infos, SolverBody* f, SolverBody* s)
    {
        if(!f || !s)
            return;
        first = f;
        second = s;
        for(auto& info : infos)
            if(info)
                _solvePoints.emplace_back(info, f, s);
        _tempList.resize(_solvePoints.size());
    }

    SolvePair::operator bool() const
    {
        return first && second && !_solvePoints.empty();
    }
    void SolvePair::SetContact(const pair<float, float>& sf, const pair<float, float>& df, const pair<float, float>& e)
    {
        staticFriction = Min(sf.first, sf.second);
        dynamicFriction = Min(df.first, df.second);
        elasticity = Clamp01(Min(e.first, e.second));
    }
    void SolvePair::Precompute()
    {
        if(!first || !second)
            return;
        for(auto& point : _solvePoints)
            point.SetTargetRelatVelocity(elasticity, first, second);
    }

    void SolvePair::ApplyNormalImpulse()
    {
        if(!first || !second)
            return;

        for(size_t i = 0; i < _solvePoints.size(); i++)
            _tempList[i] = _solvePoints[i].GetDeltaNormalImpulse(first, second);

        for(size_t i = 0; i < _solvePoints.size(); i++)
        {
            first->ApplyImpulse(-_tempList[i]);
            second->ApplyImpulse(_tempList[i]);

            first->ApplyImpulseMoment(Cross(_solvePoints[i].radiusVector.first, -_tempList[i]));
            second->ApplyImpulseMoment(Cross(_solvePoints[i].radiusVector.second, _tempList[i]));
        }
    }
    void SolvePair::ApplyTangentImpulse()
    {
        if(!first || !second)
            return;

        for(size_t i = 0; i < _solvePoints.size(); i++)
            _tempList[i] = _solvePoints[i].GetDeltaTangentImpulse(staticFriction, dynamicFriction, first, second);

        for(size_t i = 0; i < _solvePoints.size(); i++)
        {
            first->ApplyImpulse(-_tempList[i]);
            second->ApplyImpulse(_tempList[i]);

            first->ApplyImpulseMoment(Cross(_solvePoints[i].radiusVector.first, -_tempList[i]));
            second->ApplyImpulseMoment(Cross(_solvePoints[i].radiusVector.second, _tempList[i]));
        }
    }
    void SolvePair::ApplyPositionCorrection()
    {
        if(!first || !second)
            return;

        for(size_t i = 0; i < _solvePoints.size(); i++)
            _tempList[i] = _solvePoints[i].GetPositionCorrection(first, second);

        for(size_t i = 0; i < _solvePoints.size(); i++)
        {
            first->ApplyPositionImpulse(-_tempList[i]);
            second->ApplyPositionImpulse(_tempList[i]);

            first->ApplyAngleImpulse(Cross(_solvePoints[i].radiusVector.first, -_tempList[i]));
            second->ApplyAngleImpulse(Cross(_solvePoints[i].radiusVector.second, _tempList[i]));
        }
    }
}
