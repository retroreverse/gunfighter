#ifdef GCWINNT
/* INFGF.H: records, variables and functions of GunFighter ("Brawl!") for Worldgroup NT (INFGF.DLL).
 *
 * Structures have their natural alignment (-a8); the number in front of a member is its offset.  The names are ours: they
 * come from the text the module prints next to a field (INFGFMSG.MSG) and from what the code does with it.
 * Something called `unused...` is read by no function of the DLL.
 */
#ifndef INFGF_H
#define INFGF_H

#define ITEM_KINDS     9            /* weapons that can lie around in the saloon */
#define AIM_GRADES     7
#define HOLSTERS       3
#define COMMANDS       16

/* what an empty hand, an empty holster, no target and the like are stored as */
#define NONE           (-1)

/* index in item_types of the items with rules of their own */
#define PISTOL         3
#define SHOTGUN        4
#define GATLING_GUN    5
#define DYNAMITE       8

/* Player.status */
#define NOT_BRAWLING   (-1)
#define BRAWLING       1
#define DEAD           2
#define ESCAPED        3

/* Command.action and Player.action */
#define ACT_AIM        1
#define ACT_SHOOT      2
#define ACT_DRAW       3
#define ACT_VIEW       4
#define ACT_HOLSTER    5
#define ACT_DROP       6
#define ACT_LOAD       7
#define ACT_GRAB       8
#define ACT_ESCAPE     9
#define ACT_CALLOUT    10
#define ACT_BRAWL      11
#define ACT_HIT        12
#define ACT_LIGHT      13
#define ACT_THROW      14
#define ACT_DEFUSE     15

#define ASCIIZ_VALUE   (-1)         /* length of a dynapak that ends with a zero byte */

#define TICKS_BY_ITEM  99           /* Command.ticks: the time is a property of the item */

/* Saloon.state */
#define SALOON_QUIET   0
#define SALOON_BRAWL   1
#define SALOON_SHERIFF 2
#define SALOON_CLOSED  4

/* PlayerRecord.rank */
#define GREENHORN      0
#define BORDER_RIDER   1
#define SHARPSHOOTER   2
#define GUNSLINGER     3

#define OUTLAW_KILLS   3            /* from here on a brawler is an outlaw with a reward on his head */
#define FULL_HEALTH    10
#define MAX_DEMO_DAYS  11

typedef struct {                    /* item_types[9] */
/* 00 */ char *code;                /*   what the player types */
/* 04 */ char *name;
/* 08 */ int draw_ticks;
/* 0c */ int holster_ticks;         /*   -1: does not fit a holster */
/* 10 */ int grab_ticks;
/* 14 */ int load_ticks;
/* 18 */ int capacity;              /*   shots; 0 for things that are not guns */
/* 1c */ int light_damage;
/* 20 */ int medium_damage;
/* 24 */ int heavy_damage;
/* 28 */ int hit_damage;            /*   most it does when somebody is hit with it */
/* 2c */ int weight;                /*   fatigue it adds per blow */
/* 30 */ int breaks;                /*   1: gone after one blow */
/* 34 */ int percentile;            /*   up to this roll the item appears */
/* 38 */ int max_available;
} ItemType;

typedef struct {                    /* aim_grades[7] */
/* 00 */ char *name;
/* 04 */ int ticks;                 /*   aiming time it takes */
/* 08 */ int chance;                /*   percent */
/* 0c */ int light_roll;            /*   up to this roll the wound is light */
/* 10 */ int medium_roll;
/* 14 */ int heavy_roll;
} AimGrade;

typedef struct {                    /* commands[16], in alphabetical order */
/* 00 */ int action;
/* 04 */ char *name;
/* 08 */ void (*run)(void);
/* 0c */ int ticks;
/* 10 */ int always_allowed;        /*   also for the dead, the escaped and the tired */
/* 14 */ int unused;
/* 18 */ int sysop_only;
} Command;

typedef struct {
/* 00 */ SHORT item;                /*   index in item_types, NONE when empty */
/* 02 */ SHORT shots;
} Holster;

typedef struct {                    /* INFGF.DAT, 50 bytes; 16-bit fields, as in the DOS version */
/* 00 */ char userid[30];
/* 1e */ SHORT flags;               /*   1: does not want to brawl */
/* 20 */ SHORT rank;                /*   index in rank_names */
/* 22 */ SHORT cash;
/* 24 */ SHORT kills;
/* 26 */ Holster holsters[HOLSTERS];
} PlayerRecord;

