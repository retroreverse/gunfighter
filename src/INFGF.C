#ifdef GCWINNT
/* INFGF.C: GunFighter ("Brawl!"), a game for the Worldgroup NT teleconference (INFGF.DLL).
 * The comment above each function is its address in the DLL, without the image base. */
#else
/* INFGF.C: GunFighter ("Brawl!"), a game for the Worldgroup 3 teleconference (INFGF.DLL).
 * The comment above each function is its segment:offset in the DLL. */
#endif
#include "gcomm.h"
#include "majorbbs.h"
#include "gcspsrv.h"
#include "gme.h"
#include "infgfmsg.h"
#include "infgf.h"

ItemType item_types[ITEM_KINDS] = {
/*   code          name                       draw hol grab load cap  light med heavy hit wgt brk  pct max */
    {"COLT45",     "Colt 45",                  2,  1,  3,  3,  6,  1, 3, 4,  2, 2, 0,  10, 2},
    {"REVOLVER",   "Smith & Wesson revolver",  1,  1,  3,  3,  6,  1, 2, 4,  2, 2, 0,  20, 2},
    {"SNEAKGUN",   "sneak gun",                0,  1,  3,  3,  5,  0, 1, 3,  2, 2, 0,  30, 2},
    {"PISTOL",     "pistol",                   2,  1,  3,  3,  6,  1, 2, 3,  2, 2, 0,  40, 2},
    {"SHOTGUN",    "double-barrelled shotgun", 3,  2,  4,  4,  2,  2, 3, 6,  3, 3, 0,  50, 2},
    {"GATLINGGUN", "Gatling gun!",             0, -1,  3, 10, 10,  1, 1, 1,  3, 5, 0,  60, 1},
    {"BOTTLE",     "whiskey bottle",           0, -1,  0, -1,  0,  0, 0, 0,  2, 1, 1,  80, 4},
    {"CHAIR",      "chair",                    0, -1,  2, -1,  0,  0, 0, 0,  5, 5, 1,  90, 1},
    {"DYNAMITE",   "dynamite",                 0, -1,  2, -1,  0,  0, 0, 0,  1, 1, 0, 100, 1}};
AimGrade aim_grades[AIM_GRADES] = {
    {"lousy",          1, 15, 80, 100, 101},
    {"awright",        2, 30, 60,  90, 100},
    {"good",           3, 45, 40,  80, 100},
    {"darn good",      4, 60, 20,  70, 100},
    {"deadeye",        5, 75, 10,  60, 100},
    {"crackshot",      6, 70,  0,  50, 100},
    {"getting shakey", 7, 65,  0,  40, 100}};
char *rank_names[4] = {"Greenhorn", "Border Rider", "Sharpshooter", "Gunslinger"};
int chatting_substate = -2;                 /* usrptr->substt of a user who is in the teleconference */
struct module infgf_module = {"", module_logon, module_input, dfsthn, 0, 0, module_hangup, module_midnight,
        module_delete_user, module_shutdown};
int registered = 0;
int demo_expired = 0;
int teleconference_module;
HMCVFILE infgf_messages;
DFAFILE *player_db;
Saloon saloon;
int unused_counter;
int callout_interval;
int brawl_length;
int sheriff_length;
int brawl_on_default;
int logon_ads;
int single_channel;
int unused_channel;
char *game_channel;
Player *players;
Player *current_player;
Player *target_player;
int item_count[ITEM_KINDS];           /* how many of each lie around */
int message_number;
int dynamite_ticks;
int dynamite_channel;                   /* whose feet the burning dynamite lies at */
int dynamite_state;                     /* -1: none, 0: not lit, 1: burning */
void (*chat_agent_write)(struct saunam *packet_name, USHORT length, VOID *value);
char chat_appid[8];
int new_chat_client;
int module_number;
int command_action;
char *activation_code;
DemoRecord demo_record;
Command *command;

#ifdef GCWINNT
/* 115c */
#else
/* 2:0000 */
#endif
void EXPORT init__infgf(void)
{
    unsigned size;
    stzcpy(infgf_module.descrp, gmdnam("INFGF.MDF"), MNMSIZ);
    module_number = register_module(&infgf_module);
    infgf_messages = opnmsg("infgfmsg.mcv");
    player_db = dfaOpen("infgf.dat", sizeof(PlayerRecord), NULL);
    players = (Player *)alcmem(size = nterms * sizeof(Player));
    memset(players, 0, size);
    memset(&saloon, 0, sizeof(Saloon));
    saloon.state = SALOON_QUIET;
    if (ynopt(BBCLOSED))
        saloon.state = SALOON_CLOSED;
    logon_ads = ynopt(BBCALL);
    brawl_on_default = ynopt(BBBRWLON);
    callout_interval = numopt(BBCALLIV, 0, 32767);
    brawl_length = numopt(BBGAMLEN, 1, 32767);
    sheriff_length = numopt(BBSHFLEN, 1, 32767);
    single_channel = ynopt(USECHN);
    if (single_channel)
        game_channel = stgopt(GAMECHN);
    else
        game_channel = "\0";
    dfaSetBlk(genbb);
    stzcpy(demo_record.userid, "*INFGF PARAMETER RECORD*", 30);
    stzcpy(demo_record.module, "INFGF", 25);
    if (!dfaAcqEQ(&demo_record, &demo_record, 0)) {
        stzcpy(demo_record.userid, "*INFGF PARAMETER RECORD*", 30);
        stzcpy(demo_record.module, "INFGF", 25);
        demo_record.days_used = 0;
        dfaInsertV(&demo_record, sizeof(DemoRecord));
    }
    activation_code = stgopt(ACTVCODE);
    registered = check_activation("JABGF", activation_code);
    if (!registered) {
        shocst("Brawl - DEMO", "");
        if (demo_record.days_used > MAX_DEMO_DAYS)
            demo_expired = 1;
    }
    if (registered || !demo_expired) {
        hook_connect(connect_user);
        hook_disconnect(module_hangup);
        rtkick(1, join_teleconference);
        rtkick(3, game_tick);
    }
}

#ifdef GCWINNT
/* 13cd: put the game between the teleconference and its users, terminal and client/server */
#else
/* 2:025C: put the game between the teleconference and its users, terminal and client/server */
#endif
void join_teleconference(void)
{
    int i;
#ifdef GCWINNT
    GBOOL joined;
#else
    int joined;
#endif
    if ((teleconference_module = findmod(teleconference_name())) < 0)
        catastro("Brawl. Couldn't add to teleconference");
    shocst(spr("Brawl %s loaded", "5.0"), "Game added to teleconference %d", teleconference_module);
    module[module_number]->sttrou = module[teleconference_module]->sttrou;
    module[teleconference_module]->sttrou = chat_input;
    joined = 0;
    for (i = 0; i < nagents; ++i) {
        if (sameas(agents[i].appid, "GALTLC")) {
            new_chat_client = 0;
            chat_agent_write = agents[i].write;
            agents[i].write = chat_packet;
            strcpy(chat_appid, agents[i].appid);
            joined = 1;
        }
        if (sameas(agents[i].appid, "GALETL")) {
            new_chat_client = 1;
            chat_agent_write = agents[i].write;
            agents[i].write = chat_packet;
            strcpy(chat_appid, agents[i].appid);
            joined = 1;
        }
        if (sameas(agents[i].appid, "GALTELE")) {
            new_chat_client = 0;
            chat_agent_write = agents[i].write;
            agents[i].write = chat_packet;
            strcpy(chat_appid, agents[i].appid);
            shocst("Brawl", "Brawl added to c/s teleconference galtele");
            joined = 1;
        }
    }
    if (!joined)
        shocst("BRAWL WARNING - unable to load C/S Brawl", "");
}

#ifdef GCWINNT
/* 15d0 */
#else
/* 2:04F5 */
#endif
char *teleconference_name(void)
{
    static char mdf_line[40];
    FILE *mdf;
#ifdef GCWINNT
    if ((mdf = fopen("GALETL.MDF", "rt")) == NULL)
        if ((mdf = fopen("GALTLC.MDF", "rt")) == NULL)
            if ((mdf = fopen("CGALETL.MDF", "rt")) == NULL)
                if ((mdf = fopen("GALTELE.MDF", "rt")) == NULL)
                    catastro("Brawl: CAN'T OPEN TELECONFERENCE MDF");
#else
    if ((mdf = fopen("GALETL.MDF", "rt")) == NULL && (mdf = fopen("GALTLC.MDF", "rt")) == NULL &&
            (mdf = fopen("CGALETL.MDF", "rt")) == NULL && (mdf = fopen("GALTELE.MDF", "rt")) == NULL)
        catastro("Brawl: CAN'T OPEN TELECONFERENCE MDF");
#endif
    while (fgets(mdf_line, 40, mdf) != NULL) {
        if (sameto("Module Name:", mdf_line)) {
            unpad(mdf_line);
            fclose(mdf);
            return skpwht(mdf_line + 12);
        }
    }
    catastro("BRAWL: NO MODULE NAME IN TELECONFERENCE MDF");
    return mdf_line;
}

#ifdef GCWINNT
/* 16b2 */
#else
/* 2:05E4 */
#endif
GBOOL module_logon(void)
{
    static unsigned char logon_counter = 0;
    int interval = 4;
    load_player();
    if (!(usrptr->flags & (ISGCSU | WSGCSU)) && logon_ads) {
        if (++logon_counter % interval == 0) {
            logon_counter = 0;
            setmbk(infgf_messages);
            prfmsg(BRAWLLOG);
            send_to_user(usrnum);
            prf("\0");
        }
    }
    return 0;
}

