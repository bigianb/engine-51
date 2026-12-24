#pragma once

#include "CommonMath.h"

class Quaternion;

struct Radian3
{
    Radian3()
        : pitch(0.0f)
        , yaw(0.0f)
        , roll(0.0f)
    {
    }
    Radian3(Radian p, Radian y, Radian r)
        : pitch(p)
        , yaw(y)
        , roll(r)
    {
    }

    Radian3(const Quaternion& q);

    void Set(Radian p, Radian y, Radian r)
    {
        pitch = p;
        yaw = y;
        roll = r;
    }

    void Zero()
    {
        pitch = 0.0f;
        yaw = 0.0f;
        roll = 0.0f;
    }

    Radian pitch, yaw, roll;
};
