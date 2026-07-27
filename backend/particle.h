#pragma once

struct Particle{
    float x,y,vx,vy;
    
    bool operator==(const Particle& other) const {
        return other.x == x && other.y == y && other.vx == vx && other.vy == vy;
    }
};