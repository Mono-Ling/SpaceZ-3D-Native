# EPA Sample Loop

```cpp
    /* simplex 需严格包含原点且不接受退化（由上层处理） */
    Polyhedron polyhedron(/* simplex vertexs */);
    if(!polyhedron)
        return /* default */;
    Vector3 dir;
    float depth = 0.0f;
    for(int i = 0; i < /* max */; i++)
    {
        polyhedron.MinFaceToOriginDis(dir, depth);
        Vector3 point = /* MinkowskiDiff(dir) */;
        if(polyhedron.IsApproachBound(point))
            break;
        polyhedron.AddPoint(point);
    }
    // dir -> normal
    // depth -> depth
    // point -> (SupportA(dir) + SupportB(-dir)) / 2.0f
```
