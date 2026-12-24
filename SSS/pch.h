#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <cstring>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <string>
#include <vector>
#include <dlfcn.h>
#include <sys/stat.h>
#include "SimpleGTA.h"

static unsigned char ucharIntensity(unsigned char uc, float intensity) {
 return (unsigned char)std::clamp((int)std::round((float)uc * intensity), 0, 255);
}
static int GetRandomNumber(int min, int max) {
 int n=max-min+1; int remainder=RAND_MAX%n; int x;
 do { x=rand(); } while(x>=RAND_MAX-remainder);
 return min+x%n;
}
static double distanceBetweenTwoPoints(double x,double y,double a,double b) {
 return std::sqrt(std::pow(x-a,2)+std::pow(y-b,2));
}
static double DistanceBetweenPoints(CVector p1,CVector p2) {
 double dx=p1.x-p2.x,dy=p1.y-p2.y,dz=p1.z-p2.z;
 return std::sqrt(dx*dx+dy*dy+dz*dz);
}