#ifdef GCWINNT
/* 1724 */
#else
/* 2:066F */
#endif
void connect_user(void)
{
    load_player();
}

#ifdef GCWINNT
/* 172a */
#else
/* 2:0680 */
#endif
void load_player(void)
{
    dfaSetBlk(player_db);
    current_player = &players[usrnum];
    if (strncmp(usaptr->userid, current_player->saved.userid, 30) != 0) {
        memset(current_player, 0, sizeof(Player));
        if (!dfaAcqEQ(&current_player->saved, usaptr->userid, 0)) {
            create_record();
            dfaInsert(&current_player->saved);
        }
        reset_player(usrnum);
    }
}

#ifdef GCWINNT
/* 17c9 */
#else
/* 2:074B */
#endif
void module_midnight(void)
{
    DemoRecord record;
    usrnum = -1;
    if (!registered) {
        stzcpy(record.userid, "*INFGF PARAMETER RECORD*", 30);
        stzcpy(record.module, "INFGF", 25);
        dfaSetBlk(genbb);
        if (dfaAcqEQ(&record, &record, 0)) {
            ++record.days_used;
            dfaUpdateV(&record, sizeof(DemoRecord));
        }
        if (record.days_used > MAX_DEMO_DAYS)
            send_expiration_notice();
    }
}

#ifdef GCWINNT
/* 1851: replaces the input routine of the teleconference */
#else
/* 2:07E5: replaces the input routine of the teleconference */
#endif
GBOOL chat_input(void)
{
    if (usrptr->substt == chatting_substate && module_input()) {
        prfmsg(MYTLCPMT);
        send_text(usrnum);
        clrprf();
        return 1;
    }
    return module[module_number]->sttrou();
}

#ifdef GCWINNT
/* 18a3: replaces the write routine of the teleconference's client/server agent */
#else
/* 2:084A: replaces the write routine of the teleconference's client/server agent */
#endif
void chat_packet(struct saunam *packet_name, USHORT length, VOID *value)
{
    char *name;
    name = cnvs2d(packet_name);
    if (sameas(name, "sau:talk") || sameas(name, "sau:sndtalk")) {
        strcpy(input, value);
        parsin();
        if (module_input()) {
            if (prfbuf[0] == '\0')
                prf(" ");
            send_to_user(usrnum);
            rsp2write(1, ASCIIZ_VALUE, "ok", NULL);
#ifndef GCWINNT
            return;
#endif
        }
#ifdef GCWINNT
        else
            chat_agent_write(packet_name, length, value);
#endif
    }
#ifdef GCWINNT
    else
        chat_agent_write(packet_name, length, value);
#else
    chat_agent_write(packet_name, length, value);
#endif
}

#ifdef GCWINNT
/* 1960 */
#else
/* 2:0915 */
#endif
void module_hangup(void)
{
    current_player = &players[usrnum];
    dfaSetBlk(player_db);
    movmem(usaptr->userid, current_player->saved.userid, 30);
    if (dfaQueryEQ(usaptr->userid, 0)) {
        dfaAbsRec(NULL, 0);
        strcpy(current_player->saved.userid, usaptr->userid);
        dfaUpdate(&current_player->saved);
    }
}

#ifdef GCWINNT
/* 19f5 */
#else
/* 2:09DE */
#endif
void send_expiration_notice(void)
{
    static struct message notice;
    setmbk(infgf_messages);
    clrprf();
    prfmsg(NOTREGM);
    memset(&notice, 0, sizeof(struct message));
    notice.forum = EMLID;
    stlcpy(notice.to, "Sysop", MAXADR);
    stlcpy(notice.from, "IN:infinet@gcomm.com", MAXADR);
    strcpy(notice.history, "* Expiration Notice *");
    stlcpy(notice.topic, "Brawl!", TPCSIZ);
    simpsnd(&notice, prfbuf, NULL);
    clrprf();
}

Command commands[COMMANDS] = {
    {ACT_AIM,     "aim",     cmd_aim},
    {ACT_BRAWL,   "brawl",   cmd_brawl,     0, 1},
    {ACT_CALLOUT, "callout", cmd_callout},
    {ACT_DEFUSE,  "defuse",  cmd_defuse},
    {ACT_DRAW,    "draw",    cmd_draw,      TICKS_BY_ITEM},
    {ACT_DROP,    "drop",    cmd_drop},
    {ACT_ESCAPE,  "esc",     cmd_escape,    3},
    {ACT_GRAB,    "grab",    cmd_grab,      TICKS_BY_ITEM},
    {ACT_HIT,     "hit",     cmd_hit},
    {ACT_HOLSTER, "holster", cmd_holster,   TICKS_BY_ITEM},
    {0,           "inv",     cmd_inventory, 0, 1},
    {ACT_LIGHT,   "light",   cmd_light},
    {ACT_LOAD,    "load",    cmd_load,      3},
    {ACT_SHOOT,   "shoot",   cmd_shoot},
    {ACT_THROW,   "throw",   cmd_throw},
    {ACT_VIEW,    "view",    cmd_view,      0, 1}};

#ifdef GCWINNT
/* 1aa0 */
#else
/* 2:0A8B */
#endif
void module_delete_user(char *userid)
{
    dfaSetBlk(player_db);
    if (dfaAcqEQ(NULL, userid, 0))
        dfaDelete();
}

#ifdef GCWINNT
/* 1ace */
#else
/* 2:0ACC */
#endif
void module_shutdown(void)
{
    clsmsg(infgf_messages);
    dfaClose(player_db);
}

#ifdef GCWINNT
/* 1ae7 */
#else
/* 2:0AF8 */
#endif
GBOOL module_input(void)
{
    if (margc == 0)
        return 0;
    current_player = &players[usrnum];
    if (sameas(margv[0], "brawl")) {
        setmbk(infgf_messages);
        cmd_brawl();
        return 1;
    }
    if (sameas(margv[0], "?")) {
        setmbk(infgf_messages);
        prfmsg(HELPLINE);
        send_to_user(usrnum);
        return 0;
    }
    if (sameas(margv[0], "help")) {
        if (margc == 2 && sameas(margv[1], "brawl")) {
            setmbk(infgf_messages);
            cmd_brawl();
            return 1;
        }
        return 0;
    }
    setmbk(infgf_messages);
    return run_command();
}

#ifdef GCWINNT
/* 1be7 */
#else
/* 2:0C1C */
#endif
int run_command(void)
{
    if ((command = find_command(margv[0], commands, COMMANDS)) != NULL) {
        if (command_allowed()) {
            command_action = command->action;
            command->run();
        }
        return 1;
    }
    return 0;
}

#ifdef GCWINNT
/* 1c2e: at least three characters of the text have to agree */
#else
/* 2:0C72: at least three characters of the text have to agree */
#endif
Command *find_command(char *text, Command *table, int count)
{
    int order;
    Command *low;
    Command *middle;
    Command *high;
    int length;
    low = table;
    high = table + (count - 1);
    if ((length = strlen(text)) < 3)
        length = 3;
    while (low <= high) {
        middle = low + (high - low) / 2;
        if ((order = strnicmp(text, middle->name, length)) < 0) {
            if (middle == low)
                break;
            high = middle - 1;
        }
        else if (order > 0) {
            if (middle == high)
                break;
            low = middle + 1;
        }
        else
            return middle;
    }
    return 0;
}

#ifdef GCWINNT
/* 1cba: also starts a brawl when the saloon is quiet */
#else
/* 2:0D77: also starts a brawl when the saloon is quiet */
#endif
int command_allowed(void)
{
    int i;
    if (!hasmkey(BRAWLKEY)) {
        prfmsg(BBYERTAB);
        return 0;
    }
    if (command->sysop_only && !(usrptr->flags & (MASTER | NOHDWE))) {
        prfmsg(SYSONLY);
        return 0;
    }
    if (current_player->status == NOT_BRAWLING) {
        prfmsg(GAMNOTON);
        return 0;
    }
    switch (saloon.state) {
    case SALOON_BRAWL:
        if (!registered && demo_expired) {
            prfmsg(NOTREG);
            return 0;
        }
        if (current_player->status != BRAWLING && !command->always_allowed) {
            prf("You are %s, you can't do that brawl action.\r", status_name(current_player->status));
            return 0;
        }
        if (current_player->rest_ticks > 0 && !command->always_allowed) {
            prf("You can't do that brawl action until you recover.\r");
            return 0;
        }
        return 1;
    case SALOON_QUIET:
        saloon.state = SALOON_BRAWL;
        saloon.ticks = rand() % 10 + brawl_length;
        for (i = 0; i < nterms; ++i)
            reset_player(i);
        prfmsg(BBBEGIN);
        send_to_all();
        stock_saloon();
        return 1;
    case SALOON_SHERIFF:
        prfmsg(BBNOTNOW);
        return 0;
    case SALOON_CLOSED:
        prfmsg(BBSALCLS);
        return 0;
    }
    return 0;
}

