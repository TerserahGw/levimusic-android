#include "../src/NativeCameraBasis.hpp"
#include <cassert>
#include <limits>
struct V{float x,y,z;V operator*(float s)const{return {x*s,y*s,z*s};}};
int main(){
 V f{},r{},u{};
 assert(lm_native_camera::basis(V{0,0,1},V{0,1,0},V{0,0,1},f,r,u));
 assert(r.x<-.99f&&u.y>.99f);
 assert(lm_native_camera::basis(V{0,0,1},V{1,0,0},V{0,0,1},f,r,u));
 assert(r.y>.99f&&u.x>.99f);
 assert(!lm_native_camera::basis(V{0,0,-1},V{0,1,0},V{0,0,1},f,r,u));
 assert(!lm_native_camera::basis(V{0,0,1},V{0,0,1},V{0,0,1},f,r,u));
 assert(!lm_native_camera::basis(V{0,0,0},V{0,1,0},V{0,0,1},f,r,u));
 assert(!lm_native_camera::basis(V{0,0,std::numeric_limits<float>::quiet_NaN()},V{0,1,0},V{0,0,1},f,r,u));
}