typedef struct {                    /* one per channel, 168 bytes */
/* 00 */ int channel;
/* 04 */ int status;
/* 08 */ int health;
/* 0c */ int called_out;            /*   set when somebody has challenged this user */
/* 10 */ int aim_ticks;
/* 14 */ int target;                /*   channel */
/* 18 */ int action;                /*   what the player is busy with */
/* 1c */ int action_ticks;
/* 20 */ int wanted_item;           /*   the item being drawn or grabbed */
/* 24 */ int hand;                  /*   the item in hand */
/* 28 */ int shots;                 /*   left in the item in hand */
/* 2c */ int fatigue;
/* 30 */ int rest_ticks;
/* 34 */ char killer[30];
/* 54 */ int shots_fired;
/* 58 */ int shots_hit;
/* 5c */ int reward;
/* 60 */ int kills;
/* 64 */ int cash;
/* 68 */ Holster holsters[HOLSTERS];
/* 74 */ PlayerRecord saved;
} Player;

typedef struct {
/* 00 */ int state;
/* 04 */ int ticks;                 /*   until the state changes */
} Saloon;

typedef struct {                    /* demo counter in the BBS's generic database */
/* 00 */ char userid[30];
/* 1e */ char module[25];
/* 38 */ int days_used;
/* 3c */ char unused[50];
} DemoRecord;

typedef struct {
/* 00 */ char *name;
/* 04 */ char *description;
/* 08 */ char matrix[10][10];
} ActivationRecord;

/* ---- INFGF.C ---- */
void EXPORT init__infgf(void);
void join_teleconference(void);
char *teleconference_name(void);
GBOOL module_logon(void);
void connect_user(void);
void load_player(void);
void module_midnight(void);
GBOOL chat_input(void);
void chat_packet(struct saunam *packet_name, USHORT length, VOID *value);
void module_hangup(void);
void send_expiration_notice(void);
void module_delete_user(char *userid);
void module_shutdown(void);
GBOOL module_input(void);
int run_command(void);
Command *find_command(char *text, Command *table, int count);
int command_allowed(void);
void stock_saloon(void);
void cmd_brawl(void);
void cmd_inventory(void);
void cmd_aim(void);
int aim_allowed(void);
void start_aiming(void);
void cmd_shoot(void);
int shot_allowed(void);
void fire_shot(void);
void cmd_draw(void);
int draw_allowed(void);
void finish_draw(void);
void cmd_grab(void);
int grab_allowed(void);
int finish_grab(void);
void cmd_holster(void);
int holster_allowed(void);
void finish_holster(void);
void cmd_load(void);
int load_allowed(void);
int finish_load(void);
void cmd_view(void);
void view_brawlers(void);
void view_items(void);
void cmd_drop(void);
int drop_allowed(void);
void drop_item(void);
void cmd_throw(void);
void cmd_hit(void);
int hit_allowed(void);
void strike(void);
void cmd_light(void);
int light_allowed(void);
void light_dynamite(void);
void cmd_defuse(void);
int defuse_allowed(void);
void defuse_dynamite(void);
void cmd_escape(void);
int finish_escape(void);
void cmd_callout(void);
GBOOL in_teleconference(int channel);
GBOOL in_brawl(int channel);
int find_user(char *name);
void send_to_all(void);
void send_to_others(void);
void send_to_bystanders(int target);
void send_except(int first, int second);
void send_to_user(int channel);
void send_text(int channel);
void send_packet(int channel);
void create_record(void);
void reset_player(int channel);
void start_reaching(void);
void cancel_aim(Player *player);
void cancel_action(Player *player);
int aim_grade(int ticks);
int shot_hits(int grade);
int shot_damage(int grade, int item);
void wound_target(int damage);
void kill_player(Player *victim, Player *winner);
void bury_player(Player *victim, char *killer);
void blow_up_player(Player *victim, char *killer);
int blow_damage(void);
void bruise_target(int damage);
int blow_fatigue(void);
char *item_name(int item);
int find_item(char *name);
char *status_name(int status);
char *health_name(int health);
void restock_saloon(void);
void add_item(void);
int random_item(void);
void remove_item(void);
void explode_dynamite(void);
void show_results(void);
void promote_players(void);
void save_player(Player *player);
void game_tick(void);

