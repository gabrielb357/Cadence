#pragma once
#include <arc/ArcDPS.h>
namespace bridge {
constexpr char local[]="EV_ARCDPS_COMBATEVENT_LOCAL_RAW";
constexpr char join[]="EV_ARCDPS_SELF_JOIN", leave[]="EV_ARCDPS_SELF_LEAVE";
struct Identity {char names[128];uintptr_t agent,instance;uint32_t added,target,self;};
struct Payload {
 ArcDPS::CombatEvent* ev;
 ArcDPS::AgentShort *src,*dst;
 char* skill;
 uint64_t id,revision;
};
static_assert(sizeof(Payload)==48 && sizeof(ArcDPS::CombatEvent)==64);
}