#ifdef GCWINNT
/* 1e2a: lay out weapons and put a price on the head of the worst outlaw */
#else
/* 2:0EB5: lay out weapons and put a price on the head of the worst outlaw */
#endif
void stock_saloon(void)
{
    int i;
    int count;
    Player *player;
    int outlaw = -1;
    int most_kills = -1;
    dynamite_state = -1;
    dynamite_channel = -1;
    for (i = 0; i < ITEM_KINDS; ++i)
        item_count[i] = 0;
    count = rand() % 8;
    if (count < 2)
        count = 2;
    if (count > 0)
        for (i = 0; i < count; ++i)
            add_item();
    for (i = 0, player = players; i < nterms; ++i, ++player) {
        if (player->kills > most_kills) {
            most_kills = player->kills;
            outlaw = i;
        }
    }
    if (most_kills > OUTLAW_KILLS) {
        players[outlaw].reward = (players[outlaw].kills - OUTLAW_KILLS) * 50;
        prfmsg(BBWANTED, players[outlaw].saved.userid, players[outlaw].reward);
        send_to_all();
    }
}

#ifdef GCWINNT
/* 1f11: BRAWL ON, OFF, HELP, ... */
#else
/* 2:0FC3: BRAWL ON, OFF, HELP, ... */
#endif
void cmd_brawl(void)
{
#ifdef GCWINNT
    if (margc < 2) {
        prfmsg(BBBRFMT);
        return;
    }
    if (sameas(margv[1], "off")) {
        current_player->saved.flags |= 1;
        current_player->status = NOT_BRAWLING;
        prfmsg(BBOFF);
        return;
    }
    if (sameas(margv[1], "on")) {
        if (current_player->health <= 0) {
            prfmsg(BBONDEAD);
            current_player->status = DEAD;
#else
    if (margc >= 2) {
        if (sameas(margv[1], "off")) {
            current_player->saved.flags |= 1;
            current_player->status = NOT_BRAWLING;
            prfmsg(BBOFF);
#endif
            return;
        }
#ifdef GCWINNT
        if (current_player->status == ESCAPED) {
            prfmsg(BBONESC);
#else
        if (sameas(margv[1], "on")) {
            if (current_player->health <= 0) {
                prfmsg(BBONDEAD);
                current_player->status = DEAD;
                return;
            }
            if (current_player->status == ESCAPED) {
                prfmsg(BBONESC);
                return;
            }
            if (current_player->status == BRAWLING) {
                prfmsg(BBONBRWL);
                return;
            }
            current_player->saved.flags &= ~1;
            current_player->status = BRAWLING;
            prfmsg(BBON);
#endif
            return;
        }
#ifdef GCWINNT
        if (current_player->status == BRAWLING) {
            prfmsg(BBONBRWL);
#else
        if (sameas(margv[1], "help") || (sameas(margv[0], "help") && sameas(margv[1], "brawl"))) {
            prfmsg(BBHLPGEN);
#endif
            return;
        }
#ifdef GCWINNT
        current_player->saved.flags &= ~1;
        current_player->status = BRAWLING;
        prfmsg(BBON);
        return;
    }
    if (sameas(margv[1], "help")) {
        prfmsg(BBHLPGEN);
        return;
    }
    if (sameas(margv[0], "help") && sameas(margv[1], "brawl")) {
        prfmsg(BBHLPGEN);
        return;
    }
    if (sameto("act", margv[1])) {
        prfmsg(BBHLPACT);
        return;
    }
    if (sameas(margv[1], "items")) {
        prfmsg(BBHLPITM);
        return;
    }
    if (sameas(margv[1], "scoring")) {
        prfmsg(BBHLPSCR);
        return;
    }
    if (sameas(margv[1], "new")) {
        prfmsg(BBHLPNEW);
        return;
    }
    if (sameas(margv[1], "open") && (usrptr->flags & MASTER)) {
        saloon.state = SALOON_QUIET;
        prf("OK, The saloon is open.\r");
        return;
    }
    if (sameas(margv[1], "close") && (usrptr->flags & MASTER)) {
        saloon.state = SALOON_CLOSED;
        prf("OK, The saloon is closed.\r");
        return;
#else
        if (sameto("act", margv[1])) {
            prfmsg(BBHLPACT);
            return;
        }
        if (sameas(margv[1], "items")) {
            prfmsg(BBHLPITM);
            return;
        }
        if (sameas(margv[1], "scoring")) {
            prfmsg(BBHLPSCR);
            return;
        }
        if (sameas(margv[1], "new")) {
            prfmsg(BBHLPNEW);
            return;
        }
        if (sameas(margv[1], "open") && (usrptr->flags & MASTER)) {
            saloon.state = SALOON_QUIET;
            prf("OK, The saloon is open.\r");
            return;
        }
        if (sameas(margv[1], "close") && (usrptr->flags & MASTER)) {
            saloon.state = SALOON_CLOSED;
            prf("OK, The saloon is closed.\r");
            return;
        }
#endif
    }
    prfmsg(BBBRFMT);
}

#ifdef GCWINNT
/* 218a */
#else
/* 2:120C */
#endif
void cmd_inventory(void)
{
    int i;
    if (current_player->target < -1 || current_player->target > nterms) {
        prf("aimtarget error\r");
        return;
    }
    if (current_player->hand >= ITEM_KINDS || current_player->hand < NONE) {
        prf("handitem error\r");
        return;
    }
    prf(" %s (%s) %s\r", current_player->saved.userid, rank_names[current_player->saved.rank],
            current_player->kills >= OUTLAW_KILLS ? "- OUTLAW" : "");
    if (current_player->reward > 0)
        prf("WANTED -- $%d reward!\r", current_player->reward);
    if (current_player->kills > 0)
        prf("You've killed %d gunfighter%s in your career.\r", current_player->kills,
                current_player->kills > 1 ? "s" : "");
    if (current_player->cash > 0)
        prf("You have $%d in cash.\r", current_player->cash);
    switch (current_player->status) {
    case BRAWLING:
        prf("You are %s.\r", health_name(current_player->health));
        switch (current_player->action) {
        case ACT_AIM:
            prf("You're AIMing at %s", current_player->target == NONE ? "nobody.\r" :
                    players[current_player->target].saved.userid);
            prf(".  Your aim is %s.\r", aim_grades[aim_grade(current_player->aim_ticks)].name);
            break;
        case ACT_LOAD:
            prf("You're LOADing your %s.\r", item_name(current_player->hand));
            break;
        case ACT_HOLSTER:
            prf("You're HOLSTERing your %s.\r", item_name(current_player->hand));
            break;
        case ACT_DRAW:
            prf("You're DRAWing your %s.\r", item_name(current_player->wanted_item));
            break;
        case ACT_GRAB:
            prf("You're GRABbing for the %s.\r", item_name(current_player->wanted_item));
            break;
        case ACT_ESCAPE:
            prf("You're trying to ESCape.\r");
            break;
        default:
            if (current_player->rest_ticks > 0)
                prf("You're resting.\r");
            else
                prf("You're not doing anything.\r");
        }
        if (current_player->hand != NONE) {
            if (item_types[current_player->hand].capacity > 0) {
                if (current_player->shots == 0)
                    prf("Your %s is empty.\r", item_name(current_player->hand));
                else if (current_player->shots == item_types[current_player->hand].capacity)
                    prf("Your %s is fully loaded.\r", item_name(current_player->hand));
                else
                    prf("Your %s has %d shots left.\r", item_name(current_player->hand), current_player->shots);
            }
            else
                prf("You're holding a %s.\r", item_name(current_player->hand));
        }
        else
            prf("Your hands are empty.\r");
        if (usrnum == dynamite_channel && current_player->hand != DYNAMITE) {
            prf("There's a stick of lit DYNAMITE at your feet.\r");
            prf("You'd better GRAB it so you can THROW it or DEFUSE it.\r");
            prf("      DO SOMETHING!\r");
        }
        break;
    case ESCAPED:
        prf("You have ESCAPED.\r");
        break;
    case DEAD:
        prf("You are DEAD.\r");
        break;
    }
    if (current_player->status == BRAWLING || current_player->status == ESCAPED) {
        prf("In your holsters you have:\r");
        for (i = 0; i < HOLSTERS; ++i) {
            if (current_player->holsters[i].item != NONE) {
                prf("   A %s ", item_name(current_player->holsters[i].item));
                prf("with %d %s\r", current_player->holsters[i].shots,
                        current_player->holsters[i].item == SHOTGUN ? "shells" : "bullets");
            }
            else
                prf("   empty holster\r");
        }
    }
}

#ifdef GCWINNT
/* 25b8 */
#else
/* 2:1627 */
#endif
void cmd_aim(void)
{
    if (aim_allowed()) {
        cancel_action(current_player);
        start_aiming();
    }
}

#ifdef GCWINNT
/* 25d3 */
#else
/* 2:1651 */
#endif
int aim_allowed(void)
{
    int found;
    if (margc < 2) {
        prfmsg(BBAIMFMT);
        return 0;
    }
    rstrin();
    if ((found = find_user(margv[1])) == 0) {
        prfmsg(BBAIMNTF, margv[1]);
        return 0;
    }
    if (found != 1) {
        prfmsg(AMBIGUS, margv[1]);
        return 0;
    }
    target_player = &players[othusn];
    if (target_player->status == NOT_BRAWLING) {
        prfmsg(BBNOTBWL, othuap->userid);
        return 0;
    }
    if (target_player->status == DEAD) {
        prfmsg(BBALRDED, othuap->userid);
        return 0;
    }
    if (target_player->status == ESCAPED) {
        prfmsg(BBHASESC, othuap->userid);
        return 0;
    }
    if (current_player->hand == NONE) {
        prfmsg(BBAIMNAW);
        return 0;
    }
    if (item_types[current_player->hand].capacity == 0) {
        prfmsg(BBAIMNAG);
        return 0;
    }
    parsin();
    return 1;
}

#ifdef GCWINNT
/* 26fc */
#else
/* 2:17A0 */
#endif
void start_aiming(void)
{
    current_player->aim_ticks = 0;
    current_player->action = ACT_AIM;
    current_player->target = othusn;
    message_number = rand() % (TRGTLST - TARGET1) + TARGET1;
    prfmsg(message_number, usaptr->userid, item_name(current_player->hand));
    send_to_user(current_player->target);
    clrprf();
    prfmsg(BBISAIM, usaptr->userid, othuap->userid);
    send_to_bystanders(current_player->target);
    message_number = rand() % (AIMLAST - AIM1) + AIM1;
    prfmsg(message_number, othuap->userid);
}

#ifdef GCWINNT
/* 27bd */
#else
/* 2:1886 */
#endif
void cmd_shoot(void)
{
    if (current_player->target != NONE)
        target_player = &players[current_player->target];
    if (shot_allowed()) {
        fire_shot();
        if (margc >= 2 && sameas(margv[1], "DBL") && current_player->hand == SHOTGUN) {
            if (shot_allowed() == 1)
                fire_shot();
            else {
                prf("You must have a shotgun to fire both barrels\r");
                send_to_user(usrnum);
                clrprf();
            }
        }
        cancel_aim(current_player);
        cancel_action(current_player);
    }
}

#ifdef GCWINNT
/* 2865 */
#else
/* 2:1954 */
#endif
int shot_allowed(void)
{
    if (current_player->target == NONE) {
        prfmsg(BBSHTNAT);
        return 0;
    }
    if (current_player->hand == NONE) {
        prfmsg(BBDRWFST);
        return 0;
    }
    if (current_player->shots <= 0) {
        prfmsg(BBNOAMMO);
        return 0;
    }
    if (target_player->status == DEAD) {
        prfmsg(BBALRDE2, uacoff(current_player->target)->userid);
        return 0;
    }
    if (target_player->status == ESCAPED) {
        prfmsg(BBHASES2, uacoff(current_player->target)->userid);
        return 0;
    }
    return 1;
}

#ifdef GCWINNT
/* 2901 */
#else
/* 2:19F2 */
#endif
void fire_shot(void)
{
    int grade;
    int damage;
    if (current_player->hand == GATLING_GUN)
        current_player->aim_ticks = 3;
    grade = aim_grade(current_player->aim_ticks);
    ++current_player->shots_fired;
    if (shot_hits(grade) == 1) {
        damage = shot_damage(grade, current_player->hand);
        if (damage > 0) {
            ++current_player->shots_hit;
            wound_target(damage);
        }
        else {
            prfmsg(BBJUSMIS, usaptr->userid, uacoff(current_player->target)->userid);
            send_to_all();
        }
    }
    else {
        prfmsg(BBMISSED, usaptr->userid, uacoff(current_player->target)->userid);
        send_to_all();
    }
    --current_player->shots;
}

#ifdef GCWINNT
/* 29a4 */
#else
/* 2:1AC2 */
#endif
void cmd_draw(void)
{
    if (draw_allowed()) {
        cancel_aim(current_player);
        cancel_action(current_player);
        current_player->action = command_action;
        start_reaching();
    }
}

#ifdef GCWINNT
/* 29d9 */
#else
/* 2:1B07 */
#endif
int draw_allowed(void)
{
    int item;
    int i;
    if (current_player->hand != NONE) {
        prfmsg(BBHANDFL);
        return 0;
    }
    if (margc < 2) {
        prfmsg(BBDRWFMT);
        return 0;
    }
    item = find_item(margv[1]);
    if (item == NONE) {
        prfmsg(BBDRWFMT, margv[1]);         /* not BBDRWNTF: the original has the wrong message here */
        return 0;
    }
    for (i = 0; i < HOLSTERS; ++i)
        if (current_player->holsters[i].item == item)
            break;
    if (i == HOLSTERS) {
        prfmsg(BBDRWNIH, margv[1]);
        return 0;
    }
    return 1;
}

#ifdef GCWINNT
/* 2a67 */
#else
/* 2:1BB7 */
#endif
void finish_draw(void)
{
    int i;
    current_player->hand = current_player->wanted_item;
    for (i = 0; i < HOLSTERS; ++i) {
        if (current_player->hand == current_player->holsters[i].item) {
            current_player->shots = current_player->holsters[i].shots;
            current_player->holsters[i].item = NONE;
            current_player->holsters[i].shots = 0;
        }
    }
    message_number = rand() % (DRAWLST - DRAW1) + DRAW1;
    prfmsg(message_number, item_name(current_player->hand));
    send_to_user(usrnum);
    clrprf();
    prfmsg(BBDRWOUT, uacoff(usrnum)->userid, item_name(current_player->hand));
    send_to_all();
}

#ifdef GCWINNT
/* 2b1e */
#else
/* 2:1CA1 */
#endif
void cmd_grab(void)
{
    if (grab_allowed()) {
        cancel_aim(current_player);
        cancel_action(current_player);
        current_player->action = command_action;
        start_reaching();
    }
}

#ifdef GCWINNT
/* 2b53 */
#else
/* 2:1CE6 */
#endif
int grab_allowed(void)
{
    int item;
    if (current_player->hand != NONE) {
        prfmsg(BBGRBFUL);
        return 0;
    }
    if (margc < 2) {
        prfmsg(BBGRBFMT);
        return 0;
    }
    item = find_item(margv[1]);
    if (item == NONE) {
        prfmsg(BBGRBNTE, margv[1]);
        return 0;
    }
    if (item_count[item] == 0) {
        prfmsg(BBGRBNTF, margv[1]);
        return 0;
    }
    return 1;
}

#ifdef GCWINNT
/* 2bcf */
#else
/* 2:1D82 */
#endif
int finish_grab(void)
{
    if (item_count[current_player->wanted_item] == 0) {
        prfmsg(BBGRBGON, item_name(current_player->wanted_item));
        send_to_user(usrnum);
        clrprf();
        return 0;
    }
    current_player->hand = current_player->wanted_item;
    current_player->shots = 0;
    --item_count[current_player->hand];
    if (current_player->hand == DYNAMITE && dynamite_state == 1)
        dynamite_channel = usrnum;
    prfmsg(BBGRABED, uacoff(usrnum)->userid, item_name(current_player->hand));
    send_to_all();
    return 1;
}

#ifdef GCWINNT
/* 2c7b */
#else
/* 2:1E4C */
#endif
void cmd_holster(void)
{
    if (holster_allowed()) {
        cancel_aim(current_player);
        cancel_action(current_player);
        current_player->action = command_action;
        current_player->action_ticks = item_types[current_player->hand].holster_ticks;
        prf("%s is holstering the %s\r", usaptr->userid, item_name(current_player->hand));
        send_to_all();
    }
}

#ifdef GCWINNT
/* 2cf4 */
#else
/* 2:1ED3 */
#endif
int holster_allowed(void)
{
    int i;
    int room = 0;
#ifndef GCWINNT
    int empty;                              /* set but not used: finish_holster looks for itself */
#endif
    if (current_player->hand == NONE) {
        prf("Nothing to holster.\r");
        return 0;
    }
    if (item_types[current_player->hand].holster_ticks == NONE) {
        prf("You cain't holster a %s.\r", item_name(current_player->hand));
        return 0;
    }
#ifdef GCWINNT
    for (i = 0; i < HOLSTERS; ++i) {
#else
    for (i = 0, empty = 0; i < HOLSTERS; ++i) {
#endif
        if (current_player->holsters[i].item == current_player->hand) {
            prf("You already have a %s holstered.\r", item_name(current_player->hand));
            return 0;
        }
#ifdef GCWINNT
        if (current_player->holsters[i].item == NONE)
#else
        if (current_player->holsters[i].item == NONE) {
#endif
            room = 1;
#ifndef GCWINNT
            empty = i;
        }
#endif
    }
    if (!room) {
        prf("No available holster.\r");
        return 0;
    }
    return 1;
}

#ifdef GCWINNT
/* 2da8 */
#else
/* 2:1F90 */
#endif
void finish_holster(void)
{
    int i;
    for (i = 0; i < HOLSTERS; ++i) {
        if (current_player->holsters[i].item == NONE) {
            current_player->holsters[i].item = current_player->hand;
            current_player->holsters[i].shots = current_player->shots;
            break;
        }
    }
    message_number = rand() % (HOLSTLST - HOLSTR1) + HOLSTR1;
    prfmsg(message_number, item_name(current_player->hand));
    send_to_user(usrnum);
    clrprf();
    prfmsg(BBHOLSTR, uacoff(usrnum)->userid, item_name(current_player->hand));
    send_to_all();
    current_player->hand = NONE;
    current_player->shots = 0;
}

#ifdef GCWINNT
/* 2e5e */
#else
/* 2:206E */
#endif
void cmd_load(void)
{
    if (load_allowed()) {
        cancel_action(current_player);
        cancel_aim(current_player);
        current_player->action = command_action;
        current_player->action_ticks = item_types[current_player->hand].load_ticks;
        prf("%s is reloading the %s\r", usaptr->userid, item_name(current_player->hand));
        send_to_all();
    }
}

#ifdef GCWINNT
/* 2ed7 */
#else
/* 2:20F5 */
#endif
int load_allowed(void)
{
    if (current_player->hand == NONE) {
        prf("You don't have a weapon in hand to load.\r");
        return 0;
    }
    if (item_types[current_player->hand].capacity == 0) {
        prf("You cannot load a %s.\r", item_name(current_player->hand));
        return 0;
    }
    if (current_player->shots == item_types[current_player->hand].capacity) {
        prf("Your %s is already fully loaded.\r", item_name(current_player->hand));
        return 0;
    }
    return 1;
}

#ifdef GCWINNT
/* 2f71 */
#else
/* 2:2186 */
#endif
int finish_load(void)
{
    current_player->shots = item_types[current_player->hand].capacity;
    prf("%s has reloaded the %s.\r", uacoff(usrnum)->userid, item_name(current_player->hand));
    send_to_all();
    return 1;
}

#ifdef GCWINNT
/* 2fc6 */
#else
/* 2:21DF */
#endif
void cmd_view(void)
{
#ifdef GCWINNT
    if (margc < 2) {
        prfmsg(BBVEWFMT);
        return;
    }
    if (sameas(margv[1], "brawlers")) {
        view_brawlers();
        return;
    }
    if (sameas(margv[1], "items")) {
        view_items();
        return;
#else
    if (margc >= 2) {
        if (sameas(margv[1], "brawlers")) {
            view_brawlers();
            return;
        }
        if (sameas(margv[1], "items")) {
            view_items();
            return;
        }
#endif
    }
    prfmsg(BBVEWFMT);
}

#ifdef GCWINNT
/* 3024 */
#else
/* 2:224C */
#endif
void view_brawlers(void)
{
    int i;
    Player *player;
    for (i = 0, player = players; i < nterms; ++i, ++player) {
        if (in_teleconference(i)) {
            if (player->status == BRAWLING) {
                prf("%s (%s) is ", uacoff(i)->userid, rank_names[player->saved.rank]);
                prf("%s. ", health_name(player->health));
                if (player->reward > 0)
                    prf("WANTED -- $%d reward!\r", player->reward);
                if (player->target != NONE)
                    prf(" Aiming at %s. ", uacoff(player->target)->userid);
                if (player->hand != NONE)
                    prf(" Totin' a %s.", item_name(player->hand));
                prf("\r\r");
            }
            else if (player->status == DEAD)
                prf("%s (%s) is pushing up daisies.\r\r", uacoff(i)->userid, rank_names[player->saved.rank]);
            else if (player->status == ESCAPED)
                prf("%s (%s) has escaped.\r\r", uacoff(i)->userid, rank_names[player->saved.rank]);
        }
    }
}

#ifdef GCWINNT
/* 3167 */
#else
/* 2:23C1 */
#endif
void view_items(void)
{
    int found = 0;
    int i;
    for (i = 0; i < ITEM_KINDS; ++i) {
        if (item_count[i] > 0) {
            found = 1;
            prf("%d %s%s\r", item_count[i], item_name(i), item_count[i] == 1 ? " " : "s");
        }
    }
    if (!found)
        prf("No available items.");
}

#ifdef GCWINNT
/* 31c2 */
#else
/* 2:2442 */
#endif
void cmd_drop(void)
{
    if (drop_allowed()) {
        cancel_action(current_player);
        cancel_aim(current_player);
        drop_item();
    }
}

#ifdef GCWINNT
/* 31e9 */
#else
/* 2:247C */
#endif
int drop_allowed(void)
{
    if (current_player->hand == NONE) {
        prfmsg(BBDRPNTF);
        return 0;
    }
    return 1;
}

#ifdef GCWINNT
/* 3205 */
#else
/* 2:24A2 */
#endif
void drop_item(void)
{
    prf("%s dropped a %s.\r", usaptr->userid, item_name(current_player->hand));
    send_to_all();
    ++item_count[current_player->hand];
    current_player->hand = NONE;
    current_player->shots = 0;
}

#ifdef GCWINNT
/* 3257 */
#else
/* 2:2500 */
#endif
void cmd_throw(void)
{
    if (hit_allowed()) {
        if (current_player->hand == DYNAMITE && dynamite_state == 1)
            dynamite_channel = -1;
        strike();
        cancel_aim(current_player);
        cancel_action(current_player);
    }
}

#ifdef GCWINNT
/* 329c */
#else
/* 2:2552 */
#endif
void cmd_hit(void)
{
    if (hit_allowed()) {
        strike();
        cancel_aim(current_player);
        cancel_action(current_player);
    }
}

#ifdef GCWINNT
/* 32c3 */
#else
/* 2:258C */
#endif
int hit_allowed(void)
{
    int found;
    if (margc < 2) {
        prfmsg(BBHITFMT);
        return 0;
    }
    rstrin();
    if ((found = find_user(margv[1])) == 0) {
        prfmsg(BBHITNTF, margv[1]);
        return 0;
    }
    if (found != 1) {
        prfmsg(AMBIGUS, margv[1]);
        return 0;
    }
    target_player = &players[othusn];
    if (target_player->status == NOT_BRAWLING) {
        prfmsg(BBNOTBWL, othuap->userid);
        return 0;
    }
    if (target_player->status == DEAD) {
        prfmsg(BBALRDE3, othuap->userid);
        return 0;
    }
    if (target_player->status == ESCAPED) {
        prfmsg(BBHASES2, othuap->userid);
        return 0;
    }
    parsin();
    return 1;
}

#ifdef GCWINNT
/* 33ae: hit or throw */
#else
/* 2:26B0: hit or throw */
#endif
void strike(void)
{
    int thrown = 0;
    int roll;
    int damage;
    if (sameas(margv[0], "throw"))
        thrown = 1;
    if (thrown == 1 && current_player->hand != NONE) {
        message_number = rand() % (BBTHRLST - BBTHRW1) + BBTHRW1;
        prfmsg(message_number, usaptr->userid, item_name(current_player->hand), othuap->userid);
        send_to_all();
    }
    roll = rand() % 100 + 1;
    if (roll <= 70) {
        damage = blow_damage();
        if (damage > 0)
            bruise_target(damage);
        else {
            prfmsg(BBHITNOD, othuap->userid, usaptr->userid);
            send_to_all();
        }
        if (thrown == 1 && current_player->hand == DYNAMITE && dynamite_state == 1)
            dynamite_channel = othusn;
    }
    else {
        if (current_player->hand == NONE)
            prfmsg(BBHITMIS, usaptr->userid, othuap->userid, "bare-hand punch.");
        else
            prfmsg(BBHITMIS, usaptr->userid, othuap->userid, item_name(current_player->hand));
        send_to_all();
    }
    if (thrown == 1)
        current_player->fatigue = blow_fatigue() + current_player->fatigue + rand() % 2;
    else
        current_player->fatigue = blow_fatigue() + current_player->fatigue;
    if (current_player->fatigue >= 5) {
        current_player->rest_ticks = current_player->rest_ticks + 4;
        current_player->fatigue = current_player->fatigue - 5;
        prfmsg(BBUTIRED);
        send_to_user(usrnum);
        clrprf();
    }
    if (current_player->hand != NONE && item_types[current_player->hand].breaks == 1)
        current_player->hand = NONE;
    if (current_player->hand != NONE && thrown == 1) {
        ++item_count[current_player->hand];
        current_player->hand = NONE;
    }
}

#ifdef GCWINNT
/* 3594 */
#else
/* 2:28EE */
#endif
void cmd_light(void)
{
    if (light_allowed()) {
        cancel_action(current_player);
        cancel_aim(current_player);
        light_dynamite();
    }
}

#ifdef GCWINNT
/* 35bb */
#else
/* 2:2928 */
#endif
int light_allowed(void)
{
    if (current_player->hand == NONE) {
        prfmsg(BBPUDFST);
        return 0;
    }
    if (current_player->hand != DYNAMITE) {
        prfmsg(BBNODYNA);
        return 0;
    }
    if (dynamite_state == 1) {
        prfmsg(BBALRDYL);
        return 0;
    }
    return 1;
}

#ifdef GCWINNT
/* 3602 */
#else
/* 2:296E */
#endif
void light_dynamite(void)
{
    dynamite_ticks = rand() % 7 + 3;
    dynamite_channel = usrnum;
    dynamite_state = 1;
    message_number = rand() % (LIGHTLST - LIGHT1) + LIGHT1;
    prfmsg(message_number, current_player->saved.userid);
    send_to_all();
}

#ifdef GCWINNT
/* 3664 */
#else
/* 2:29CD */
#endif
void cmd_defuse(void)
{
    if (defuse_allowed()) {
        cancel_action(current_player);
        cancel_aim(current_player);
        defuse_dynamite();
    }
}

#ifdef GCWINNT
/* 368b */
#else
/* 2:2A07 */
#endif
int defuse_allowed(void)
{
    if (current_player->hand == NONE) {
        prfmsg(BBPUDBFD);
        return 0;
    }
    if (current_player->hand != DYNAMITE) {
        prfmsg(BBNODYND);
        return 0;
    }
    return 1;
}

#ifdef GCWINNT
/* 36be */
#else
/* 2:2A3C */
#endif
void defuse_dynamite(void)
{
    current_player->hand = NONE;
    dynamite_state = -1;
    dynamite_channel = -1;
    message_number = rand() % (DFUSELST - DEFUSE1) + DEFUSE1;
    prfmsg(message_number, current_player->saved.userid);
    send_to_all();
}

#ifdef GCWINNT
/* 3717 */
#else
/* 2:2A8D */
#endif
void cmd_escape(void)
{
    cancel_action(current_player);
    cancel_aim(current_player);
    current_player->action = command_action;
    current_player->action_ticks = command->ticks;
    prf("%s is making a break for it!\r", usaptr->userid);
    send_to_all();
}

#ifdef GCWINNT
/* 376a */
#else
/* 2:2AF4 */
#endif
int finish_escape(void)
{
    current_player->status = ESCAPED;
    prfmsg(BBESCAPE, uacoff(usrnum)->userid);
    send_to_all();
    return 1;
}

#ifdef GCWINNT
/* 379a */
#else
/* 2:2B2E */
#endif
void cmd_callout(void)
{
    int sent = 0;
    int found;
    if (margc >= 2) {
        rstrin();
        if ((found = find_user(margv[1])) == 1) {
            if (players[othusn].called_out)
                prfmsg(BBCALL5, othuap->userid, (callout_interval + 30) / 60);
            else {
                prfmsg(BBCALL1, usaptr->userid);
                if (injoth()) {
                    players[othusn].called_out = (callout_interval + 7) / 5;
                    prfmsg(BBCALL2, othuap->userid);
                    sent = 1;
                }
                else
                    prfmsg(BBCALL3, othuap->userid);
            }
        }
        else if (found == 0)
            prfmsg(BBCALL4, margv[1]);
        else
            prfmsg(AMBIGUS, margv[1]);
    }
    else
        prfmsg(HLPCALL);
    send_to_user(usrnum);
    clrprf();
    if (sent) {
        prfmsg(BBCALL6, usaptr->userid, othuap->userid);
        send_to_bystanders(othusn);
    }
}

#ifdef GCWINNT
/* 38e4 */
GBOOL in_teleconference(int channel)
#else
/* 2:2CCC */
int in_teleconference(int channel)
#endif
{
#ifdef GCWINNT
    if (usroff(channel)->flags & ISGCSU)
        return 1;
    if (channel < nterms && channel >= 0 && usroff(channel)->state == teleconference_module &&
            usroff(channel)->substt == chatting_substate)
#else
    if ((usroff(channel)->flags & ISGCSU) || (channel < nterms && channel >= 0 &&
            usroff(channel)->state == teleconference_module && usroff(channel)->substt == chatting_substate))
#endif
        return 1;
    return 0;
}

#ifdef GCWINNT
/* 393d */
GBOOL in_brawl(int channel)
#else
/* 2:2D44 */
int in_brawl(int channel)
#endif
{
    if (in_teleconference(channel) && players[channel].status != NOT_BRAWLING)
        return 1;
    return 0;
}

#ifdef GCWINNT
/* 396c: returns the number of users the name fits, and sets othusn, othusp and othuap for a single one */
#else
/* 2:2D7A: returns the number of users the name fits, and sets othusn, othusp and othuap for a single one */
#endif
int find_user(char *name)
{
    int count;
    int last;
    count = 0;
    for (othusn = 0; othusn < nterms; ++othusn) {
        othusp = usroff(othusn);
        othuap = uacoff(othusn);
        if (othusp->usrcls >= SUPLON && in_teleconference(othusn) && sameto(name, othuap->userid)) {
            last = othusn;
            if (sameas(name, othuap->userid))
                return 1;
            ++count;
        }
    }
    if (count == 1) {
        othusn = last;
        othusp = usroff(othusn);
        othuap = uacoff(othusn);
    }
    return count;
}

#ifdef GCWINNT
/* 3a4c */
#else
/* 2:2EC9 */
#endif
void send_to_all(void)
{
    send_except(-1, -1);
}

#ifdef GCWINNT
/* 3a59 */
#else
/* 2:2EE1 */
#endif
void send_to_others(void)
{
    send_except(usrnum, -1);
}

#ifdef GCWINNT
/* 3a6b */
#else
/* 2:2F01 */
#endif
void send_to_bystanders(int target)
{
    send_except(usrnum, target);
}

#ifdef GCWINNT
/* 3a82 */
#else
/* 2:2F26 */
#endif
void send_except(int first, int second)
{
    int i;
    prfmsg(MYTLCPMT);
    for (i = 0; i < nterms; ++i)
        if (in_brawl(i) && i != first && i != second)
            send_to_user(i);
    clrprf();
}

#ifdef GCWINNT
/* 3acc */
#else
/* 2:2F82 */
#endif
void send_to_user(int channel)
{
    if (usroff(channel)->flags & ISGCSU)
        send_packet(channel);
    else
        send_text(channel);
}

#ifdef GCWINNT
/* 3af4 */
#else
/* 2:2FC4 */
#endif
void send_text(int channel)
{
    outprf(channel);
}

#ifdef GCWINNT
/* 3b02: the output as a chat message for the client; line-drawing characters become hyphens */
#else
/* 2:2FDD: the output as a chat message for the client; line-drawing characters become hyphens */
#endif
void send_packet(int channel)
{
    static char packet_text[4096];
    char *text;
    stzcpy(namtmp->sysid, msysid, SIDSIZ);
    stzcpy(namtmp->appid, chat_appid, AIDSIZ);
    namtmp->flags = 0;
    packet_text[0] = '\0';
    rsptmp[0] = '\0';
    strcpy(rsptmp, prfbuf);
    stpans(rsptmp);
    reflow(rsptmp);
    for (text = rsptmp; *text != '\0'; ++text)
        if (*text >= 179 && *text <= 223)
            *text = '-';
    if (!new_chat_client) {
        stzcpy(namtmp->suffix, "talk", SFXSIZ);
        stzcpy(packet_text, spr("%s\t", "(Brawl)"), 31);
    }
    else {
        stzcpy(namtmp->suffix, "message", SFXSIZ);
        stzcpy(packet_text, spr("0\t%s\t\t", "(Brawl)"), 31);
    }
    strcat(packet_text, rsptmp);
    stzcpy(namtmp->usrid, uacoff(channel)->userid, UIDSIZ);
    if (qroom(channel, 3))
        senddpk(channel, chat_appid, 3, namtmp, ASCIIZ_VALUE, packet_text, NULL);
}

#ifdef GCWINNT
/* 3c74 */
#else
/* 2:31CE */
#endif
void create_record(void)
{
    int i;
    memset(current_player, 0, sizeof(Player));
    movmem(usaptr->userid, current_player->saved.userid, 30);
    if (brawl_on_default)
        current_player->saved.flags = 0;
    else
        current_player->saved.flags = 1;
    for (i = 0; i < HOLSTERS; ++i) {
        current_player->saved.holsters[i].item = NONE;
        current_player->saved.holsters[i].shots = -1;
    }
    current_player->saved.holsters[0].item = PISTOL;
    current_player->saved.holsters[0].shots = 6;
}

#ifdef GCWINNT
/* 3cfb: ready for the next brawl */
#else
/* 2:326E: ready for the next brawl */
#endif
void reset_player(int channel)
{
    Player *player;
    int i;
    player = &players[channel];
    player->channel = channel;
    if (player->saved.flags & 1)
        player->status = NOT_BRAWLING;
    else
        player->status = BRAWLING;
    player->health = FULL_HEALTH;
    player->aim_ticks = -1;
    player->target = NONE;
    player->action = NONE;
    player->action_ticks = -1;
    player->wanted_item = NONE;
    player->hand = NONE;
    player->shots = -1;
    player->fatigue = 0;
    player->rest_ticks = 0;
    player->shots_fired = 0;
    player->shots_hit = 0;
    player->reward = 0;
    for (i = 0; i < HOLSTERS; ++i) {
        player->holsters[i].item = player->saved.holsters[i].item;
        player->holsters[i].shots = player->saved.holsters[i].shots;
    }
    player->kills = player->saved.kills;
    player->cash = player->saved.cash;
}

#ifdef GCWINNT
/* 3db1: DRAW and GRAB; both take time, less of it for the higher ranks */
#else
/* 2:338D: DRAW and GRAB; both take time, less of it for the higher ranks */
#endif
void start_reaching(void)
{
    int item;
    item = find_item(margv[1]);
    switch (current_player->action) {
    case ACT_DRAW:
        current_player->action_ticks = item_types[item].draw_ticks;
        current_player->wanted_item = item;
        if (current_player->saved.rank == GUNSLINGER && current_player->wanted_item != SHOTGUN) {
            current_player->action_ticks = current_player->action_ticks - 2;
            if (current_player->action_ticks < 0)
                current_player->action_ticks = 0;
        }
        if (current_player->action_ticks == 0) {
            finish_draw();
            cancel_action(current_player);
        }
        else {
            prf("%s is drawing a %s!\r", usaptr->userid, item_name(item));
            send_to_all();
        }
        break;
    case ACT_GRAB:
        current_player->action_ticks = item_types[item].grab_ticks;
        current_player->wanted_item = item;
        if (current_player->saved.rank >= BORDER_RIDER) {
            current_player->action_ticks = current_player->action_ticks - 2;
            if (current_player->action_ticks < 0)
                current_player->action_ticks = 0;
        }
        if (current_player->action_ticks == 0) {
            finish_grab();
            cancel_action(current_player);
        }
        else {
            prf("%s is going for the %s\r", usaptr->userid, item_name(item));
            send_to_all();
        }
        break;
    }
}

#ifdef GCWINNT
/* 3f08 */
#else
/* 2:34F7 */
#endif
void cancel_aim(Player *player)
{
    player->aim_ticks = 0;
    player->target = NONE;
    if (player->action == ACT_AIM)
        player->action = NONE;
}

#ifdef GCWINNT
/* 3f29 */
#else
/* 2:3525 */
#endif
void cancel_action(Player *player)
{
    player->action = NONE;
    player->action_ticks = 0;
    player->wanted_item = NONE;
}

#ifdef GCWINNT
/* 3f44 */
#else
/* 2:3549 */
#endif
int aim_grade(int ticks)
{
    int i;
    for (i = 0; i < AIM_GRADES; ++i)
        if (aim_grades[i].ticks > ticks)
            break;
    --i;
    if (i < 0)
        i = 0;
    return i;
}

#ifdef GCWINNT
/* 3f67 */
#else
/* 2:3578 */
#endif
int shot_hits(int grade)
{
    int chance;
    int roll;
    chance = aim_grades[grade].chance;
    roll = rand() % 100 + 1;
    if (current_player->saved.rank >= SHARPSHOOTER && current_player->hand != GATLING_GUN)
        chance += 15;
    if (chance > 85)
        chance = 85;
    if (roll <= chance)
        return 1;
    return 0;
}

#ifdef GCWINNT
/* 3fc2 */
#else
/* 2:35D9 */
#endif
int shot_damage(int grade, int item)
{
    AimGrade *aim;
    int roll;
    roll = rand() % 100 + 1;
    aim = &aim_grades[grade];
    if (aim->light_roll >= roll)
        return item_types[item].light_damage;
    if (aim->medium_roll >= roll)
        return item_types[item].medium_damage;
    if (aim->heavy_roll >= roll)
        return item_types[item].heavy_damage;
    prf("Invalid DMG_ROLL = %d", roll);
    send_to_all();
    return 0;
}

#ifdef GCWINNT
/* 4042 */
#else
/* 2:3659 */
#endif
void wound_target(int damage)
{
    target_player->health = target_player->health - damage;
    if (target_player->health <= 0)
        kill_player(target_player, current_player);
    else {
        message_number = rand() % (SHOOTLST - SHOOT1) + SHOOT1;
        prfmsg(message_number, uacoff(current_player->target)->userid);
        send_to_user(usrnum);
        clrprf();
        message_number = rand() % (SHOTLAST - SHOT1) + SHOT1;
        prfmsg(message_number, usaptr->userid);
        send_to_user(current_player->target);
        clrprf();
        prfmsg(BBGOTHIT, usaptr->userid, uacoff(current_player->target)->userid);
        send_to_bystanders(current_player->target);
        if (damage >= 2)
            cancel_aim(target_player);
    }
}

#ifdef GCWINNT
/* 4146 */
#else
/* 2:376F */
#endif
void kill_player(Player *victim, Player *winner)
{
    ++winner->kills;
    winner->cash += victim->reward;
    bury_player(victim, winner->saved.userid);
}

#ifdef GCWINNT
/* 4167 */
#else
/* 2:37AC */
#endif
void bury_player(Player *victim, char *killer)
{
    int i;
    strcpy(victim->killer, killer);
    prfmsg(BBGOTKIL, victim->saved.userid, killer);
    send_to_all();
    message_number = rand() % (DEATHLST - DEATH1) + DEATH1;
    prfmsg(message_number, killer);
    send_to_user(victim->channel);
    clrprf();
    victim->status = DEAD;
    victim->aim_ticks = -1;
    victim->action = NONE;
    victim->action_ticks = -1;
    if (victim->hand != NONE)
        ++item_count[victim->hand];
    for (i = 0; i < HOLSTERS; ++i)
        if (victim->holsters[i].item != NONE && victim->holsters[i].item <= ITEM_KINDS)
            ++item_count[victim->holsters[i].item];
    victim->saved.rank = GREENHORN;
    victim->saved.cash = 0;
    victim->saved.kills = 0;
    for (i = 0; i < HOLSTERS; ++i) {
        victim->saved.holsters[i].item = NONE;
        victim->saved.holsters[i].shots = -1;
    }
    victim->saved.holsters[0].item = PISTOL;
    victim->saved.holsters[0].shots = 6;
    if (victim->channel == dynamite_channel)
        dynamite_channel = -1;
}

#ifdef GCWINNT
/* 4279 */
#else
/* 2:3907 */
#endif
void blow_up_player(Player *victim, char *killer)
{
    bury_player(victim, killer);
}

#ifdef GCWINNT
/* 428c */
#else
/* 2:392A */
#endif
int blow_damage(void)
{
    int limit;
    if (current_player->hand == NONE)
        limit = 2;
    else
        limit = item_types[current_player->hand].hit_damage + 1;
    return rand() % limit;
}

#ifdef GCWINNT
/* 42c2 */
#else
/* 2:396B */
#endif
void bruise_target(int damage)
{
    target_player->health = target_player->health - damage;
    if (target_player->health <= 0)
        kill_player(target_player, current_player);
    else {
        message_number = rand() % (BBHITLST - BBHIT1) + BBHIT1;
        if (current_player->hand == NONE)
            prfmsg(message_number, usaptr->userid, othuap->userid, "fist in the face");
        else
            prfmsg(message_number, usaptr->userid, othuap->userid, item_name(current_player->hand));
        send_to_all();
        if (damage >= 2)
            cancel_aim(target_player);
    }
}

#ifdef GCWINNT
/* 4382 */
#else
/* 2:3A29 */
#endif
int blow_fatigue(void)
{
    if (current_player->hand == NONE)
        return 1;
    return item_types[current_player->hand].weight;
}

#ifdef GCWINNT
/* 43ab */
#else
/* 2:3A54 */
#endif
char *item_name(int item)
{
    char *name;
    if (item < 0 || item >= ITEM_KINDS)
        name = " ";
    else if (item == DYNAMITE) {
        if (dynamite_state == 1)
            name = "stick of lit DYNAMITE";
        else
            name = "stick of unlit DYNAMITE";
    }
    else
        name = item_types[item].code;
    return name;
}

#ifdef GCWINNT
/* 43ed */
#else
/* 2:3AB4 */
#endif
int find_item(char *name)
{
    int i;
    for (i = 0; i < ITEM_KINDS; ++i)
        if (sameas(name, item_types[i].code))
            return i;
    return NONE;
}

#ifdef GCWINNT
/* 4424 */
#else
/* 2:3AFB */
#endif
char *status_name(int status)
{
    char *name;
    switch (status) {
    case NOT_BRAWLING:
        name = "NOT BRAWLING";
        break;
    case BRAWLING:
        name = "BRAWLING";
        break;
    case DEAD:
        name = "DEAD";
        break;
    case ESCAPED:
        name = "ESCAPED";
        break;
    default:
        name = "ERROR";
    }
    return name;
}

#ifdef GCWINNT
/* 445f */
#else
/* 2:3B5C */
#endif
char *health_name(int health)
{
    char *name;
    if (health == FULL_HEALTH)
        name = "unscratched";
    else if (health >= 7)
        name = "in pretty good shape";
    else if (health >= 4)
        name = "hanging in there";
    else
        name = "hanging on by a thread";
    return name;
}

#ifdef GCWINNT
/* 4490: now and then an item goes or comes */
#else
/* 2:3BAB: now and then an item goes or comes */
#endif
void restock_saloon(void)
{
    int total;
    int i;
    total = 0;
    for (i = 0; i < ITEM_KINDS; ++i)
        total = item_count[i] + total;
    if (total > 2 && rand() % 100 + 1 <= 15)
        remove_item();
    if (total < 8 && rand() % 100 + 1 <= 20)
        add_item();
}

#ifdef GCWINNT
/* 44de */
#else
/* 2:3C0F */
#endif
void add_item(void)
{
    int tries;
    int item;
#ifdef GCWINNT
    for (tries = 0; tries < 4; ++tries) {
#else
    for (tries = 0, item = 0; tries < 4; ++tries) {
#endif
        item = random_item();
        if ((item != DYNAMITE || dynamite_state == -1) && item_count[item] < item_types[item].max_available) {
            ++item_count[item];
            if (item == DYNAMITE)
                dynamite_state = 0;
            break;
        }
    }
}

#ifdef GCWINNT
/* 4528 */
#else
/* 2:3C6B */
#endif
int random_item(void)
{
    int roll;
    int i;
    roll = rand() % 100 + 1;
    for (i = 0; i < ITEM_KINDS; ++i)
        if (item_types[i].percentile >= roll)
            return i;
    return 0;
}

#ifdef GCWINNT
/* 4551: one of the kind there is most of */
#else
/* 2:3CA7: one of the kind there is most of */
#endif
void remove_item(void)
{
    int item = NONE;
    int most = 0;
    int i;
    for (i = 0; i < ITEM_KINDS; ++i) {
        if (item_count[i] > most) {
            item = i;
            most = item_count[i];
        }
    }
    if (item != NONE && item != DYNAMITE)
        --item_count[item];
}

#ifdef GCWINNT
/* 457d */
#else
/* 2:3CF4 */
#endif
void explode_dynamite(void)
{
    int i;
    Player *player;
    int damage;
    int splash;
    prfmsg(BBDYNBLS);
    send_to_all();
    damage = rand() % 5 + 4;
    splash = damage / 3;
    for (i = 0, player = players; i < nterms; ++i, ++player) {
        if (in_teleconference(i) && player->status == BRAWLING) {
            if (i == dynamite_channel) {
                player->health = player->health - damage;
                if (player->hand == DYNAMITE)
                    player->hand = NONE;
                if (damage >= 2)
                    cancel_aim(player);
            }
            else {
                player->health = player->health - splash;
                if (splash >= 2)
                    cancel_aim(player);
            }
            if (player->health <= 0)
                blow_up_player(player, "dynamite");
            else {
                message_number = rand() % (BLASTLST - BLAST1) + BLAST1;
                prfmsg(message_number);
                send_to_user(i);
                clrprf();
            }
        }
    }
    item_count[DYNAMITE] = 0;
    dynamite_state = -1;
    dynamite_channel = -1;
}

#ifdef GCWINNT
/* 468e: the sheriff ends the brawl: who escaped, who is still standing, who is dead */
#else
/* 2:3E2A: the sheriff ends the brawl: who escaped, who is still standing, who is dead */
#endif
void show_results(void)
{
    int meanest = -1;
    int richest = -1;
    int deadest = -1;
    int most_kills = 4;
    int most_cash = 100;
    int least_health = -2;
    for (usrnum = 0, current_player = players; usrnum < nterms; ++usrnum, ++current_player) {
        if (current_player->status == DEAD) {
            if (current_player->health < least_health) {
                least_health = current_player->health;
                deadest = usrnum;
            }
        }
        else if (in_teleconference(usrnum)) {
            if (current_player->status == ESCAPED ||
                    (current_player->status == BRAWLING && current_player->kills < OUTLAW_KILLS)) {
                if (current_player->kills > most_kills) {
                    most_kills = current_player->kills;
                    meanest = usrnum;
                }
                if (current_player->cash > most_cash) {
                    most_cash = current_player->cash;
                    richest = usrnum;
                }
            }
            else if (current_player->status == BRAWLING && current_player->kills >= OUTLAW_KILLS) {
                if (current_player->kills > most_kills) {
                    most_kills = current_player->kills;
                    meanest = usrnum;
                }
            }
        }
    }
    prfmsg(BBENDESC);
    for (usrnum = 0, current_player = players; usrnum < nterms; ++usrnum, ++current_player) {
#ifdef GCWINNT
        if (in_teleconference(usrnum)) {
            if (current_player->status == ESCAPED ||
                    (current_player->status == BRAWLING && current_player->kills < OUTLAW_KILLS))
                prfmsg(BBENDUSR, current_player->saved.userid, current_player->shots_fired,
                        current_player->shots_hit, usrnum == meanest ? " - meanest" : "",
                        usrnum == richest ? " - richest" : "");
        }
#else
        if (in_teleconference(usrnum) && (current_player->status == ESCAPED ||
                (current_player->status == BRAWLING && current_player->kills < OUTLAW_KILLS)))
            prfmsg(BBENDUSR, current_player->saved.userid, current_player->shots_fired, current_player->shots_hit,
                    usrnum == meanest ? " - meanest" : "", usrnum == richest ? " - richest" : "");
#endif
    }
    prfmsg(BBENDPOK);
    for (usrnum = 0, current_player = players; usrnum < nterms; ++usrnum, ++current_player) {
        if (in_teleconference(usrnum) && current_player->status == BRAWLING && current_player->kills >= OUTLAW_KILLS)
            prfmsg(BBENDUSR, current_player->saved.userid, current_player->shots_fired, current_player->shots_hit,
                    usrnum == meanest ? " - meanest" : "", usrnum == richest ? " - richest" : "");
    }
    prfmsg(BBENDDED);
    for (usrnum = 0, current_player = players; usrnum < nterms; ++usrnum, ++current_player) {
        if (current_player->status == DEAD)
            prfmsg(BBKILLBY, current_player->saved.userid, current_player->shots_fired, current_player->shots_hit,
                    current_player->killer, usrnum == deadest ? " - deadest" : "");
    }
}

#ifdef GCWINNT
/* 4954: outlaws the sheriff catches lose cash and weapons, the others can rise in rank */
#else
/* 2:41E5: outlaws the sheriff catches lose cash and weapons, the others can rise in rank */
#endif
void promote_players(void)
{
    int best = -1;
    int best_score = 0;
    int i;
    int score;
    for (usrnum = 0, current_player = players; usrnum < nterms; ++usrnum, ++current_player) {
        if (in_teleconference(usrnum) &&
                (current_player->status == BRAWLING || current_player->status == ESCAPED)) {
            if (current_player->status == BRAWLING && current_player->kills >= OUTLAW_KILLS) {
                for (i = 0; i < HOLSTERS; ++i) {
                    current_player->holsters[i].item = NONE;
                    current_player->holsters[i].shots = -1;
                }
                current_player->holsters[0].item = PISTOL;
                current_player->holsters[0].shots = 6;
                current_player->cash = 0;
            }
            else if (current_player->saved.rank < GUNSLINGER && current_player->kills > current_player->saved.kills) {
                if (++current_player->saved.rank == BORDER_RIDER)
                    prfmsg(BBARIDER);
                else if (current_player->saved.rank == SHARPSHOOTER)
                    prfmsg(BBASHARP);
                else if (current_player->saved.rank == GUNSLINGER)
                    prfmsg(BBAGUNSL);
                send_to_user(usrnum);
                clrprf();
            }
            score = current_player->kills - current_player->saved.kills + current_player->saved.rank;
            if (current_player->cash - current_player->saved.cash > 0)
                score += (current_player->cash - current_player->saved.cash) / 50;
            if (score > best_score) {
                best_score = score;
                best = usrnum;
            }
            save_player(current_player);
        }
    }
    if (best > -1) {
        prfmsg(BBTOPGUN, players[best].saved.userid);
        send_to_all();
    }
}

#ifdef GCWINNT
/* 4b26 */
#else
/* 2:43CE */
#endif
void save_player(Player *player)
{
    int i;
    player->saved.kills = player->kills;
    player->saved.cash = player->cash;
    for (i = 0; i < HOLSTERS; ++i) {
        player->saved.holsters[i].item = player->holsters[i].item;
        player->saved.holsters[i].shots = player->holsters[i].shots;
    }
}

#ifdef GCWINNT
/* 4b66: every five seconds */
#else
/* 2:4433: every five seconds */
#endif
void game_tick(void)
{
    int brawlers = 0;
    setmbk(infgf_messages);
    if (saloon.state == SALOON_BRAWL) {
        for (usrnum = 0, current_player = players; usrnum < nterms; ++usrnum, ++current_player) {
            if (in_teleconference(usrnum) && current_player->status == BRAWLING) {
                ++brawlers;
                if (current_player->rest_ticks > 0) {
                    --current_player->rest_ticks;
                    if (current_player->rest_ticks == 0) {
                        prf("You've recovered.\r");
                        send_to_user(usrnum);
                        clrprf();
                    }
                }
                else if (current_player->action == ACT_AIM) {
                    if (current_player->aim_ticks < 7)
                        ++current_player->aim_ticks;
                    if (current_player->aim_ticks % 2 == 0) {
                        prf("%s is still aiming at you!\r", uacoff(usrnum)->userid);
                        if (current_player->target != NONE) {
                            send_to_user(current_player->target);
                            clrprf();
                        }
                    }
                }
                else if (current_player->action != NONE && current_player->action_ticks > 0) {
                    --current_player->action_ticks;
                    if (current_player->action_ticks == 0) {
                        switch (current_player->action) {
                        case ACT_DRAW:
                            finish_draw();
                            break;
                        case ACT_GRAB:
                            finish_grab();
                            break;
                        case ACT_HOLSTER:
                            finish_holster();
                            break;
                        case ACT_LOAD:
                            finish_load();
                            break;
                        case ACT_ESCAPE:
                            finish_escape();
                            break;
                        }
                        cancel_action(current_player);
                    }
                }
            }
        }
        if (brawlers == 0 && saloon.ticks > 5)
            saloon.ticks = 6;
        restock_saloon();
        if (dynamite_state == 1) {
            if (dynamite_ticks-- == 0) {
                dynamite_state = -1;
                dynamite_ticks = -1;
                explode_dynamite();
            }
            else if (dynamite_ticks % 2 == 0) {
                prfmsg(BBDYNPIC, dynamite_channel == -1 ? "DYNAMITE" : players[dynamite_channel].saved.userid);
                send_to_all();
            }
        }
    }
    if (--saloon.ticks < 0) {
        switch (saloon.state) {
        case SALOON_BRAWL:
            saloon.state = SALOON_SHERIFF;
            saloon.ticks = sheriff_length;
            prfmsg(BBSHFHER);
            show_results();
            send_to_all();
            promote_players();
            break;
        case SALOON_SHERIFF:
            saloon.state = SALOON_QUIET;
            saloon.ticks = brawl_length;
            prfmsg(BBSHFGON);
            send_to_all();
            break;
        }
    }
    if (saloon.state == SALOON_BRAWL && saloon.ticks == 5) {
        prfmsg(BBSHFWRN);
        send_to_all();
    }
    rtkick(5, game_tick);
}