/* ---- ACTVCODE.C ---- */
int check_activation(char *name, char *password);
char *decode_activation(ActivationRecord *record, unsigned char *key);
ActivationRecord *find_activation(char *name, ActivationRecord *records, int count);
#endif
#else
/* INFGF.H: records, variables and functions of GunFighter ("Brawl!") for Worldgroup 3 DOS (INFGF.DLL).
 *
 * Every structure is byte-packed; the number in front of a member is its offset.  The names are ours: they
 * come from the text the module prints next to a field (INFGFMSG.MSG) and from what the code does with it.
 * Something called `unused...` is read by no function of the DLL.
 */
#ifndef INFGF_H
#define INFGF_H

#define ITEM_KINDS     9            /* weapons that can lie around in the saloon */
#define AIM_GRADES     7
#define HOLSTERS       3
#define COMMANDS       16

/* what an empty hand, an empty holster, no target and the like are stored as */
#define NONE           (-1)

/* index in item_types of the items with rules of their own */
#define PISTOL         3
#define SHOTGUN        4
#define GATLING_GUN    5
#define DYNAMITE       8

/* Player.status */
#define NOT_BRAWLING   (-1)
#define BRAWLING       1
#define DEAD           2
#define ESCAPED        3

/* Command.action and Player.action */
#define ACT_AIM        1
#define ACT_SHOOT      2
#define ACT_DRAW       3
#define ACT_VIEW       4
#define ACT_HOLSTER    5
#define ACT_DROP       6
#define ACT_LOAD       7
#define ACT_GRAB       8
#define ACT_ESCAPE     9
#define ACT_CALLOUT    10
#define ACT_BRAWL      11
#define ACT_HIT        12
#define ACT_LIGHT      13
#define ACT_THROW      14
#define ACT_DEFUSE     15

#define ASCIIZ_VALUE   (-1)         /* length of a dynapak that ends with a zero byte */

#define TICKS_BY_ITEM  99           /* Command.ticks: the time is a property of the item */

/* Saloon.state */
#define SALOON_QUIET   0
#define SALOON_BRAWL   1
#define SALOON_SHERIFF 2
#define SALOON_CLOSED  4

/* PlayerRecord.rank */
#define GREENHORN      0
#define BORDER_RIDER   1
#define SHARPSHOOTER   2
#define GUNSLINGER     3

#define OUTLAW_KILLS   3            /* from here on a brawler is an outlaw with a reward on his head */
#define FULL_HEALTH    10
#define MAX_DEMO_DAYS  11

typedef struct {                    /* item_types[9] */
/* 00 */ char *code;                /*   what the player types */
/* 04 */ char *name;
/* 08 */ int draw_ticks;
/* 0a */ int holster_ticks;         /*   -1: does not fit a holster */
/* 0c */ int grab_ticks;
/* 0e */ int load_ticks;
/* 10 */ int capacity;              /*   shots; 0 for things that are not guns */
/* 12 */ int light_damage;
/* 14 */ int medium_damage;
/* 16 */ int heavy_damage;
/* 18 */ int hit_damage;            /*   most it does when somebody is hit with it */
/* 1a */ int weight;                /*   fatigue it adds per blow */
/* 1c */ int breaks;                /*   1: gone after one blow */
/* 1e */ int percentile;            /*   up to this roll the item appears */
/* 20 */ int max_available;
} ItemType;

typedef struct {                    /* aim_grades[7] */
/* 00 */ char *name;
/* 04 */ int ticks;                 /*   aiming time it takes */
/* 06 */ int chance;                /*   percent */
/* 08 */ int light_roll;            /*   up to this roll the wound is light */
/* 0a */ int medium_roll;
/* 0c */ int heavy_roll;
} AimGrade;

typedef struct {                    /* commands[16], in alphabetical order */
/* 00 */ int action;
/* 02 */ char *name;
/* 06 */ void (*run)(void);
/* 0a */ int ticks;
/* 0c */ int always_allowed;        /*   also for the dead, the escaped and the tired */
/* 0e */ int unused;
/* 10 */ int sysop_only;
} Command;

typedef struct {
/* 00 */ int item;                  /*   index in item_types, NONE when empty */
/* 02 */ int shots;
} Holster;

typedef struct {                    /* INFGF.DAT, 50 bytes */
/* 00 */ char userid[30];
/* 1e */ int flags;                 /*   1: does not want to brawl */
/* 20 */ int rank;                  /*   index in rank_names */
/* 22 */ int cash;
/* 24 */ int kills;
/* 26 */ Holster holsters[HOLSTERS];
} PlayerRecord;

