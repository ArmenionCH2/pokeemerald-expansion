/* Explicit debugger-controlled native fixture support. Never called by normal
 * real-key tours. Run an existing Thumb game function in the disposable ROM
 * through mGBA's CPU stepping API, then restore the interrupted registers.
 * This changes test timing and the called function's legitimate game state;
 * it does not edit ROM instructions, actor identities, relationships or saves.
 */
static const char *const fixtureRegNames[16]={
    "r0","r1","r2","r3","r4","r5","r6","r7",
    "r8","r9","r10","r11","r12","sp","lr","pc"
};
static uint32_t fixtureReadReg(const char *name)
{
    uint32_t value=0;
    assert(core->readRegister(core,name,&value));
    return value;
}
static void fixtureWriteReg(const char *name,uint32_t value)
{
    assert(core->writeRegister(core,name,&value));
}
#include <mgba/core/timing.h>
static uint64_t fixtureLastCycles;
static uint32_t fixtureCall(const char *name,const uint32_t *args,unsigned count)
{
    assert(count<=8 && (!count || args));
    uint32_t pc,cpsr,original[16];
    // runFrame can stop in an IRQ or BIOS dispatch. Enter only after the
    // normal game has returned to its ROM in unbanked System mode.
    unsigned tries=0;
    do
    {
        pc=fixtureReadReg("pc");cpsr=fixtureReadReg("cpsr");
        if(pc>=0x08000000u && pc<0x0a000000u && (cpsr&0x3f)==0x3f)break;
        core->step(core);
    } while(++tries<100000);
    assert(tries<100000);
    for(unsigned i=0;i<16;i++)original[i]=fixtureReadReg(fixtureRegNames[i]);
    assert(original[15]==pc && original[13]>=0x03000100u && original[13]<=0x03007f00u);
    uint32_t resume=pc-((cpsr&0x20)?2u:4u);
    uint32_t stack=(original[13]-(count>6?16:8))&~7u;
    uint32_t entry=symbol(name);
    assert(entry>=0x08000000u && entry<0x0a000000u);
    // All selected game functions are Thumb. IRQs are masked for this
    // bounded call so the debugger cannot interrupt an active game stack.
    fixtureWriteReg("cpsr",cpsr|0xa0u);
    for(unsigned i=0;i<4;i++)fixtureWriteReg(fixtureRegNames[i],i<count?args[i]:0);
    fixtureWriteReg("sp",stack);
    for(unsigned i=4;i<count;i++)core->busWrite32(core,stack+4*(i-4),args[i]);
    fixtureWriteReg("lr",resume|((cpsr&0x20)?1u:0u));
    fixtureWriteReg("pc",entry|1u);
    uint64_t timeStart=mTimingGlobalTime(core->timing);
    for(tries=0;tries<120000;tries++)
    {
        if(fixtureReadReg("pc")==pc && (fixtureReadReg("cpsr")&0x20)==(cpsr&0x20))break;
        core->step(core);
    }
    fixtureLastCycles=mTimingGlobalTime(core->timing)-timeStart;
    if(tries==120000)fprintf(stderr,"Native fixture call did not return: %s pc=%08x\n",name,fixtureReadReg("pc"));
    assert(tries<120000 && fixtureReadReg("sp")==stack);
    uint32_t result=fixtureReadReg("r0");
    for(unsigned i=0;i<15;i++)fixtureWriteReg(fixtureRegNames[i],original[i]);
    fixtureWriteReg("cpsr",cpsr);
    fixtureWriteReg("pc",resume|((cpsr&0x20)?1u:0u));
    assert(fixtureReadReg("pc")==pc && fixtureReadReg("cpsr")==cpsr);
    return result;
}
static uint32_t fixtureObject(unsigned slot)
{
    assert(slot<3 && core->busRead8(core,rosterAddr+28*slot+25)==2);
    unsigned objectId=core->busRead8(core,rosterAddr+28*slot+20);
    assert(objectId<16);
    (void)actors(); // validate exact live native graphics and ownership.
    return objectsAddr+0x24u*objectId;
}
static bool fixtureInMovementRange(unsigned slot,int x,int y)
{
    uint32_t a=fixtureObject(slot);
    int ix=(int16_t)core->busRead16(core,a+0x0c),iy=(int16_t)core->busRead16(core,a+0x0e);
    unsigned range=core->busRead8(core,a+0x19),rx=range&15,ry=range>>4;
    return (!rx||abs(x-ix)<=(int)rx) && (!ry||abs(y-iy)<=(int)ry);
}
static void fixtureRelocate(unsigned slot,int x,int y,unsigned face)
{
    uint32_t a=fixtureObject(slot);
    assert(!(core->busRead8(core,a)&0x42) && !(core->busRead8(core,a+1)&1));
    assert(face>=1 && face<=4 && x>=0 && y>=0);
    const uint32_t location[]={a,x,y};
    fixtureCall("MoveObjectEventToMapCoords",location,3);
    fixtureCall("ObjectEventUpdateElevation",(const uint32_t[]){a,spritesAddr+0x44u*core->busRead8(core,a+0x23)},2);
    fixtureCall("ObjectEventTurn",(const uint32_t[]){a,face},2);
    assert(core->busRead16(core,a+0x10)==(unsigned)x && core->busRead16(core,a+0x12)==(unsigned)y);
    assert((core->busRead8(core,a+0x18)&15)==face);
}
