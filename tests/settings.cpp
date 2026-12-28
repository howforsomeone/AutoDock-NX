#include "../overlay/settings.hpp"
#include <cassert>
int main(){
 Settings s;
 assert(s.load());
 for(int i=0;i<100;i++){
 s.enabled=i&1;s.notifications=i&2;
 assert(s.save());
 Settings t;
 assert(t.load() && t.enabled==s.enabled && t.notifications==s.notifications && t.logging);
 }
}
