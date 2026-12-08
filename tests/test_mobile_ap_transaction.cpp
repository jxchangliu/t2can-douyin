#include <cassert>
#include <string>
using String=std::string;
static String wifiApActiveSsid="test-ap",wifiApActivePassword="previous-key",stored="previous-key";
static bool persist=true,rollback=true;static unsigned starts=0,writes=0,stops=0;
struct {void softAPdisconnect(bool){++stops;}} WiFi;
static bool wifiApConfigValid(const String&s,const String&p){return !s.empty() && p.size()>=8 && p.size()<=63;}
static bool wifiApActivate(const String&s,const String&p){++starts;if(p=="failed-start"||(!rollback&&p==stored))return false;wifiApActiveSsid=s;wifiApActivePassword=p;return true;}
static bool wifiApPersistConfig(const String&,const String&p){++writes;if(!persist)return false;stored=p;return true;}
#include "mobile_ap_transaction.h"
int main(){const String ap=wifiApActiveSsid; assert(!wifiApChange(ap,"short") && !starts && !writes);
 assert(wifiApChange(ap,stored)&&!starts&&!writes);
 assert(wifiApChange(ap,"working-password") && stored=="working-password" && starts==1&&writes==1);
 assert(!wifiApChange(ap,"failed-start")&&stored==wifiApActivePassword && starts==3&&writes==1);
 persist=false;assert(!wifiApChange(ap,"unpersisted-pw")&&wifiApActivePassword==stored&&stored=="working-password");
 rollback=false;assert(!wifiApChange(ap,"another-test")&&stops==1&&wifiApActiveSsid.empty()&&stored=="working-password");}
