#pragma once
#include "save/journey.hpp"
#include <emscripten/emscripten.h>

namespace {
hmh::ui::Journey journal;
unsigned entry=1,available=0;
bool previewStarts=false;
void publishJourney() {
    EM_ASM({
        Module['journal']=({reached:$0,failed:$1,skip:!!$2,records:Array.from(HEAPU32.subarray($3>>2,($3>>2)+$4))});
    }, journal.reached,journal.failed,int(journal.skip),journal.records.data(),journal.records.size());
}
}
extern "C" {
EMSCRIPTEN_KEEPALIVE void loadJourney(unsigned last,int review) {
    available=std::min(last,hmh::run::Race::stages);
    previewStarts=review!=0;
    // Read only scalar progress. Older channels may have fewer stages.
    journal={};
    EM_ASM({
        const p=Module['journal'];
        if(!p) return;
        const integer=(v,limit)=>Number.isSafeInteger(v) && v>=0 && v<=limit;
        if(integer(p.reached,$3) && p.reached) HEAPU32[$0>>2]=p.reached;
        if(integer(p.failed,$3)) HEAPU32[$1>>2]=p.failed;
        if(Array.isArray(p.records)) for(let i=0;i<$3;i++)
            if(integer(p.records[i],0xffffffff)) HEAPU32[($2>>2)+i]=p.records[i];
    }, &journal.reached,&journal.failed,journal.records.data(),journal.records.size());
    journal.skip=EM_ASM_INT({ return Module['journal']?.skip===true ? 1 : 0; })!=0;
    publishJourney();
}
EMSCRIPTEN_KEEPALIVE int selectEntry(unsigned place,int practice) {
    if (!practice && place>hmh::run::Race::places) return 0;
    if (practice ? place!=journal.failed || !journal.canPractice(available,previewStarts) :
        !journal.open(place,available,previewStarts)) return 0;
    entry=place;
    return 1;
}
EMSCRIPTEN_KEEPALIVE void skipVictory(int enabled) {
    journal.skip=enabled!=0;
    publishJourney();
}
}