typedef struct {                    /* one per channel, 128 bytes */
/* 00 */ int channel;
/* 02 */ int status;
/* 04 */ int health;
/* 06 */ int called_out;            /*   set when somebody has challenged this user */
/* 08 */ int aim_ticks;
/* 0a */ int target;                /*   channel */
/* 0c */ int action;                /*   what the player is busy with */
/* 0e */ int action_ticks;
/* 10 */ int wanted_item;           /*   the item being drawn or grabbed */
/* 12 */ int hand;                  /*   the item in hand */
/* 14 */ int shots;                 /*   left in the item in hand */
/* 16 */ int fatigue;
/* 18 */ int rest_ticks;
/* 1a */ char killer[30];
/* 38 */ int shots_fired;
/* 3a */ int shots_hit;
/* 3c */ int reward;
/* 3e */ int kills;
/* 40 */ int cash;
/* 42 */ Holster holsters[HOLSTERS];
/* 4e */ PlayerRecord saved;
} Player;

typedef struct {
/* 00 */ int state;
/* 02 */ int ticks;                 /*   until the state changes */
} Saloon;

typedef struct {                    /* demo counter in the BBS's generic database */
/* 00 */ char userid[30];
/* 1e */ char module[25];
/* 37 */ int days_used;
/* 39 */ char unused[50];
} DemoRecord;

typedef struct {
/* 00 */ char *name;
/* 04 */ char *description;
/* 08 */ char matrix[10][10];
} ActivationRecord;

/* ---- INFGF.C ---- */
void EXPORT init__infgf(void);
void join_teleconference(void);
char *teleconference_name(void);
GBOOL module_logon(void);
void connect_user(void);
void load_player(void);
void module_midnight(void);
GBOOL chat_input(void);
void chat_packet(struct saunam *packet_name, USHORT length, VOID *value);
void module_hangup(void);
void send_expiration_notice(void);
void module_delete_user(char *userid);
void module_shutdown(void);
GBOOL module_input(void);
int run_command(void);
Command *find_command(char *text, Command *table, int count);
int command_allowed(void);
void stock_saloon(void);
void cmd_brawl(void);
void cmd_inventory(void);
void cmd_aim(void);
int aim_allowed(void);
void start_aiming(void);
void cmd_shoot(void);
int shot_allowed(void);
void fire_shot(void);
void cmd_draw(void);
int draw_allowed(void);
void finish_draw(void);
void cmd_grab(void);
int grab_allowed(void);
int finish_grab(void);
void cmd_holster(void);
int holster_allowed(void);
void finish_holster(void);
void cmd_load(void);
int load_allowed(void);
int finish_load(void);
void cmd_view(void);
void view_brawlers(void);
void view_items(void);
void cmd_drop(void);
int drop_allowed(void);
void drop_item(void);
void cmd_throw(void);
void cmd_hit(void);
int hit_allowed(void);
void strike(void);
void cmd_light(void);
int light_allowed(void);
void light_dynamite(void);
void cmd_defuse(void);
int defuse_allowed(void);
void defuse_dynamite(void);
void cmd_escape(void);
int finish_escape(void);
void cmd_callout(void);
int in_teleconference(int channel);
int in_brawl(int channel);
int find_user(char *name);
void send_to_all(void);
void send_to_others(void);
void send_to_bystanders(int target);
void send_except(int first, int second);
void send_to_user(int channel);
void send_text(int channel);
void send_packet(int channel);
void create_record(void);
void reset_player(int channel);
void start_reaching(void);
void cancel_aim(Player *player);
void cancel_action(Player *player);
int aim_grade(int ticks);
int shot_hits(int grade);
int shot_damage(int grade, int item);
void wound_target(int damage);
void kill_player(Player *victim, Player *winner);
void bury_player(Player *victim, char *killer);
void blow_up_player(Player *victim, char *killer);
int blow_damage(void);
void bruise_target(int damage);
int blow_fatigue(void);
char *item_name(int item);
int find_item(char *name);
char *status_name(int status);
char *health_name(int health);
void restock_saloon(void);
void add_item(void);
int random_item(void);
void remove_item(void);
void explode_dynamite(void);
void show_results(void);
void promote_players(void);
void save_player(Player *player);
void game_tick(void);

/* ---- ACTVCODE.C ---- */
int check_activation(char *name, char *password);
char *decode_activation(ActivationRecord *record, unsigned char *key);
ActivationRecord *find_activation(char *name, ActivationRecord *records, int count);
#endif
#endif
