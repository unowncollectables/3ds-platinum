/* Daily and weekly tasks, Platinum version of SoulSilver hook 0312 (ported 2026-12-14; L+R+Y > PLAY > Daily tasks, key daily_tasks,
 * default OFF): small goals ("Catch 2 Water-type Pokemon", "Walk 1000 steps") that are random, re-dealt every day/week and replaced the
 * moment one is finished, and pay out items. Progress is port-side only, kept in sdmc:/3ds/platinum3ds/tasks.txt (a sidecar, never the save).
 * Progress comes from read-only GameRecords counters (p3ds_follower.h P3DS_TaskFieldFrame, with the achievements reading); the ONLY thing
 * the game side adds to the save is the reward item, with the game's own Bag_TryAddItem (like follower_items). Shown on the settings page
 * "Daily tasks" (PLAY tab). */
#ifndef P3DS_TASKS_H
#define P3DS_TASKS_H
#ifdef __cplusplus
extern "C" {
#endif
typedef struct { char title[48]; char reward[28]; unsigned prog, goal; int diff; /* 0 easy, 1 medium, 2 hard */ int state; /* 0 active, 1 done and paid, 2 done, reward waiting (bag full or not in the field yet) */ } P3DS_TaskView;
void P3DS_TaskInit(void); /* main, before starting the log writer */
void P3DS_TaskFlush(int force); /* 0 = background deadline, 1 = drain immediately */
int P3DS_TasksOn(void);
int P3DS_TasksMode(void);                               /* 0 off, 1 on, 2 TEST, 3 SYNC */
void P3DS_TasksSetOn(int v);                            /* 0..2 */
int P3DS_TaskCount(int scope);                          /* scope 0 = daily, 1 = weekly */
int P3DS_TaskGet(int scope, int i, P3DS_TaskView *out);
void P3DS_TaskResets(int scope, char *out, int n);      /* "resets in 5h" */
/* game thread (p3ds_follower.h, every 2 s in the field): v[] = GameRecords {0 steps, (no bike record: 0), 4 berries planted, 7 wild battles,
 * 8 trainer battles, 9 caught, 10 fish caught, 11 eggs hatched}, sp/t1/t2 = the last foe's species and base types (0 / -1 when unknown),
 * route = the Sinnoh route number of the current map (201..230, 0 = not a route), badges = gym badges (0..8) */
void P3DS_TaskStep(const unsigned *v, int n, int sp, int t1, int t2, int route, int badges);
int P3DS_TaskPending(int *item, int *qty);              /* 1 = a finished task's reward waits; item = reward index (see tasks.c kItem), qty */
void P3DS_TaskGranted(int ok);                          /* the game side called Bag_TryAddItem: 1 = added, 0 = bag full (kept for the next step) */
int P3DS_TaskItemId(int idx);                           /* reward index -> Platinum item id */
#ifdef __cplusplus
}
#endif
#endif
