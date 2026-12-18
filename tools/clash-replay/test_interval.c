// Host-only fixture. No game assets required.
#define CLASH_SIM_LIBRARY
#include "standalone_replay.c"
#include <assert.h>

static unsigned char world[0x500], home[64], vector[16], trap[0x150];
static void *entries[] = {trap};
static uint8_t step(void *storage) {
    int tick = read_integer(world, 0x60) + 1;
    memcpy(world + 0x60, &tick, 4);
    // Odd-only event 1, transient event 2, repeat 2, finish on event 3.
    int id = tick == 1 ? 1 : tick == 6 ? 3 : 2;
    memcpy(trap + 0x30, &id, 4);
    trap[0x13c] = tick == 1 || !(tick & 1);
    if (tick == 6) ((unsigned char *)storage)[12] = 1;
    return 1;
}

int main(void) {
    void *p = home;
    memcpy(world + 0x68, &p, sizeof p);
    p = vector;
    memcpy(home + 0x20, &p, sizeof p);
    p = entries;
    memcpy(vector, &p, sizeof p);
    vector[8] = vector[12] = 1;
    ClashSession s = {0};
    s.context.world = world;
    s.context.storage[0] = 5;
    runtime.step_context = step;
    ClashSpent spent = {0};
    assert(!advance_session(&s, 0, 3, 1, NULL, &spent));
    assert(spent.count == 1 && spent.ids[0] == 2);
    assert(!advance_session(&s, 3, 9, 1, NULL, &spent));
    assert(spent.count == 2 && spent.ids[1] == 3);
    spent.count = 512;
    memset(spent.ids, 0, sizeof spent.ids);
    assert(collect_spent(world, &spent) == REPLAY_DOCUMENT_STEP_FAILED);
    return 0;
}
