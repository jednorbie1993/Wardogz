#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "save.h"
#include "rpg.h"
#include "menu_shortcuts.h"
#include "stat.h"
#include "battle.h"
#include "arena/arena.h"
extern int arenaBattle(Dog *,char);
static unsigned char original[13240];
static GameData g;
static void writeBytes(const void *p,size_t n) { FILE *f=fopen("save.dat","wb"); assert(f); assert(fwrite(p,1,n,f)==n); assert(!fclose(f)); }
static void checkOriginal(void) { FILE *f=fopen("save.dat.legacy.bak","rb"); unsigned char b[13240]; assert(f); assert(fread(b,1,sizeof b,f)==sizeof b); assert(fgetc(f)==EOF); fclose(f); assert(!memcmp(b,original,sizeof b)); }
static void baseline(void) {
    memset(&g,0,sizeof g); strcpy(g.player.name,"Test Dog"); strcpy(g.player.trainerName,"Tester");
    g.player.maxHP=g.player.hp=500; g.player.attack=g.player.defense=g.player.speed=100;
    g.player.accuracy=g.player.intelligence=100; g.player.maxFatigue=g.player.fatigue=300;
    g.player.arenaRank='F'; g.player.arenaRequiredWins=3; g.player.maxSkillSlots=4; g.player.maxRest=3;
    g.player.skillCount=1; g.player.skills[0]=(Skill){"Attack",40,0,SKILL_DAMAGE,100,SKILL_ATTACK,0,0,0};
    for(int i=0;i<8;i++) g.player.equipped[i]=-1;
    g.player.equipped[0]=0;
    rpgInit(); rpgBind(&g.player); initMenuShortcuts(&g);
}
static void scriptedInput(void) {
    FILE *f=fopen("input.txt","w"); assert(f);
    for(int i=0;i<5000;i++) fputs("1\n",f);
    fclose(f);
    assert(freopen("input.txt","r",stdin));
}
int main(int argc,char **argv) {
    FILE *f;
    if(argc==2) {
        f=fopen(argv[1],"rb"); assert(f);
        assert(fread(original,1,sizeof original,f)==sizeof original); assert(fgetc(f)==EOF); fclose(f);
    } else {
        baseline(); const int cleared[14]={3,3,3,3,3,2,4,4,2,4,4,3,2,4};
        memcpy(g.progress,cleared,sizeof cleared); memcpy(original,&g,sizeof original);
    }
    writeBytes(original,sizeof original);
    assert(loadGame(&g)==1); assert(!memcmp(&g,original,sizeof g));
    RpgState pending=rpg; assert(pending.pending==((1u<<14)-1));
    assert(saveGame(&g)); checkOriginal();
    assert(loadGame(&g)==1); assert(!memcmp(&g,original,sizeof g)); assert(!memcmp(&rpg,&pending,sizeof rpg));
    assert(rpgClaim()==14); assert(rpgClaim()==0); assert(!memcmp(&g,original,sizeof g));
    assert(saveGame(&g)); assert(loadGame(&g)==1); assert(rpgClaim()==0); assert(!memcmp(&g,original,sizeof g)); checkOriginal();
    uint32_t coins=rpg.coins; rpgReward(&g.player,0,2,0); assert(rpg.coins==coins+24+rpgGear[12].price/2);
    /* Sold rewards must not become claimable again. */
    assert(rpgSell(12,0)); assert(rpgClaim()==0); assert(saveGame(&g)); assert(loadGame(&g)==1); assert(rpgClaim()==0 && !rpg.owned[12]);
    /* Failed reads are transactional; truncated, unknown and corrupt data never replace state. */
    GameData keep=g; RpgState keepRpg=rpg;
    f=fopen("save.dat","rb"); unsigned char extended[14000]; size_t len=fread(extended,1,sizeof extended,f); fclose(f);
    size_t cuts[]={0,1,100,13239,13241,13248,13260,len-1};
    for(size_t i=0;i<sizeof cuts/sizeof cuts[0];i++) {
        writeBytes(extended,cuts[i]); assert(loadGame(&g)==-1); assert(!memcmp(&g,&keep,sizeof g)); assert(!memcmp(&rpg,&keepRpg,sizeof rpg)); assert(!saveGame(&g));
    }
    scriptedInput(); initMenuShortcuts(&g); assert(handleMenuShortcut("l"));
    assert(!memcmp(&g,&keep,sizeof g) && !memcmp(&rpg,&keepRpg,sizeof rpg));
    extended[13248]=99; writeBytes(extended,len); assert(loadGame(&g)==-1); extended[13248]=1;
    extended[len-1]^=1; writeBytes(extended,len); assert(loadGame(&g)==-1); extended[len-1]^=1;
    writeBytes(extended,len); assert(loadGame(&g)==1);
    /* All past bosses, final campaign flag, no duplicates after save/reload. */
    baseline(); int max[21]={3,3,3,3,3,2,4,4,2,4,4,3,2,4,4,3,4,4,4,4,1}; memcpy(g.progress,max,sizeof max);
    g.player.defeatedGrimfang=g.player.defeatedDiremaw=g.player.defeatedBlackclaw=g.player.defeatedOmega=g.player.defeatedGrimfangX=1;
    GameData before=g; rpgMigrate(&g.player,g.progress); assert(rpgClaim()==26); assert(!memcmp(&g,&before,sizeof g));
    assert(saveGame(&g)); assert(loadGame(&g)==1); assert(!rpgClaim());
    baseline(); g.player.campaignCompleted=1; rpgMigrate(&g.player,g.progress); assert(rpg.pending==(1u<<20));
    baseline(); assert(rpgClaim()==0); rpg.coins=10000;
    assert(rpgBuy(&g.player,0,0)); assert(!rpgBuy(&g.player,0,0)); assert(!rpgBuy(&g.player,6,0));
    assert(rpgEquip(0)); assert(!rpgSell(0,0));
    rpg.xp=10000; g.player.arenaRank='Z'; assert(rpgBuy(&g.player,6,0)); assert(rpgBuy(&g.player,8,0)); assert(rpgBuy(&g.player,9,0));
    assert(rpgEquip(6)); assert(rpgEquip(8)); assert(rpgEquip(9)); assert(rpgSelect(8,9)); assert(!rpgSelect(8,8));
    assert(rpg.worn[0]==6 && rpg.worn[2]==8 && rpg.worn[3]==9); assert(rpgValidate(&rpg));
    int atk=g.player.attack,def=g.player.defense,spd=g.player.speed; uint32_t xp=rpg.xp;
    rpgReward(&g.player,-1,-1,'Z'); assert(rpg.xp==xp+180 && g.player.attack==atk && g.player.defense==def);
    assert(rpgBuy(&g.player,0,1)); assert(!rpgUseItem(&g.player,0)); g.player.hp-=100; assert(rpgUseItem(&g.player,0)); assert(g.player.hp==480);
    assert(rpgBuy(&g.player,1,1)); g.player.fatigue=0; assert(rpgUseItem(&g.player,1)); assert(g.player.fatigue==60);
    for(int i=3;i<6;i++) { assert(rpgBuy(&g.player,i,1)); assert(!rpgUseItem(&g.player,i)); }
    rpgBegin(&g.player); assert(g.player.defense==def+15 && g.player.speed==spd+12);
    for(int i=3;i<6;i++) { assert(rpgUseItem(&g.player,i)); rpg.items[i]=1; assert(!rpgUseItem(&g.player,i)); }
    assert(!saveGame(&g)); rpgEnd(&g.player); assert(g.player.attack==atk && g.player.defense==def && g.player.speed==spd);
    rpgBegin(&g.player); assert(rpgUseItem(&g.player,3)); rpgEnd(&g.player); assert(g.player.attack==atk);
    assert(rpgEquip(2)==0); rpg.owned[2]=1; assert(rpgEquip(2)); assert(rpgGrowth(&g.player)==1);
    /* Identical RNG: growth gear adds exactly one to the same three chosen gains. */
    Dog with=g.player; srand(4); applyBattleStatGain(&g.player); Dog without=with;
    srand(4); applyBattleStatGain(&without); int delta=(g.player.attack-without.attack)+(g.player.defense-without.defense)+(g.player.speed-without.speed)+(g.player.maxHP-without.maxHP)+(g.player.accuracy-without.accuracy)+(g.player.intelligence-without.intelligence); assert(delta==3);
    /* Status effects and automatic skills run against the actual shared useSkill. */
    baseline(); rpg.xp=10000; rpg.owned[6]=rpg.owned[8]=rpg.owned[9]=rpg.owned[10]=1;
    const int effectGear[4]={8,10,6,9};
    for(int effect=0;effect<4;effect++) {
        for(int j=0;j<6;j++) rpg.worn[j]=-1;
        assert(rpgEquip(effectGear[effect])); rpgBegin(&g.player);
        Dog target=g.player; target.maxHP=target.hp=10000;
        srand(10); for(int hit=0;hit<100;hit++) rpgOnHit(&g.player,&target);
        int oldHp=target.hp, skipped=rpgEnemyTurn(&target);
        if(effect<2) assert(target.hp<oldHp);
        if(effect==2) assert(skipped);
        if(effect==3) { int any=skipped; for(int k=0;k<100;k++) { rpgOnHit(&g.player,&target); any |= rpgEnemyTurn(&target); } assert(any); }
        rpgEnd(&g.player);
    }
    assert(rpgEquip(6)); assert(rpgEquip(8)); assert(rpgEquip(9)); assert(rpgSelect(8,9));
    int skillCount=g.player.skillCount, slots=g.player.maxSkillSlots;
    int equipped[8]; memcpy(equipped,g.player.equipped,sizeof equipped);
    rpgBegin(&g.player); Dog target=g.player; target.hp=target.maxHP=10000;
    g.player.fatigue=0; assert(!rpgUseSkill(&g.player,&target,9));
    g.player.fatigue=100; assert(rpgUseSkill(&g.player,&target,9)); assert(g.player.fatigue==82);
    assert(rpgUseSkill(&g.player,&target,10)); assert(g.player.fatigue==64);
    assert(g.player.skillCount==skillCount && g.player.maxSkillSlots==slots && !memcmp(equipped,g.player.equipped,sizeof equipped));
    rpgEnd(&g.player);
    /* Surrender and defeat restore gear and consumed serum stats, and give no rewards. */
    for(int mode=0;mode<2;mode++) {
        baseline(); rpg.owned[0]=1; assert(rpgEquip(0)); rpg.items[3]=1;
        FILE *input=fopen("input.txt","w"); assert(input); fputs(mode?"\n5\n4\n":"\n\n5\n4\n",input); for(int k=0;k<50;k++) fputs("4\n",input); fclose(input); assert(freopen("input.txt","r",stdin));
        int result=mode?arenaBattle(&g.player,'F'):battleWithEnemyIndex(&g.player,0,g.progress,0);
        assert(result==2 && g.player.attack==100 && g.player.defense==100 && g.player.speed==100);
        assert(!rpg.items[3] && !rpg.xp && !rpg.coins && !rpgInBattle());
        baseline(); rpg.owned[0]=1; assert(rpgEquip(0)); g.player.hp=1; g.player.defense=0;
        input=fopen("input.txt","w"); assert(input); for(int i=0;i<1000;i++) fputs("2\n",input); fclose(input); assert(freopen("input.txt","r",stdin));
        srand(15); result=mode?arenaBattle(&g.player,'Z'):battleWithEnemyIndex(&g.player,20,g.progress,0);
        assert(result==0 && g.player.attack==100 && g.player.defense==0 && g.player.speed==100);
        assert(!rpg.xp && !rpg.coins && !rpgInBattle());
    }
    /* Real Campaign + Arena loops execute with the original battle/skill/enemy code. */
    baseline(); g.player.attack=999; g.player.accuracy=999; g.player.defense=999; g.player.speed=999; g.player.maxHP=g.player.hp=999;
    animationOn=textDelayOn=0; scriptedInput(); srand(2); assert(battleWithEnemyIndex(&g.player,0,g.progress,2)==1);
    assert(g.progress[0]==1 && rpg.xp==40 && rpg.owned[12] && !rpgInBattle());
    g.player.hp=999; scriptedInput(); srand(3); assert(arenaBattle(&g.player,'F')==1); assert(g.player.arenaWins==1 && rpg.xp==60 && !rpgInBattle());
    g.restCount=3; assert(handleMenuShortcut("h")); assert(g.restCount==0); assert(consumeHomeRequest());
    assert(saveGame(&g)); assert(loadGame(&g)==1 && g.restCount==0); checkOriginal();
    puts("PASS: legacy migration, roundtrips, claims, corrupt saves, equipment, store, food/serums, growth, real Campaign/Arena victories, Home reset.");
    return 0;
}
